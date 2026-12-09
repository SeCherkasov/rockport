#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/audio/speech/ramp_storage.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/time/published_clock_ticks.h"
#include "game/audio/speech/current_sound_ai.h"
#include "core/field.h"
#include "game/render/device/render_pass_publication.h"
#include "game/render/lighting/sky_lighting_state.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/scalar/sine.h"
#include "game/world/legacy/simple_model_animation_axes.h"
#include "game/camera/original_data/objects.h"
#include "game/math/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// The second file of scalar work, holding what the first one had no room for:
// the sine the game uses on a sixteen-bit angle, the angle-wrapping helpers,
// the ramps that read one field and write another through a global, and the
// two cursors that live entirely in static storage.
//
// The same rule about unordered comparisons applies as in fields.cpp: each
// test is written as the negation the original tests, so a NaN falls where it
// falls there.

namespace nfs::math {
namespace {

inline float Absolute(float value) {
    float result;
    __asm__("fabs" : "=t"(result) : "0"(value));
    return result;
}

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        reinterpret_cast<const char*>(self) + offset);
}

inline long double Wide(float value) { return value; }

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

inline float& Global(unsigned address) {
    return *reinterpret_cast<float*>(address);
}

}  // namespace

// Whichever of an angle, that angle a turn on, and that angle a turn back sits
// nearest a reference. Degrees, so a turn is three hundred and sixty.
float NFS_STDCALL NearestTurn(float reference, float angle) {
    // The reference distance is the one value the original keeps: `fabs` at
    // 0x0046B98B leaves it on the register stack and every comparison below
    // reads it from there. The other four go out to memory the instruction
    // after they are made (`fstp` at 0x0046B997, 0x0046B9A5, 0x0046B9B2 and
    // 0x0046B9C0) and come back rounded, and the turn a step on is measured
    // from the rounded copy, not from the sum. Slots, not types: floats alone
    // in the expression give GCC no reason to narrow anything at -O3.
    const long double here = Absolute(reference - angle);
    volatile float aheadSlot = angle + Constant(NFS_AT_INT(sharedDegreesPerTurn));
    const float ahead = aheadSlot;
    volatile float toAheadSlot = Absolute(reference - ahead);
    const float toAhead = toAheadSlot;
    volatile float behindSlot = angle - Constant(NFS_AT_INT(sharedDegreesPerTurn));
    const float behind = behindSlot;
    volatile float toBehindSlot = Absolute(reference - behind);
    const float toBehind = toBehindSlot;
    if (toAhead < here && toAhead < toBehind) {
        return ahead;
    }
    if (toBehind < here && toBehind < toAhead) {
        return behind;
    }
    return angle;
}

// The difference between two neighbouring entries of a table of hundred-and-
// thirty-two-byte records, where the entry is named by the address of one of
// them rather than by its index. Off either end the value is nought below and
// one above, so the difference goes to zero rather than running off the table.
//
// `long double`: every one of the four exits ends on `fsub st,st(1)` with the
// difference left in st(0) and never stored (0x0046E56B, 0x0046E593,
// 0x0046E5C5), so the original hands the caller an unrounded number at each of
// them. `camera/publishmotionpair.cpp` declares it the same way now; its two
// call sites take the wide answer and round it themselves, because the
// original rounds one of the two (`fstp [esp+0x1c]` at 0x0047F71C) and keeps
// the other (`fst [esp+0x18]` at 0x0047F729).
long double NFS_STDCALL TableStepAt(const char* entry, const void* table) {
    int index = 0;
    if (table != nullptr) {
        index = static_cast<int>(entry - static_cast<const char*>(table) - 0x28) /
                0x84;
    }
    const int next = index + 1;

    // The absent table is not a separate answer: the original loads nought
    // twice (0x0046E55C and 0x0046E562) and falls into the same subtraction
    // every other path ends on. Returning the constant instead would hand the
    // caller a four-byte value where the original hands one off the register
    // stack, and would answer +0 where the original answers whatever
    // `0x00890968 - 0x00890968` is.
    float ahead = Constant(NFS_AT_INT(sharedFloatZero));
    float here = Constant(NFS_AT_INT(sharedFloatZero));
    if (table != nullptr) {
        if (next < 0) {
            ahead = Constant(NFS_AT_INT(sharedFloatZero));
        } else if (next < At<short>(table, 0x14)) {
            ahead = At<float>(table, next * 0x84 + 0x38);
        } else {
            ahead = Constant(NFS_AT_INT(sharedUnitAndBaseInterface));
        }

        if (index < 0) {
            here = Constant(NFS_AT_INT(sharedFloatZero));
        } else if (index < At<short>(table, 0x14)) {
            here = At<float>(table, index * 0x84 + 0x38);
        } else {
            here = Constant(NFS_AT_INT(sharedUnitAndBaseInterface));
        }
    }
    return Wide(ahead) - here;
}

// Two records the same to within a thousandth in three of their fields and
// exactly equal in a fourth. The three floats are indexed by word and the
// last by byte, which is not a mistake: the byte lives in a packed array that
// starts where the third float array ends.
bool RecordsMatch(const void* first, unsigned firstIndex, const void* second,
                  unsigned secondIndex) {
    const float tolerance = Constant(NFS_AT_INT(earlySharedFloat0p001));
    if (Absolute(At<float>(first, firstIndex * 4 + 0x4c) -
                 At<float>(second, secondIndex * 4 + 0x4c)) > tolerance) {
        return false;
    }
    if (Absolute(At<float>(first, firstIndex * 4 + 0x54) -
                 At<float>(second, secondIndex * 4 + 0x54)) > tolerance) {
        return false;
    }
    if (Absolute(At<float>(first, firstIndex * 4 + 0x74) -
                 At<float>(second, secondIndex * 4 + 0x74)) > tolerance) {
        return false;
    }
    return At<unsigned char>(first, firstIndex + 0x7c) ==
           At<unsigned char>(second, secondIndex + 0x7c);
}

// A ramp between two marks a record keeps, written to a global. Below the
// first mark it is one, above the second nought, and between them it falls
// from one to nought.
void PublishRampBetweenMarks() {
    void* const owner = *reinterpret_cast<void**>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
    if (owner == nullptr) {
        return;
    }
    const void* const marks = At<const void*>(owner, 0x184);
    const float value = At<float>(owner, 0x140);
    const float low = At<float>(marks, 0x24);
    const float high = At<float>(marks, 0x28);
    if (value >= low && !(value > high)) {
        Global(NFS_AT_INT(speechActivityRamp)) =
            Constant(NFS_AT_INT(sharedUnitAndBaseInterface)) - (value - low) / (high - low);
        return;
    }
    if (value < low) {
        Global(NFS_AT_INT(speechActivityRamp)) = Constant(NFS_AT_INT(sharedUnitAndBaseInterface));
        return;
    }
    Global(NFS_AT_INT(speechActivityRamp)) = Constant(NFS_AT_INT(sharedFloatZero));
}

// A gate that opens once a field has climbed past a mark, with the answer
// held to the unit range and then taken onto a narrow band. Everything about
// the object that is not ready yet gives one.
float NFS_THISCALL GateOfField(const void* self, float value) {
    if (At<unsigned char>(self, 0x134) != 0) {
        return Constant(NFS_AT_INT(sharedUnitAndBaseInterface));
    }
    if (At<float>(self, 0xd0) < Constant(NFS_AT_INT(sharedFloatZero))) {
        return Constant(NFS_AT_INT(sharedUnitAndBaseInterface));
    }
    if (At<int>(self, 0xf8) < 2) {
        return Constant(NFS_AT_INT(sharedUnitAndBaseInterface));
    }
    float scaled = (value - Constant(NFS_AT_INT(sharedFloat13p4109))) * Constant(NFS_AT_INT(rdata_008AB234));
    if (!(scaled < Constant(NFS_AT_INT(sharedUnitAndBaseInterface)))) {
        scaled = Constant(NFS_AT_INT(sharedUnitAndBaseInterface));
    } else if (Constant(NFS_AT_INT(sharedFloatZero)) > scaled) {
        scaled = Constant(NFS_AT_INT(sharedFloatZero));
    }
    return scaled * Constant(NFS_AT_INT(sharedFloat0p14999998)) + Constant(NFS_AT_INT(sharedFloat0p85));
}

// A second gate on the same pattern, this one reading an angle and giving the
// fraction of a slice it has turned through. Every early exit is nought.
float RampOfTurn(const void* self) {
    if (!(At<float>(self, 0x70) > Constant(NFS_AT_INT(rdata_00894727, __builtin_offsetof(::nfs::copy::Rdata_00894727, field_05))))) {
        return Constant(NFS_AT_INT(sharedFloatZero));
    }
    // The turn rides the register stack from the load at 0x0046EDCA to the
    // last multiply, never stored, so it is wide throughout. Each of the two
    // sums below is a different matter: `fst DWORD PTR [esp+0x4]` at
    // 0x0046EDF1 and 0x0046EE0E stores it and keeps it, and the guard against
    // zero that follows each store reads the unrounded copy while the next
    // step -- the addition, then the comparison with one and the answer --
    // reads the slot back.
    long double turn = At<float>(self, 0x84);
    if (turn < Constant(NFS_AT_INT(sharedFloatZero))) {
        turn = -turn;
    }
    const long double wideFirst =
        (turn * Constant(NFS_AT_INT(sharedDegreesPerTurn)) - Constant(NFS_AT_INT(rdata_00894820))) *
        Constant(NFS_AT_INT(sharedFloat0p025));
    volatile float firstSlot = static_cast<float>(wideFirst);
    const float first = firstSlot;
    if (!(wideFirst > Constant(NFS_AT_INT(sharedFloatZero)))) {
        return Constant(NFS_AT_INT(sharedFloatZero));
    }
    const long double wideSecond = Wide(first) + Constant(NFS_AT_INT(earlySharedFloat0p1));
    volatile float secondSlot = static_cast<float>(wideSecond);
    const float second = secondSlot;
    if (!(wideSecond > Constant(NFS_AT_INT(sharedFloatZero)))) {
        return Constant(NFS_AT_INT(sharedFloatZero));
    }
    if (Constant(NFS_AT_INT(sharedUnitAndBaseInterface)) < second) {
        return Constant(NFS_AT_INT(sharedUnitAndBaseInterface));
    }
    return second;
}

// A field walked toward a target by a hundredth a frame and pinned at the
// ends. It only moves when the two marks it sits between are far enough
// apart to leave room for it.
void NFS_THISCALL WalkFieldToTarget(void* self, float target) {
    float lower = At<float>(self, 0x20);
    float upper = At<float>(self, 0x24);
    if (lower < upper) {
        const float swap = lower;
        lower = upper;
        upper = swap;
    }
    if (!(lower - upper > Constant(NFS_AT_INT(sharedRaceAndMathFloat0p01)))) {
        return;
    }
    if (target > At<float>(self, 0x20)) {
        const float raised = At<float>(self, 0x20) + Constant(NFS_AT_INT(sharedRaceAndMathFloat0p01));
        ::nfs::StoreWord<float>(self, 0x20, raised);
        if (raised >= Constant(NFS_AT_INT(sharedUnitAndBaseInterface))) {
            At<unsigned>(self, 0x20) = 0x3f800000;
        }
        return;
    }
    const float lowered = At<float>(self, 0x20) - Constant(NFS_AT_INT(sharedRaceAndMathFloat0p01));
    ::nfs::StoreWord<float>(self, 0x20, lowered);
    if (lowered <= Constant(NFS_AT_INT(sharedFloatZero))) {
        At<unsigned>(self, 0x20) = 0;
    }
}

// The blend between two camera distances, from how far along a run the player
// is. The numerator is held inside the range before the division, so the
// blend never leaves nought to one however far past either mark the value has
// gone.
void PublishRunBlend() {
    const unsigned blendScaleAddress = NFS_ADDR(::nfs::render::PublishedRenderPass().blendScale);
    const unsigned effectLevelAddress = NFS_ADDR(::nfs::render::PublishedRenderPass().effectLevel);
    const void* const owner = ::nfs::render::CurrentSkyLightingState();
    const void* const other =
        reinterpret_cast<::nfs::copy::Bss_00919650*>(
            NFS_AT_INT(bss_00919650))->field_68;
    float value = At<float>(owner, 0x188) - Global(NFS_AT_INT(data_009018F0));
    const float span = Global(NFS_AT_INT(data_009018EC)) - Global(NFS_AT_INT(data_009018F0));
    const float bias = At<float>(other, 0x290);
    if (value < Constant(NFS_AT_INT(sharedFloatZero))) {
        value = Constant(NFS_AT_INT(sharedFloatZero));
    }
    if (value > span) {
        value = span;
    }
    Global(blendScaleAddress) = value / span * (Constant(NFS_AT_INT(sharedUnitAndBaseInterface)) - bias);
    Global(effectLevelAddress) =
        (Global(NFS_AT_INT(data_009018E8)) - Global(NFS_AT_INT(data_009018E4))) * Global(blendScaleAddress) +
        Global(NFS_AT_INT(data_009018E4));
}

// Two heading integrators kept entirely in static storage: each takes the
// difference between the driven value and what it was, scales it, adds it to
// a running heading and brings that back inside a turn.
void SimpleModelAnim_Update() {
    const float driven =
        static_cast<float>(*reinterpret_cast<const int*>(NFS_AT_INT(publishedWorldClockTicks))) *
        Constant(NFS_AT_INT(sharedQuarterMillisecond));

    auto& [first, second] = world::SimpleModelAnimationAxes();
    first.phase =
        (driven - first.previousTime) * first.phaseScale +
        first.phase;
    first.previousTime = driven;
    if (first.phase >= Constant(NFS_AT_INT(sharedDegreesPerTurn))) {
        first.phase -= Constant(NFS_AT_INT(sharedDegreesPerTurn));
    }

    second.phase =
        (driven - second.previousTime) * second.phaseScale +
        second.phase;
    second.previousTime = driven;
    if (second.phase >= Constant(NFS_AT_INT(sharedDegreesPerTurn))) {
        second.phase -= Constant(NFS_AT_INT(sharedDegreesPerTurn));
    }
}

}  // namespace nfs::math

NFS_BIND_CODE(0x0046b980, nfs::math::NearestTurn);
NFS_DIAGNOSTIC_CODE(0x0046b980, nfs::math::NearestTurn);
NFS_BIND_CODE(0x0046e530, nfs::math::TableStepAt);
NFS_DIAGNOSTIC_CODE(0x0046e530, nfs::math::TableStepAt);
NFS_BIND_CODE(0x0046d160, nfs::math::RecordsMatch);
NFS_DIAGNOSTIC_CODE(0x0046d160, nfs::math::RecordsMatch);
NFS_BIND_CODE(0x00704570, nfs::math::PublishRampBetweenMarks);
NFS_DIAGNOSTIC_CODE(0x00704570, nfs::math::PublishRampBetweenMarks);
NFS_BIND_CODE(0x0068e180, nfs::math::GateOfField);
NFS_DIAGNOSTIC_CODE(0x0068e180, nfs::math::GateOfField);
NFS_BIND_CODE(0x0046edb0, nfs::math::RampOfTurn);
NFS_DIAGNOSTIC_CODE(0x0046edb0, nfs::math::RampOfTurn);
NFS_BIND_CODE(0x005d8d00, nfs::math::WalkFieldToTarget);
NFS_DIAGNOSTIC_CODE(0x005d8d00, nfs::math::WalkFieldToTarget);
NFS_BIND_CODE(0x006c83d0, nfs::math::PublishRunBlend);
NFS_DIAGNOSTIC_CODE(0x006c83d0, nfs::math::PublishRunBlend);
NFS_BIND_CODE(0x0073d320, nfs::math::SimpleModelAnim_Update);
NFS_DIAGNOSTIC_CODE(0x0073d320, nfs::math::SimpleModelAnim_Update);
