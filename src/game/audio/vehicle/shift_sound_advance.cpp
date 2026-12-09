#if defined(__i386__)
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/audio/vehicle/shift_sound_controller.h"
#include "game/audio/vehicle/shift_sound_fields.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "game/math/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
using namespace shift;
namespace {
template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

using SourceValue = float NFS_THISCALL(void*);

float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

long double FromUnsignedInt(int value) {
    long double result = value;
    if (value < 0) {
        result += Constant(NFS_AT_INT(sharedUnsigned32WrapFloat));
    }
    return result;
}
}  // namespace

// 0x004bbae0
void ShiftSoundController::AdvanceLevel(unsigned step) {
    const unsigned state = this->state - 1u;
    if (state > 6u) {
        return;
    }
    if (state == 1u || state == 2u || state == 6u) {
        void* const source = At<void*>(voice, 0x30);
        volatile float rounded = Slot<SourceValue>(source, 0x34)(source);
        levelRamp.to = rounded;
        levelRamp.Advance(step);
        if (levelRamp.complete != 0) {
            levelRamp.value = rounded;
        }
        return;
    }
    levelRamp.Advance(step);
}

// 0x004bc0c0
void ShiftSoundController::AdvancePostEffects(unsigned step) {
    if (postActive == 0) {
        return;
    }

    postLevelRamp.Advance(step);
    postPitchRamp.Advance(step);
    if (postLevelRamp.complete != 0) {
        postActive = 0;
        postPitch = 0;
        postPitchTarget = 0;
        unk_48 = 0;
        unk_4c = 0;
        postLevel = 0;
        postLevelTarget = 0;
        this->state = 0;
        enteredState = 0;
        return;
    }
    postLevel = ::nfs::math::IntegerConversion::ToInt32(postLevelRamp.value);
    void* const engine = pattern;
    postLevelTarget = At<unsigned>(At<void*>(engine, 0x8), 0x50);
    postPitch = ::nfs::math::IntegerConversion::ToInt32(postPitchRamp.value);
    postPitchTarget = At<unsigned>(At<void*>(engine, 0x8), 0x40);
}

// 0x004bbb60
void ShiftSoundController::AdvanceRpm(unsigned step) {
    if (rpmFallRamp.complete == 0u) {
        void* source = At<void*>(voice, 0x30);
        const float pitch = At<float>(source, 0x2c);

        ShiftSoundRamp* ramp = &rpmFallRamp;
        ramp->to = pitch;
        ramp->Advance(step);
        if (ramp->complete != 0u) {
            ramp->value = pitch;
        }
    }

    const unsigned mode = this->state;
    if (mode - 1u > 6u) {
        return;
    }
    // The seven modes fall into two arms, and modes 3 and 7 are the ones
    // that take the second: the byte index table of the original's switch,
    // 0x004BBC04 in its .text, read out of the image once and kept here.
    static const unsigned char kArms[7] = {0, 0, 1, 0, 0, 0, 1};
    const unsigned arm = kArms[mode - 1u];
    ShiftSoundRamp* ramp = &rpmRamp;
    if (arm == 0u) {
        ramp->Advance(step);
        return;
    }

    void* source = At<void*>(voice, 0x30);
    const float pitch = At<float>(source, 0x2c);
    ramp->to = pitch;
    ramp->Advance(step);
    if (ramp->complete != 0u) {
        ramp->value = pitch;
    }
}

// 0x004bc150
void ShiftSoundController::SeedPostEffects() {
    const void* holder = At<const void*>(voice, 0x30);
    const int mode = At<int>(holder, 0x8c);
    if (mode >= 7) {
        return;
    }

    long double factor = Constant(NFS_AT_INT(sharedUnitAndBaseInterface));
    if (mode == 3) {
        factor = Constant(NFS_AT_INT(rdata_0089642C));
    }
    if (mode == 4) {
        factor = Constant(NFS_AT_INT(
            rdata_0089644B, __builtin_offsetof(::nfs::copy::Rdata_0089644B, field_01)));
    }
    if (mode == 5) {
        factor = Constant(NFS_AT_INT(rdata_00896434));
    }
    if (mode == 6) {
        factor = Constant(NFS_AT_INT(rdata_00896438));
    }

    postActive = 1;

    const void* counts = At<const void*>(pattern, 0x08);
    const long double leadTotal =
        factor * FromUnsignedInt(At<int>(counts, 0x18));
    const long double leadStep =
        static_cast<long double>(At<int>(counts, 0x28)) *
        Constant(NFS_AT_INT(earlySharedFloat0p001));

    ::nfs::StoreWord<float>(&postLevelRamp.duration, 0, leadStep);
    if (leadStep <= Constant(NFS_AT_INT(sharedFloatZero))) {
        Word(postLevelRamp.duration) = 0x3c23d70au;
    }

    postLevelRamp.from = leadTotal;
    postLevelRamp.value = leadTotal;
    SignedWord(postLevelRamp.to) = 0;
    SignedWord(postLevelRamp.shape) = 0;
    postLevelRamp.complete = 0;
    SignedWord(postLevelRamp.elapsed) = 0;

    const void* second = At<const void*>(pattern, 0x08);
    const long double secondTotal = FromUnsignedInt(At<int>(second, 0x1c));
    const long double secondStep =
        static_cast<long double>(At<int>(second, 0x54)) *
        Constant(NFS_AT_INT(earlySharedFloat0p001));

    ::nfs::StoreWord<float>(&postPitchRamp.duration, 0, secondStep);
    if (secondStep <= Constant(NFS_AT_INT(sharedFloatZero))) {
        Word(postPitchRamp.duration) = 0x3c23d70au;
    }

    postPitchRamp.from = secondTotal;
    SignedWord(postPitchRamp.to) = 0;
    postPitchRamp.value = secondTotal;
    SignedWord(postPitchRamp.shape) = 0;
    postPitchRamp.complete = 0;
    SignedWord(postPitchRamp.elapsed) = 0;
}

// 0x004c5510
void ShiftSoundController::Update(unsigned step) {
    unk_30 = 0;
    unk_2f = 0;
    expired = 0;
    upStarted = 0;
    engaged = 0;
    void* const gears = At<void*>(voice, 0x30);
    if (At<int>(gears, 0x8c) > At<int>(gears, 0x90)) {
        BeginUpShift();
    } else if (At<int>(gears, 0x8c) < At<int>(gears, 0x90)) {
        BeginDownShift();
    }
    UpdateState(step);
}
}  // namespace nfs::audio

#endif
