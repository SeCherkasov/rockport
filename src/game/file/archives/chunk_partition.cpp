#include "game/file/archives/streaming_metrics.h"
#include "game/file/archives/chunk_clear_gate.h"
#include "game/time/clock.h"
#include "platform/debug_break.h"
#include "game/file/archives/chunk_loader.h"

#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/memory/byte_memory.h"
#include "game/file/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend { long double SecondsSinceReading(unsigned reading); }

namespace nfs::file {

// The native partitioner also uses three physical argument cells as scratch:
// source becomes end, offset's low byte holds the retained flag, depth increments.
struct __attribute__((may_alias)) ChunkPartitionArguments {
    volatile unsigned selector;
    unsigned char* volatile sourceOrEnd;
    volatile unsigned bytes;
    unsigned char* volatile destination;
    volatile unsigned offsetOrFlag;
    volatile int depth;
};
static_assert(sizeof(ChunkPartitionArguments) == 24);
static_assert(offsetof(ChunkPartitionArguments, offsetOrFlag) == 16);

struct __attribute__((may_alias)) ChunkRelocationArguments {
    unsigned char* volatile chunks;
    volatile int bytes;
    volatile int distance;
    volatile unsigned context;
};
static_assert(sizeof(ChunkRelocationArguments) == 16);

namespace {
template<class T> volatile T& Field(void* base, unsigned offset = 0) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(static_cast<unsigned char*>(base) + offset);
}

unsigned char RetentionFlag(unsigned char* chunk) {
    // Native reads the gate on every turn, including ordinary chunk tags.
    const unsigned id = Field<unsigned>(chunk);
    const unsigned gate = ::nfs::file::ChunkClearMask();
    return static_cast<unsigned char>(id == 0xb3320000u ? gate : 0u);
}

unsigned PadDestination(unsigned char* chunk, unsigned offset,
                        ChunkPartitionArguments& arguments) {
    unsigned padding = (reinterpret_cast<unsigned>(chunk) - offset) & 0x7fu;
    if (padding != 0 && static_cast<int>(padding) <= 8) padding += 0x80u;
    auto* const destination = arguments.destination;
    if (destination != nullptr && padding != 0) {
        Field<unsigned>(destination + offset, 4) = padding - 8u;
        Field<unsigned>(destination + offset) = 0;
        FillBlock(destination + offset + 8, 0x11111111u, padding - 8u);
    }
    return offset + padding;
}

void PublishContainer(unsigned char* source, unsigned char* destination,
                      unsigned offset, unsigned reached) {
    Field<unsigned>(destination + offset) = Field<unsigned>(source);
    Field<unsigned>(destination + offset, 4) = reached - offset - 8u;
}
}  // namespace

unsigned ChunkRun::Partition(ChunkRetention retention, void* chunks, unsigned bytes,
                             void* destination, unsigned offset, int depth) {
    ChunkPartitionArguments arguments{static_cast<unsigned>(retention),
        static_cast<unsigned char*>(chunks), bytes,
        static_cast<unsigned char*>(destination), offset, depth};
    return PartitionBorrowed(arguments);
}

unsigned ChunkRun::PartitionBorrowed(ChunkPartitionArguments& arguments) {
    arguments.depth = static_cast<int>(static_cast<unsigned>(arguments.depth) + 1u);
    if (arguments.depth > 10) ::nfs::platform::BreakIntoDebugger();
    const unsigned bytes = arguments.bytes;
    unsigned char* cursor = arguments.sourceOrEnd;
    unsigned char* const end = reinterpret_cast<unsigned char*>(
        reinterpret_cast<unsigned>(cursor) + bytes);
    arguments.sourceOrEnd = end;
    if (cursor >= end) return arguments.offsetOrFlag;
    unsigned offset = arguments.offsetOrFlag;
    do {
        const unsigned char flag = RetentionFlag(cursor);
        const unsigned selector = arguments.selector;
        Field<unsigned char>(&arguments, offsetof(ChunkPartitionArguments, offsetOrFlag)) = flag;
        if (flag == static_cast<unsigned char>(selector)) {
            offset = PadDestination(cursor, offset, arguments);
        }
        // The filler can alias the saved flag/output cells. Read them after it.
        const unsigned char retained = Field<unsigned char>(
            &arguments, offsetof(ChunkPartitionArguments, offsetOrFlag));
        auto* const destination = arguments.destination;
        if (static_cast<int>(Field<unsigned>(cursor)) < 0 && retained == 0) {
            const unsigned reached = Partition(static_cast<ChunkRetention>(arguments.selector),
                cursor + 8, Field<unsigned>(cursor, 4), destination, offset + 8u,
                arguments.depth);
            if (reached != offset + 8u) {
                if (destination != nullptr) PublishContainer(cursor, destination, offset, reached);
                offset = reached;
            }
        } else if (retained == static_cast<unsigned char>(arguments.selector)) {
            if (destination != nullptr) {
                CopyBlock(destination + offset, cursor, Field<unsigned>(cursor, 4) + 8u);
            }
            offset += Field<unsigned>(cursor, 4) + 8u;
        }
        cursor += Field<unsigned>(cursor, 4) + 8u;
    } while (cursor < arguments.sourceOrEnd);
    return offset;
}

void ChunkRun::Relocate(void* chunks, int bytes, int distance, unsigned context) {
    ChunkRelocationArguments arguments{static_cast<unsigned char*>(chunks), bytes,
                                      distance, context};
    RelocateBorrowed(arguments);
}

void ChunkRun::RelocateBorrowed(ChunkRelocationArguments& arguments) {
    // These three words are held across Unload; distance is read afterwards.
    const unsigned context = arguments.context;
    auto* const chunks = arguments.chunks;
    const int bytes = arguments.bytes;
    static_cast<void>(context);  // ChunkRun load/unload do not inspect this native third word.
    Unload(chunks, static_cast<unsigned>(bytes));
    const unsigned reading = ::nfs::time::ReadTicker();
    // Native reuses the physical source cell for the ticker before moving.
    Field<unsigned>(&arguments, offsetof(ChunkRelocationArguments, chunks)) = reading;
    auto* const moved = chunks + arguments.distance;
    memory::MoveBytes(moved, chunks, bytes);
    const long double seconds = frontend::SecondsSinceReading(
        Field<unsigned>(&arguments, offsetof(ChunkRelocationArguments, chunks)));
    RecordChunkRelocation(Field<float>(reinterpret_cast<void*>(NFS_AT(bss_00925864))),
                          Field<float>(reinterpret_cast<void*>(NFS_AT(bss_00925868))),
                          seconds, arguments.bytes);
    Load(moved, static_cast<unsigned>(bytes));
}

struct ChunkRunEntries {
    __attribute__((used, noinline)) static unsigned Partition(ChunkPartitionArguments* arguments) {
        return ChunkRun::PartitionBorrowed(*arguments);
    }
    __attribute__((used, noinline)) static void Relocate(ChunkRelocationArguments* arguments) {
        ChunkRun::RelocateBorrowed(*arguments);
    }
};

__attribute__((naked, noinline)) unsigned SplitPermTempChunks(
        [[maybe_unused]] unsigned selector, [[maybe_unused]] unsigned char* first,
        [[maybe_unused]] unsigned length, [[maybe_unused]] unsigned char* output,
        [[maybe_unused]] unsigned offset, [[maybe_unused]] int depth) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret" :: "i"(&ChunkRunEntries::Partition));
}
__attribute__((naked, noinline)) void Relocate_658b50(
        [[maybe_unused]] unsigned char* chunks, [[maybe_unused]] int size,
        [[maybe_unused]] int distance, [[maybe_unused]] int context) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret" :: "i"(&ChunkRunEntries::Relocate));
}
}  // namespace nfs::file

NFS_BIND_CODE(0x0064a9c0, nfs::file::SplitPermTempChunks);
NFS_DIAGNOSTIC_CODE(0x0064a9c0, nfs::file::SplitPermTempChunks);
NFS_BIND_CODE(0x00658b50, nfs::file::Relocate_658b50);
NFS_DIAGNOSTIC_CODE(0x00658b50, nfs::file::Relocate_658b50);
