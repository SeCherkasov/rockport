#if defined(__x86_64__)
#include "game/audio/vehicle/hybrid_motor_controller.h"
namespace nfs::audio {
void HybridMotorController::UpdateMixerOutputs() { UpdateHybridSoundMixerOutputs(*this); }
}
#else
#include "game/math/sampling/average.h"
#include "core/field.h"
#include "core/original.h"
#include "game/audio/vehicle/hybrid_motor_controller.h"
#include "game/audio/vehicle/eax_car.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// SFXCTL_HybridMotor_UpdateMixerOutputs, zEAXSound.obj.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline long double Wide(float value) {
    return value;
}

inline int TruncateToInt(long double value) {
    return static_cast<int>(static_cast<long long>(value));
}

}  // namespace


// 0x004BDC30 -- thiscall, bare `ret`: no stack arguments. Slot 12 of
// vtable_00896CBC. One tick of an AI driver's stick: it decides whether the
// driver is leaning on the wheel, then slews both the steering and the throttle
// towards where they should be, a bounded step at a time.
//
// Object fields:
//
//   +0x0C   the stick. [0] is the steering, [1] the throttle, both integers.
//   +0x14   -> +0x34 the four weapon-ish slots counted below.
//   +0x18   the car. 0x004D5BD0 answers its speed; +0xD8 -> +0x78 is the span
//           the reading at +0x84 is measured against.
//   +0x28   the driver's flags: +0xD4 and +0xD5 two bytes, +0x14E a third the
//           lean sets.
//   +0x2C   -> +0x38 the mode.
//   +0x34   the last time the lean was refused. Written from the dword at
//           0x009142DC and read back as a float, which is why it goes through
//           StoreWord: the same four bytes reached by two types is exactly what
//           strict aliasing lets -O3 reorder.
//   +0x78   half the throttle, kept for the next tick.
//   +0x82   a countdown in ticks, reseeded to 60..209 from the generator at
//           0x0045D9A0 whenever it reaches zero.
//   +0x90   a float the lean is refused above.
//
// Three tests gate the lean and they are three separate jumps in the original,
// two of which land one instruction apart and do the same store. `test ah,0x41;
// jne` and `test ah,0x5; jp` are both written here as the condition that keeps
// going, so an unordered comparison refuses the lean exactly as it does there.
// The refusing path stores the clock twice; storing it once is the same store.
//
// Both slews are the same shape and it is not a clamp to a constant: the bound
// is the previous value plus or minus a step, so the value can only move
// 0x3D7 up or 0xC4 down per tick for the steering and 0xBB8 either way for the
// throttle. Reading it as a clamp to a fixed range would let the stick jump.
//
// The last gate counts how many of four slots at +0xCC, +0x110, +0x154 and
// +0x198 are occupied and refuses the throttle write if none are. The original
// converts that count to a float to compare it against 0.0f; the comparison is
// `count > 0` and is written as such.
void HybridMotorController::UpdateMixerOutputs() {
    void* const self = this;
    // 0x004D5BD0 leaves its answer in st(0) at full width and the original
    // compares it there -- `fcomp DWORD PTR ds:0x896484` at 0x004BDC3F --
    // without storing it anywhere first.
    using RandomFn = unsigned(unsigned, void*);

    bool leaning = false;

    // ds:0x00896484 is 30.0f, ds:0x008964F8 is 3.0f.
    const long double speed =
        static_cast<const EaxCar*>(base.car)->VelocityMagnitudeMph();
    if (speed > 30.0L &&
        __builtin_fabsl(Wide(this->samples.mean)) < 30.0L &&
        Wide(this->lastRefusedTime) + 3.0L < Wide(NFS_OBJ(bss_009142DC, .field_00))) {
        leaning = true;
        if (this->leanCountdown == 0) {
            const unsigned rolled = ::nfs::CodeAt<RandomFn>(0x0045d9a0u)(
                0x96u, reinterpret_cast<void*>(NFS_AT(bss_00911FE0)));
            this->leanCountdown =
                static_cast<unsigned short>(rolled + 0x3c);
            At<unsigned char>(this->engine, 0x14e) = 1;
        }
        --this->leanCountdown;
    } else {
        ::nfs::StoreWord(self, 0x34, Global<unsigned>(NFS_AT(bss_009142DC)));
    }

    int* const stick = base.output;
    const int steered = stick[0];
    const int wanted = leaning ? 0x7fff : 0;
    int steer;
    if (wanted > steered + 0x3d7) {
        steer = steered + 0x3d7;
    } else if (wanted < steered - 0xc4) {
        steer = steered - 0xc4;
    } else {
        steer = wanted;
    }
    stick[0] = steer;

    const long double reading = __builtin_fabsl(
        samples.LastRecordedValue());
    void* const bounds = At<void*>(base.car, 0xd8);
    // ds:0x0089096C is 1.0f, ds:0x00890968 is 0.0f.
    const long double ratio =
        1.0L - ((Wide(At<float>(bounds, 0x78)) - reading) /
                Wide(At<float>(bounds, 0x78)));
    const float narrowed = static_cast<float>(ratio);

    long double factor = 0.0L;
    if (ratio > 0.0L) {
        factor = (1.0f < narrowed) ? 1.0L : Wide(narrowed);
    }

    // ds:0x008969BC is 32767.0f.
    int* const stick_again = base.output;
    const int throttled = stick_again[1];
    const int raw = TruncateToInt(factor * Wide(NFS_OBJ(rdata_008969BC, .field_00)));
    int throttle;
    if (raw > throttled + 0xbb8) {
        throttle = throttled + 0xbb8;
    } else if (raw < throttled - 0xbb8) {
        throttle = throttled - 0xbb8;
    } else {
        throttle = raw;
    }

    void* const driver = this->engine;
    if (At<unsigned char>(driver, 0xd5) == 0 &&
        At<unsigned char>(driver, 0xd4) != 0) {
        this->previousThrottle = throttle / 2;
    }

    // The original tests the mode against 3 and then against 0; only zero gets
    // through, so the first test can never be the one that matters.
    if (At<int>(this->shape, 0x38) == 0) {
        void* const slots = At<void*>(base.owner, 0x34);
        int occupied = 0;
        if (At<void*>(slots, 0x0cc) != nullptr) {
            occupied = 1;
        }
        if (At<void*>(slots, 0x110) != nullptr) {
            ++occupied;
        }
        if (At<void*>(slots, 0x154) != nullptr) {
            ++occupied;
        }
        if (At<void*>(slots, 0x198) != nullptr) {
            ++occupied;
        }
        if (occupied > 0) {
            stick_again[1] = throttle;
        }
    }

    if (At<unsigned char>(this->engine, 0xd4) != 0) {
        base.output[1] = this->previousThrottle;
    }
}

}  // namespace nfs::audio


#endif
