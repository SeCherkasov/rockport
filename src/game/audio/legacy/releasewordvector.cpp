#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "game/array/element_lifetime.h"
#include "game/runtime/exit_registry.h"
#include "game/audio/original_data/objects.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"
#include "core/original_data/shared/objects.h"

// ReleaseWordVector, zSpeech.obj.

namespace nfs::shape32 {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

}  // namespace

// 0x0070E490 and two copies. The vtable back to the base's and the vector's
// storage returned to gFastMem. The size is counted from the two pointers and
// not from a header: the pool picks its free list from the size it is given, so
// the count has to be the one the original computed -- the byte span shifted
// down by two and back up by two.
void NFS_THISCALL ReleaseWordVector(void* self) {
    At<unsigned>(self, 0x00) = NFS_AT(soundObjectBaseDispatch);
    unsigned char* const begin = At<unsigned char*>(self, 0x08);
    if (begin != nullptr) {
        const int words =
            static_cast<int>(At<unsigned char*>(self, 0x10) - begin) >> 2;
        ::nfs::memory::FastMemFree(::nfs::memory::kFastMem, begin,
                                   static_cast<unsigned>(words << 2), nullptr);
    }
    At<unsigned>(self, 0x08) = 0u;
    At<unsigned>(self, 0x0c) = 0u;
    At<unsigned>(self, 0x10) = 0u;
}

}  // namespace nfs::shape32

NFS_BIND_CODE(0x0070e490, nfs::shape32::ReleaseWordVector);
NFS_DIAGNOSTIC_CODE(0x0070e490, nfs::shape32::ReleaseWordVector);
NFS_BIND_CODE(0x0070e640, nfs::shape32::ReleaseWordVector);
NFS_DIAGNOSTIC_CODE(0x0070e640, nfs::shape32::ReleaseWordVector);
NFS_BIND_CODE(0x0070e9a0, nfs::shape32::ReleaseWordVector);
NFS_DIAGNOSTIC_CODE(0x0070e9a0, nfs::shape32::ReleaseWordVector);

namespace nfs::shape32 {

// 0x00713950 leaves the embedded word at +4 unchanged and returns storage.
void* NFS_THISCALL ConstructScheduledSpeechWordVector(void* storage) {
    At<unsigned>(storage, 0x08) = 0;
    At<unsigned>(storage, 0x0c) = 0;
    At<unsigned>(storage, 0x10) = 0;
    At<unsigned>(storage, 0x00) = NFS_AT(
        rdata_008B2628, __builtin_offsetof(::nfs::copy::Rdata_008B2628, field_18));
    return storage;
}

namespace {
void NFS_THISCALL InitializeScheduledSpeechWordVector(void* storage) {
    ConstructScheduledSpeechWordVector(storage);
}

void DestroyScheduledSpeechWordVectors() {
    ::nfs::array::DestroyElements(
        reinterpret_cast<void*>(NFS_AT(bss_00993390)), 0x14u, 4,
        ReleaseWordVector);
}
}  // namespace

// Native startup slot 0x00889230 constructs the array before registering cleanup.
int InitializeScheduledSpeechWordVectors() {
    ::nfs::array::ConstructElements(
        reinterpret_cast<void*>(NFS_AT(bss_00993390)), 0x14u, 4,
        InitializeScheduledSpeechWordVector, ReleaseWordVector);
    return ::nfs::runtime::ExitRegistry::RegisterAtExit(DestroyScheduledSpeechWordVectors);
}

}  // namespace nfs::shape32

NFS_BIND_CODE(0x00889230, nfs::shape32::InitializeScheduledSpeechWordVectors);
NFS_DIAGNOSTIC_CODE(0x00889230, nfs::shape32::InitializeScheduledSpeechWordVectors);
NFS_BIND_CODE(0x00713950, nfs::shape32::ConstructScheduledSpeechWordVector);
NFS_DIAGNOSTIC_CODE(0x00713950, nfs::shape32::ConstructScheduledSpeechWordVector);
