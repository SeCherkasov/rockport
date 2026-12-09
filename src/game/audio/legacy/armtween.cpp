#include "game/audio/curves/interpolation_line.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"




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

}  // namespace

// 0x004DC8A0. Arm the tween at +0x34 over the value at +0x48, 0x82
// milliseconds, and set the rate at +0x30 to 0.4f. The two flag bytes go down
// before the tween is built because the tween reads neither.
void NFS_THISCALL ArmTween_4dc8a0(void* self) {
    At<unsigned char>(self, 0x2a) = 1;
    At<unsigned char>(self, 0x29) = 0;
    reinterpret_cast<InterpolationLine*>(static_cast<unsigned char*>(self) + 0x34)
        ->Initialize(At<unsigned>(self, 0x48), 0u, 0x82, 0u);
    ::nfs::StoreWord(self, 0x30, 0x3ecccccdu);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004dc8a0, nfs::audio::ArmTween_4dc8a0);
NFS_DIAGNOSTIC_CODE(0x004dc8a0, nfs::audio::ArmTween_4dc8a0);
