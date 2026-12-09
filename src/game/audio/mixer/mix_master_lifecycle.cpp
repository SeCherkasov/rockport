#include "game/memory/runtime_memory.h"
#include "game/audio/mixer/nfsmixmaster.h"
#include "game/audio/mixer/nfsmixmap.h"
#include "game/audio/legacy/audiomem.h"
#include "core/hook.h"


namespace nfs::audio {
namespace {
constexpr unsigned kOwnedBlock = 0x20;
constexpr unsigned kMainMap = 0x28;
constexpr unsigned kReady = 0x34;
using MapDestructor = void* NFS_THISCALL(void* self, int flags);

template <class T, class P>
volatile T& Field(P* base, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(base) + offset);
}

void ReleaseOwnedMap(NFSMixMaster* self) {
    void* const initial = Field<void*>(self, kMainMap);
    if (initial == nullptr) return;
    NFSMixMap::ReleaseMainBuffers(static_cast<NFSMixMap*>(initial));

    // Buffer release can replace the selected map. The destructor answers the
    // allocation to free; a fresh null map deliberately supplies a null block.
    void* const current = Field<void*>(self, kMainMap);
    void* block = nullptr;
    if (current != nullptr) {
        void* const table = Field<void*>(current);
        MapDestructor* const destroy = Field<MapDestructor*>(table);
        block = destroy(current, 0);
    }
    ::nfs::memory::runtime::Release(block);
    Field<void*>(self, kMainMap) = nullptr;
}

void ReleaseOwnedBlock(NFSMixMaster* self) {
    void* const block = Field<void*>(self, kOwnedBlock);
    if (block == nullptr) return;
    Free(block);
    Field<void*>(self, kOwnedBlock) = nullptr;
}
}  // namespace

void NFS_THISCALL NFSMixMaster::DestroyMainMap(NFSMixMaster* self) {
    ReleaseOwnedMap(self);
    ReleaseOwnedBlock(self);
    Field<unsigned char>(self, kReady) = 0;
}

void NFS_THISCALL NFSMixMaster::EmptyMainMap(NFSMixMaster* self) {
    // Emptying retains ownership and the original unconditional call policy.
    NFSMixMap::ReleaseMainBuffers(static_cast<NFSMixMap*>(Field<void*>(self, kMainMap)));
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x004e3f80, nfs::audio::NFSMixMaster::DestroyMainMap);
NFS_DIAGNOSTIC_CODE(0x004e3f80, nfs::audio::NFSMixMaster::DestroyMainMap);
NFS_BIND_CODE(0x004e3ff0, nfs::audio::NFSMixMaster::EmptyMainMap);
NFS_DIAGNOSTIC_CODE(0x004e3ff0, nfs::audio::NFSMixMaster::EmptyMainMap);
