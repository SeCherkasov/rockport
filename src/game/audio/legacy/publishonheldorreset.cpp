#include "core/hook.h"
#include "game/audio/state/audio_feature_gates.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// PublishOnHeldOrReset, zEAXSound.obj.

namespace nfs::audio {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x004C3790. The same, laid on what we hold at +0x7C rather than on us.
unsigned NFS_THISCALL PublishOnHeldOrReset(void* self, unsigned value) {
    void* const held = At<void*>(self, 0x7c);
    if (Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().masterMask)) == 0u) {
        Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().speechModuleEnabled)) = 0u;
        Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().speechEnabled)) = 0u;
        Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().streamedAudioMask)) = 0u;
        return value;
    }
    At<unsigned>(held, 0x14) = value;
    return value;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004c3790, nfs::audio::PublishOnHeldOrReset);
NFS_DIAGNOSTIC_CODE(0x004c3790, nfs::audio::PublishOnHeldOrReset);
