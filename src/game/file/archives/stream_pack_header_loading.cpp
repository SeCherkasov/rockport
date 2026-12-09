#include "game/file/archives/stream_pack_header_loading.h"
#include "game/file/archives/stream_pack_lifetime.h"
#include "game/file/archives/stream_pack_loader_state.h"
#include "game/file/archives/resource_file.h"
#include "game/file/async/queued_file_service.h"
#include "game/memory/allocation/heap.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/file/original_data/objects.h"

#include <cstdio>
#include <limits>

namespace nfs::file {
struct __attribute__((may_alias)) PackHeaderCallbackArguments {
    void* source;
    unsigned unused;
    StreamPackPrefix* pack;
};
static_assert(sizeof(PackHeaderCallbackArguments) == 0xc);

namespace {
template<class T> volatile T& Cell(void* object, unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(
        Opaque(static_cast<unsigned char*>(object) + offset));
}

enum class CompletionPath { Resource, FailedHeader };
void CompleteRequest(StreamPackPrefix* pack, CompletionPath path) {
    auto* const request = Cell<StreamRequestPrefix*>(pack, 0x10);
    StreamRequestDoneFn* done;
    void* context;
    if (path == CompletionPath::Resource) {
        context = Cell<void*>(request, 0xc);
        done = Cell<StreamRequestDoneFn*>(request, 8);
    } else {
        done = Cell<StreamRequestDoneFn*>(request, 8);
        context = Cell<void*>(request, 0xc);
    }
    Cell<unsigned>(pack, 0x14) = 1;
    memory::HeapFree(request);
    Cell<void*>(pack, 0x10) = nullptr;
    if (done != nullptr) done(context);
    // Current runtime policy retires deferred zero-reference packs after the
    // user's completion. Native completion ends immediately after that user.
    StreamPackLifetime::RetireIfUnreferenced(pack);
}

struct HeaderRange {
    int offset;
    int size;
    bool IsValid() const {
        // Keep the existing rejection policy; native signed addition wraps.
        return offset >= 0 && size >= 0 &&
               offset <= std::numeric_limits<int>::max() - size;
    }
};
void FailAndReleaseBuffer(StreamPackPrefix* pack) {
    memory::HeapFree(Cell<void*>(pack, 0x1c));
    Cell<void*>(pack, 0x1c) = nullptr;
    CompleteRequest(pack, CompletionPath::FailedHeader);
}
unsigned SelectBufferFlags(StreamPackPrefix* pack, short hint, int size) {
    unsigned flags = 0x2000;
    if (hint != 0 &&
        static_cast<int>(memory::HeapLargestFreeBlock(static_cast<unsigned>(static_cast<int>(hint)))) > size) {
        flags = (Cell<unsigned char>(pack, 0xc) & 0xfu) | 0x2040u;
    }
    return flags;
}
void* ReplaceHeaderBuffer(StreamPackPrefix* pack, StreamRequestPrefix* request,
                          HeaderRange range, short hint) {
    Cell<int>(pack, 0x18) = range.size;
    const unsigned flags = SelectBufferFlags(pack, hint, range.size);
    void* const block = memory::HeapAlloc(static_cast<unsigned>(range.size), flags);
    auto* const old = Cell<unsigned char*>(pack, 0x1c);
    // Preserve the current allocation-failure continuation, including size0.
    if (range.size != 0 && block == nullptr) {
        memory::HeapFree(old);
        Cell<void*>(pack, 0x1c) = nullptr;
        CompleteRequest(pack, CompletionPath::FailedHeader);
        return nullptr;
    }
    if (range.offset + range.size <= Cell<int>(request, 0)) {
        if (range.size != 0)
            CopyBlock(block, old + range.offset, static_cast<unsigned>(range.size));
        Cell<unsigned>(request, 4) = 1;
    }
    memory::HeapFree(old);
    Cell<void*>(pack, 0x1c) = block;
    return block;
}
void ContinueHeaderRead(PackHeaderCallbackArguments& arguments,
        StreamPackPrefix* pack, StreamRequestPrefix* request, HeaderRange range,
        void* block) {
    if (Cell<unsigned>(request, 4) == 0) {
        void* const source = Cell<void*>(&arguments, 0);
        const char* const name = Cell<const char*>(pack, 8);
        QueuedFileService::QueueWithExtra(block, name,
            static_cast<unsigned>(range.offset), static_cast<unsigned>(range.size),
            reinterpret_cast<unsigned>(&StreamPackHeaderLoading::HeaderExpanded),
            source, reinterpret_cast<unsigned>(pack), nullptr);
    }
    // A synchronous queue callback can change the held request's done cell.
    if (Cell<unsigned>(request, 4) != 0) {
        void* const source = Cell<void*>(&arguments, 0);
        StreamPackHeaderLoading::HeaderExpanded(source, 0, pack);
    }
}

unsigned PublishHeaderTables(StreamPackPrefix* pack, StreamPackHeaderTables& query) {
    const unsigned word = Cell<unsigned>(&query, offsetof(StreamPackHeaderTables, word_18));
    void* const records = Cell<void*>(&query, offsetof(StreamPackHeaderTables, records));
    const int count = Cell<int>(&query, offsetof(StreamPackHeaderTables, recordCountWord));
    Cell<unsigned>(pack, 0x3c) = word;
    const unsigned size = Cell<unsigned>(&query, offsetof(StreamPackHeaderTables, resourceSize));
    Cell<void*>(pack, 0x24) = records;
    void* const texture = Cell<void*>(&query, offsetof(StreamPackHeaderTables, textureHeader));
    Cell<int>(pack, 0x28) = count;
    Cell<void*>(pack, 0x40) = texture;
    return size;
}
void BeginHeaderResource(StreamPackPrefix* pack, StreamPackHeaderTables& query,
                         unsigned size) {
    const unsigned offset = Cell<unsigned>(&query, offsetof(StreamPackHeaderTables, resourceOffset));
    const char* const name = Cell<const char*>(pack, 8);
    auto* const resource = ResourceFile::Create(name, 6, 0, offset, size);
    const char* const labelName = Cell<const char*>(pack, 8);
    Cell<ResourceFile*>(pack, 0x20) = resource;
    // Current policy handles Create failure before SetAllocation/BeginLoad.
    if (Cell<ResourceFile*>(pack, 0x20) == nullptr) {
        CompleteRequest(pack, CompletionPath::FailedHeader);
        return;
    }
    char label[0x400];
    std::snprintf(label, sizeof label,
        reinterpret_cast<const char*>(NFS_AT(rdata_00899E00)), labelName);
    unsigned flags = 0x2000;
    const short hint = Cell<short>(pack, 0xc);
    if (hint != 0) {
        const int largest = static_cast<int>(memory::HeapLargestFreeBlock(
            static_cast<unsigned>(static_cast<int>(hint))));
        // Unlike Phase1's held size, Phase2 reloads the query after this call.
        const int requested = Cell<int>(&query, offsetof(StreamPackHeaderTables, resourceSize));
        if (largest > requested)
            flags = (Cell<unsigned char>(pack, 0xc) & 0xfu) | 0x2040u;
    }
    Cell<ResourceFile*>(pack, 0x20)->SetAllocation(flags, label);
    Cell<ResourceFile*>(pack, 0x20)->BeginLoad(
        &StreamPackHeaderLoading::ResourceLoaded, reinterpret_cast<unsigned>(pack));
    if (Cell<ResourceFile*>(pack, 0x20) == nullptr)
        CompleteRequest(pack, CompletionPath::FailedHeader);
}
}  // namespace

unsigned StreamPackHeaderLoading::QueryHeaderRange(StreamPackHeaderRangeQuery* query) {
    // The three native endian hooks return immediately on PC (64A980).
    // Keep both size reads ahead of publication: the query can overlap data.
    const unsigned first = reinterpret_cast<unsigned>(Cell<void*>(query, 4));
    const unsigned second = first + 8u;
    const unsigned secondBytes = Cell<unsigned>(reinterpret_cast<void*>(second), 4);
    const unsigned third = second + secondBytes + 8u;
    const unsigned thirdBytes = Cell<unsigned>(reinterpret_cast<void*>(third), 4);
    Cell<int>(query, 8) = __builtin_bit_cast(int, third - first);
    const unsigned size = thirdBytes + 0x10u;
    Cell<int>(query, 0xc) = __builtin_bit_cast(int, size);
    return size;
}

void StreamPackHeaderLoading::HeaderRead(void*, unsigned, StreamPackPrefix*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret"
                 :: "i"(&StreamPackHeaderLoading::HeaderReadEntry) : "memory");
}
void StreamPackHeaderLoading::HeaderExpanded(void*, unsigned, StreamPackPrefix*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret"
                 :: "i"(&StreamPackHeaderLoading::HeaderExpandedEntry) : "memory");
}
void StreamPackHeaderLoading::HeaderReadEntry(PackHeaderCallbackArguments* arguments) {
    auto* const pack = Cell<StreamPackPrefix*>(arguments, 8);
    const char* const name = Cell<const char*>(pack, 8);
    void* const buffer = Cell<void*>(pack, 0x1c);
    auto* const request = Cell<StreamRequestPrefix*>(pack, 0x10);
    StreamPackHeaderRangeQuery query{name, buffer, 0, 0};
    void* const source = Cell<void*>(arguments, 0);
    Cell<StreamPackHeaderRangeFn*>(source,
        offsetof(StreamPackLoaderConfiguration, queryHeaderRange))(&query);
    char label[0x100];
    std::snprintf(label, sizeof label,
        reinterpret_cast<const char*>(NFS_AT(rdata_00899E18)), Cell<const char*>(pack, 8));
    const short hint = Cell<short>(pack, 0xc);
    const int offset = Cell<int>(&query, 8);
    const int size = Cell<int>(&query, 0xc);
    HeaderRange range{offset, size};
    if (!range.IsValid()) { FailAndReleaseBuffer(pack); return; }
    void* const block = ReplaceHeaderBuffer(pack, request, range, hint);
    if (size != 0 && block == nullptr) return;
    ContinueHeaderRead(*arguments, pack, request, range, block);
}
void StreamPackHeaderLoading::HeaderExpandedEntry(PackHeaderCallbackArguments* arguments) {
    auto* const pack = Cell<StreamPackPrefix*>(arguments, 8);
    StreamPackHeaderTables query;
    FillWords(&query, 0, 10);
    void* const buffer = Cell<void*>(pack, 0x1c);
    const char* const name = Cell<const char*>(pack, 8);
    auto* const request = Cell<StreamRequestPrefix*>(pack, 0x10);
    query.buffer = buffer;
    query.name = name;
    const unsigned ready = Cell<unsigned>(request, 4);
    void* const source = Cell<void*>(arguments, 0);
    query.headerReady = ready;
    query.pack = pack;
    Cell<StreamPackHeaderTablesFn*>(source,
        offsetof(StreamPackLoaderConfiguration, queryHeaderTables))(&query);
    const unsigned size = PublishHeaderTables(pack, query);
    if (size != 0) BeginHeaderResource(pack, query, size);
    else if (Cell<ResourceFile*>(pack, 0x20) == nullptr)
        CompleteRequest(pack, CompletionPath::FailedHeader);
}
void StreamPackHeaderLoading::ResourceLoaded(unsigned packWord) {
    CompleteRequest(reinterpret_cast<StreamPackPrefix*>(packWord), CompletionPath::Resource);
}
}  // namespace nfs::file

NFS_BIND_CODE(0x004fbea0, nfs::file::StreamPackHeaderLoading::QueryHeaderRange);
NFS_DIAGNOSTIC_CODE(0x004fbea0, nfs::file::StreamPackHeaderLoading::QueryHeaderRange);
NFS_BIND_CODE(0x004fd280, nfs::file::StreamPackHeaderLoading::QueryHeaderRange);
NFS_DIAGNOSTIC_CODE(0x004fd280, nfs::file::StreamPackHeaderLoading::QueryHeaderRange);
NFS_BIND_CODE(0x005011f0, nfs::file::StreamPackHeaderLoading::HeaderExpanded);
NFS_DIAGNOSTIC_CODE(0x005011f0, nfs::file::StreamPackHeaderLoading::HeaderExpanded);
NFS_BIND_CODE(0x00504d80, nfs::file::StreamPackHeaderLoading::HeaderRead);
NFS_DIAGNOSTIC_CODE(0x00504d80, nfs::file::StreamPackHeaderLoading::HeaderRead);

NFS_BIND_CODE(0x004fb5a0, nfs::file::StreamPackHeaderLoading::ResourceLoaded);
NFS_DIAGNOSTIC_CODE(0x004fb5a0, nfs::file::StreamPackHeaderLoading::ResourceLoaded);
