#include "game/render/resources/render_resource_fixups.h"
#include "game/file/archives/chunk_loader.h"
#include "platform/debug_break.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/string/string.h"
#include "game/time/clock.h"
#include "game/world/streaming/track_streamer_loading.h"
#include "game/file/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include <cstddef>

namespace nfs::render {
void FixUpTables_4facb0();
void UpdateLightTextures_505350();
}

namespace nfs::file {
namespace chunk_names {
extern const char kNullChunkName[] __asm__("rdata_008A85EC");

namespace {
constexpr unsigned kSlotCount = 4;
constexpr unsigned kSlotSize = 20;

struct KnownName {
    unsigned code;
    const char* text;
};
static_assert(sizeof(KnownName) == 8);
static_assert(offsetof(KnownName, text) == 4);

struct __attribute__((may_alias)) NameScratch {
    char text[kSlotCount][kSlotSize];
    volatile unsigned cursor;
};
static_assert(offsetof(NameScratch, cursor) == 80);
static_assert(sizeof(NameScratch) == 84);
static_assert(sizeof("BCHUNK_0x00000000") <= kSlotSize);

constexpr KnownName kKnownName{0u, kNullChunkName};
constexpr char kUnknownNameFormat[] = "BCHUNK_0x%08X";
constinit NameScratch nameScratch{};

const volatile KnownName& Known() {
    return kKnownName;
}

NameScratch& Scratch() {
    return nameScratch;
}

const char* UnknownNameFormat() {
    return kUnknownNameFormat;
}

void FormatUnknown(unsigned code) {
    auto& scratch = Scratch();
    const unsigned slot = (scratch.cursor + 1u) & (kSlotCount - 1u);
    scratch.cursor = slot;
    str::Format(scratch.text[slot], UnknownNameFormat(), code);
}
}  // namespace

const char* NameForCode(unsigned code) {
    const auto& known = Known();
    if (known.code == code) {
        return known.text;
    }

    FormatUnknown(code);
    // The native entry selects its return slot after calling the formatter.
    auto& scratch = Scratch();
    return reinterpret_cast<const char*>(reinterpret_cast<unsigned>(scratch.text) +
                                         scratch.cursor * kSlotSize);
}

int CodeForName(const char* name) {
    const auto& known = Known();
    return str::Compare(known.text, name) == 0 ? static_cast<int>(known.code) : -1;
}

void Describe(unsigned code) {
    if (Known().code != code) {
        FormatUnknown(code);
    }
}
}  // namespace chunk_names

namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
}

void ChunkRun::Finish() {
    if (world::TrackLoadingMaintenanceGate() != 0) {
        return;
    }
    time::ReadTicker();
    if (::nfs::render::RenderResourceFixups::TextureBindingsDirty() != 0) {
        render::UpdateLightTextures_505350();
    }
    render::FixUpTables_4facb0();
}

void ChunkRun::Load(void* data, unsigned size) {
    auto* chunk = static_cast<unsigned char*>(data);
    auto* const end = chunk + size;
    while (chunk < end) {
        time::ReadTicker();
        auto* const header = reinterpret_cast<ChunkHeader*>(chunk);
        if (ChunkLoaderRegistry::Load(header) == 0) {
            ::nfs::platform::BreakIntoDebugger();
        }
        // A successful loader can replace the payload length.
        chunk = header->Next();
    }
    Finish();
}

void ChunkRun::Unload(void* data, unsigned size) {
    auto* const chunks = static_cast<unsigned char*>(data);
    unsigned char* end = chunks + size;
    unsigned char* ring[64];
    while (chunks < end) {
        int count = 0;
        for (unsigned char* at = chunks; at < end;
             at += *reinterpret_cast<unsigned*>(at + 0x4) + 8u) {
            ring[count % 64] = at;
            ++count;
        }
        int remaining = count > 64 ? 64 : count;
        int index = count - 1;
        while (remaining != 0) {
            unsigned char* const chunk = ring[index % 64];
            end = chunk;
            chunk_names::Describe(reinterpret_cast<ChunkHeader*>(chunk)->id);
            time::ReadTicker();
            // The ticker may have changed the header since Describe.
            auto* const header = reinterpret_cast<ChunkHeader*>(chunk);
            if (header->id != 0 && ChunkLoaderRegistry::Unload(header) == 0) {
                ::nfs::platform::BreakIntoDebugger();
            }
            --index;
            --remaining;
        }
    }
    Finish();
}

void LoadChunks_6589a0(unsigned char* chunks, unsigned size) {
    ChunkRun::Load(chunks, size);
}
unsigned __attribute__((naked, noipa)) ChunkRun::LoadFromNativeRequest(
    void*, unsigned, const char*) {
    // 0x0065D530 was a tail jump: keep all three caller cells and the
    // callee's physical EAX without giving ChunkRun::Load a status code.
    asm volatile("jmp %P[load]" : : [load] "i"(&LoadChunks_6589a0) : "memory");
    __builtin_unreachable();
}

void UnloadChunks_658a00(unsigned char* chunks, unsigned size) {
    ChunkRun::Unload(chunks, size);
}
}  // namespace nfs::file
NFS_BIND_CODE(0x0064b8b0, nfs::file::chunk_names::NameForCode);
NFS_DIAGNOSTIC_CODE(0x0064b8b0, nfs::file::chunk_names::NameForCode);
NFS_BIND_CODE(0x0064b910, nfs::file::chunk_names::CodeForName);
NFS_DIAGNOSTIC_CODE(0x0064b910, nfs::file::chunk_names::CodeForName);
NFS_BIND_CODE(0x006589a0, nfs::file::LoadChunks_6589a0);
NFS_DIAGNOSTIC_CODE(0x006589a0, nfs::file::LoadChunks_6589a0);
NFS_BIND_CODE(0x00658a00, nfs::file::UnloadChunks_658a00);
NFS_DIAGNOSTIC_CODE(0x00658a00, nfs::file::UnloadChunks_658a00);
