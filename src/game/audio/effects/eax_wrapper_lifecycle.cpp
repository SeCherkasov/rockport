#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "game/audio/effects/eaxsnd8wrapper.h"
#include "game/memory/pools/slotpool_manager.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
template<class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
} // namespace

void* NFS_THISCALL EAXSND8Wrapper::Construct(void* storage) {
    // The caller may hold these same words as a vtable and two pointers.
    ::nfs::StoreWord(storage, 0x0, NFS_AT(rdata_00896AC0, 0xc));
    ::nfs::StoreWord(storage, 0x4, 0u);
    ::nfs::StoreWord(storage, 0x8, 0u);
    Global<unsigned>(NFS_AT(bss_00911F58)) = 0;
    NFS_OBJ(bss_00911F5C) = 0x88;
    return storage;
}

void NFS_THISCALL EAXSND8Wrapper::Destroy(void* self) {
    // Preserve the existing normal path. Original native SEH is not modeled here.
    ::nfs::StoreWord(self, 0x0, NFS_AT(rdata_00896AC0, 0xc));
    ::nfs::memory::SlotPoolManager::DestroyCurrent(NFS_OBJ(bss_00911F58));
    NFS_OBJ(bss_00911F58) = nullptr;
    ::nfs::StoreWord(self, 0x0, NFS_AT(soundObjectBaseDispatch));
}
} // namespace nfs::audio

NFS_BIND_CODE(0x004b09a0, nfs::audio::EAXSND8Wrapper::Construct);
NFS_DIAGNOSTIC_CODE(0x004b09a0, nfs::audio::EAXSND8Wrapper::Construct);
NFS_BIND_CODE(0x004b09d0, nfs::audio::EAXSND8Wrapper::Destroy);
NFS_DIAGNOSTIC_CODE(0x004b09d0, nfs::audio::EAXSND8Wrapper::Destroy);
