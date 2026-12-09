#include "game/audio/speech/current_sound_ai.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// ModeGate, zEAXSound2.obj.

// 0x004E7470 -- three answers (0, 1 and 2) chosen by a mode word at +0x150,
// two floats out of the object the pointer at 0x0091CF90 leads to, and a flag
// bit in the word at +0x114.
//
// Thiscall, no stack arguments, and the answer is a whole eax.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// Bit 11 of the word at +0x114. The original never names it: at 0x004E7499 it
// tests it as `test ah,0x8` on the freshly loaded word -- ah is the second
// byte of the field there and not the status word left by the fnstsw above,
// which is what makes that instruction easy to misread -- and at 0x004E74E6 it
// shifts the same bit into place with `shr eax,0xA; not eax; and eax,0x2`.
constexpr unsigned kBlocked = 0x800u;

// The float pair, at +0x54 and +0x58 of whatever the pointer at 0x0091CF90
// keeps at its own +0x10.
float& Gate(unsigned offset) {
    return At<float>(At<void*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10), offset);
}

// Written `!(x > 0)` and not `x <= 0` on purpose. The original branches on
// `test ah,0x41` after fcomp, which takes C3 and C0 together: both are set for
// "less" and "equal" and both are set again when the pair is unordered, so the
// branch carries a not-a-number away with the smaller values. C++ agrees only
// with the negated strict form -- `x > NaN` is false, so `!(x > 0)` is true --
// and the plain `x <= 0` would send a not-a-number the other way.
bool NotAbove(float value) {
    return !(value > 0.0f);
}

// The tail both float gates fall into: 2 while the bit is clear, 0 once it is
// set.
unsigned Unblocked(void* self) {
    return (~(At<unsigned>(self, 0x114) >> 10)) & 2u;
}

}  // namespace

unsigned NFS_THISCALL ModeGate_4e7470(void* self) {
    const int mode = At<int>(self, 0x150);

    if (mode == 1) {
        if (NotAbove(Gate(0x58))) {
            return Unblocked(self);
        }
        if ((At<unsigned>(self, 0x114) & kBlocked) != 0) {
            return 0;
        }
        void* const owner = Global<void*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
        if (owner == nullptr) {
            return 0;
        }
        const unsigned state = At<unsigned>(owner, 0x1d4);
        if (state != 0 && state != 1) {
            return 0;
        }
        return 1;
    }

    if (mode == 0) {
        // The mirror of the branch above: here the gate being open is what
        // answers zero, and the closed gate falls through to the bit.
        return NotAbove(Gate(0x54)) ? Unblocked(self) : 0u;
    }

    if (mode != -1) {
        return 2;
    }
    return Unblocked(self);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004e7470, nfs::audio::ModeGate_4e7470);
NFS_DIAGNOSTIC_CODE(0x004e7470, nfs::audio::ModeGate_4e7470);
