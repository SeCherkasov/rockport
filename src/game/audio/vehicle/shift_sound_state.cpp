#if defined(__i386__)
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/time/published_clock_ticks.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/field.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/vehicle/shift_sound_controller.h"
#include "game/audio/vehicle/shift_sound_fields.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
float LargerThenCapped(float left, float right, float cap);
using LargerThenCappedFn = float(float left, float right, float cap);
}  // namespace nfs::math

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void* NFS_THISCALL Attrib_Gen_shiftpattern_Down_Engaging_Fall_RPM(void* owner);
void* NFS_THISCALL Attrib_Gen_shiftpattern_Up_Engage(void* owner);
void* NFS_THISCALL Attrib_Gen_shiftpattern_Up_Engage_Curve(void* owner);
}  // namespace nfs::attrib
namespace nfs::math {
long double NFS_THISCALL InterpolateKeyedTable(const void* self, float key);
}  // namespace nfs::math

// SFXCTL_Shifting (engine-audio gear shift), x87-heavy bodies.

namespace nfs::audio {
using namespace shift;
namespace {

template <typename Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

// Graph::GetValue (0x00653790), thiscall, `ret 0x4`, answer in st(0).
using GraphValue = long double NFS_THISCALL(const void* graph, float key);
// Attrib::Gen::shiftpattern getters: no stack arguments (bare `ret`) or
// one index (`ret 0x4`).
using PatternCount = int NFS_THISCALL(void* pattern);
using PatternGet = void* NFS_THISCALL(void* pattern);
using PatternIndex = void* NFS_THISCALL(void* pattern, unsigned index);
// Slots 0x34, 0x44 and 0x4C (no stack arguments), 0x004AB8C0, answer in
// st(0).
using SourceWideValue = long double NFS_THISCALL(void* self);

float Narrow(long double value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}

unsigned FloatBits(float value) {
    unsigned bits = 0;
    __builtin_memcpy(&bits, &value, sizeof bits);
    return bits;
}

// One `fstp DWORD PTR [esp]` of a wide value into an argument word.
unsigned NarrowWord(long double value) {
    return FloatBits(Narrow(value));
}

}  // namespace

void ShiftSoundController::StartRamp(ShiftSoundRamp& ramp, unsigned from, unsigned to,
                                     unsigned length, unsigned shape) {
    ramp.Initialize(from, to, static_cast<int>(length), shape);
}

// The engine object: +0x30 of the owner at +0x28.
void* ShiftSoundController::EngineState() const {
    return At<void*>(voice, 0x30);
}

// The shift pattern's layout: +0x08 of the instance at +0x34.
void* ShiftSoundController::PatternLayout() const {
    return At<void*>(pattern, 0x8);
}

// fild of a dword, plus 2^32 (0x00891214) when it is negative: an unsigned
// word made float.
static long double UnsignedValue(const void* base, unsigned offset) {
    long double value =
        static_cast<long double>(At<int>(const_cast<void*>(base), offset));
    if (At<int>(const_cast<void*>(base), offset) < 0) {
        value += NFS_OBJ(sharedUnsigned32WrapFloat);
    }
    return value;
}

// Shared tail 0x004C5012: the graph at +0xC0 at `key` plus the whole
// number at +0x106, clamped to 1000..10000, starts the line at +0x88 flat
// on that value.
void ShiftSoundController::Retune(float key) {
    const long double value =
        ::nfs::Named<GraphValue>(&::nfs::math::InterpolateKeyedTable)(
            &graph, key) +
        static_cast<long double>(static_cast<int>(referenceRpm));
    const unsigned target =
        NarrowWord(::nfs::Named<::nfs::math::LargerThenCappedFn>(&::nfs::math::LargerThenCapped)(
            static_cast<float>(value), 1000.0f, 10000.0f));
    StartRamp(rpmRamp, target, target, 0, 0);
}

// 0x004C4DFD..0x004C4EC6: the engine's +0x80 watched against its value at
// the previous call (the function-local static at 0x00913C40, guard bit 1
// of 0x00913C44).
void ShiftSoundController::WatchThrottle(void* engine) {
    const int now = NFS_OBJ(publishedWorldClockTicks);
    const long double since =
        static_cast<long double>(now - lastThrottleTick) *
        NFS_OBJ(sharedQuarterMillisecond);
    if ((Global<unsigned char>(NFS_AT(bss_00913C44)) & 1) == 0) {
        NFS_OBJ(bss_00913C44) = NFS_OBJ(bss_00913C44) | 1;
        ::nfs::StoreWordAt<unsigned>(NFS_AT(bss_00913C40), At<unsigned>(engine, 0x80));
    }
    bool raised = false;
    // `test ah,0x1` + `jne`: less and unordered skip.
    if (At<float>(engine, 0x80) >= NFS_OBJ(sharedUnitAndBaseInterface, .unity) &&
        throttleRaised == 0) {
        // 0x41 + jne, 0x44 + jp, 0x41 + jne.
        if (since > NFS_OBJ(sharedUnitAndBaseInterface, .unity) &&
            NFS_OBJ(bss_00913C40) == NFS_OBJ(sharedFloatZero) &&
            ::nfs::CodeAt<SourceWideValue>(0x004ab8c0u)(engine) >
                NFS_OBJ(earlySharedFloatFive)) {
            throttleRaised = 1;
            raised = true;
        }
    }
    if (!raised && throttleRaised != 0) {
        lastThrottleTick = now;
        if (At<float>(engine, 0x80) == NFS_OBJ(sharedFloatZero)) {
            throttleRaised = 0;
        }
    }
    ::nfs::StoreWordAt<unsigned>(NFS_AT(bss_00913C40), At<unsigned>(engine, 0x80));
}

// State 1 once the disengage curves run out (0x004C503F..0x004C5181):
// engage, then the gear-gap tables 0x00896418/0x00896408 and the line at
// +0xA4 from the pattern layout.
void ShiftSoundController::Engage(unsigned step) {
    this->state = 2;
    enteredState = 2;
    void* const curve =
        ::nfs::Named<PatternGet>(&::nfs::attrib::Attrib_Gen_shiftpattern_Up_Engage_Curve)(pattern);
    const short first = static_cast<const short*>(
        ::nfs::Named<PatternGet>(&::nfs::attrib::Attrib_Gen_shiftpattern_Up_Engage)(pattern))[0];
    const short second = static_cast<const short*>(
        ::nfs::Named<PatternGet>(&::nfs::attrib::Attrib_Gen_shiftpattern_Up_Engage)(pattern))[1];
    FillGraph(
        curve, graphPoints, 7, static_cast<float>(second),
        static_cast<float>(first));
    elapsedMilliseconds = 0.0f;
    referenceRpm = static_cast<unsigned short>(
        ::nfs::math::IntegerConversion::ToInt32(At<float>(EngineState(), 0x2c)));
    Retune(0.0f);

    const int gap = At<int>(base.car, 0x6c) - 2;
    int index = 0;
    if (gap > 0) {
        index = gap > 3 ? 3 : gap;
    }
    const unsigned length = ::nfs::OpaqueAt<unsigned>(NFS_AT(rdata_00896418))[index];
    void* const engine = EngineState();
    const unsigned level = NarrowWord(
        Slot<SourceWideValue>(engine, 0x34)(engine));
    const unsigned scaled = NarrowWord(
        Slot<SourceWideValue>(engine, 0x34)(engine) *
        ::nfs::OpaqueAt<float>(NFS_AT(rdata_00896408))[index]);
    StartRamp(levelRamp, scaled, level, length, 0);

    void* const layout = PatternLayout();
    StartRamp(engageRamp, At<unsigned>(layout, 0x14), 0,
                At<unsigned>(layout, 0x24), 0);
    SeedPostEffects();
    AdvancePostEffects(step);
    engaged = 1;
}

// State 1 (0x004C4F3B): past the time at +0xF8 the next disengage curve
// of the pattern is loaded, or the shift engages when they run out.
void ShiftSoundController::Disengage(unsigned step, float scaled, float elapsed) {
    if (!(elapsed > curveDuration)) {
        Retune(elapsed);
        return;
    }
    const unsigned stage = ++curveIndex;
    if (stage >= static_cast<unsigned>(::nfs::CodeAt<PatternCount>(
                     0x004ad280u)(pattern))) {
        Engage(step);
        return;
    }
    void* const curve = ::nfs::CodeAt<PatternIndex>(0x004ad2e0u)(
        pattern, stage);
    const short first = static_cast<const short*>(
        ::nfs::CodeAt<PatternIndex>(0x004ad260u)(
            pattern, curveIndex))[0];
    const short second = static_cast<const short*>(
        ::nfs::CodeAt<PatternIndex>(0x004ad260u)(
            pattern, curveIndex))[1];
    FillGraph(
        curve, graphPoints, 7, static_cast<float>(second),
        static_cast<float>(first));
    elapsedMilliseconds = scaled;
    referenceRpm =
        static_cast<unsigned short>(::nfs::math::IntegerConversion::ToInt32(rpmRamp.value));
    Retune(scaled);
}

// 1.0, or 0.0 when slot 0x44 of the owner is below 1500 (0x00896548,
// mask 0x5 + jp: unordered keeps 1.0).
static float RpmGate(void* owner) {
    float gate = 1.0f;
    if (Slot<SourceWideValue>(owner, 0x44)(owner) < NFS_OBJ(rdata_00896548)) {
        gate = 0.0f;
    }
    return gate;
}

// State 4 (0x004C5255): on to state 5.
void ShiftSoundController::BeginRpmRise() {
    if (rpmRamp.complete == 0) {
        return;
    }
    void* const owner = voice;
    this->state = 5;
    enteredState = 5;
    int length = At<int>(PatternLayout(), 0x20);
    if (At<int>(At<void*>(owner, 0x30), 0x8c) < 3) {
        length = ::nfs::math::IntegerConversion::ToInt32(
            static_cast<long double>(length) * NFS_OBJ(rdata_0089644B, .field_01));
    }
    const float gate = RpmGate(owner);
    const long double rpm =
        UnsignedValue(PatternLayout(), 0x4c) * gate;
    void* const again = voice;
    const unsigned target = NarrowWord(
        ::nfs::Named<::nfs::math::LargerThenCappedFn>(&::nfs::math::LargerThenCapped)(
            static_cast<float>(rpm + At<float>(At<void*>(again, 0x30), 0x2c)),
            1000.0f, 10000.0f));
    const unsigned from = NarrowWord(Slot<SourceWideValue>(again, 0x44)(again));
    StartRamp(rpmRamp, from, target, static_cast<unsigned>(length), 5);

    const unsigned volume = NarrowWord(
        static_cast<long double>(NFS_OBJ(data_008EE6C0)) * gate);
    const unsigned fade = NFS_OBJ(data_008EE6C4);
    void* const last = voice;
    const unsigned level = NarrowWord(Slot<SourceWideValue>(last, 0x4c)(last));
    StartRamp(levelRamp, level, volume, fade, 0);
}

// State 5 (0x004C534C): on to state 6.
void ShiftSoundController::BeginRpmFall() {
    if (rpmRamp.complete == 0) {
        return;
    }
    void* const owner = voice;
    this->state = 6;
    enteredState = 6;
    int length = At<int>(PatternLayout(), 0x30);
    if (At<int>(At<void*>(owner, 0x30), 0x8c) < 3 &&
        channel <= 1) {
        length = ::nfs::math::IntegerConversion::ToInt32(
            static_cast<long double>(length) * NFS_OBJ(rdata_0089644B, .field_01));
    }
    const float gate = RpmGate(owner);
    const void* const fall =
        ::nfs::Named<PatternGet>(&::nfs::attrib::Attrib_Gen_shiftpattern_Down_Engaging_Fall_RPM)(pattern);
    void* const again = voice;
    const long double now = Slot<SourceWideValue>(again, 0x44)(again);
    const unsigned target = NarrowWord(now - UnsignedValue(fall, 0x0) * gate);
    const unsigned from = NarrowWord(Slot<SourceWideValue>(again, 0x44)(again));
    StartRamp(rpmRamp, from, target, static_cast<unsigned>(length), 0);

    const unsigned volume = NarrowWord(
        static_cast<long double>(NFS_OBJ(data_008EE6C0)) * gate);
    StartRamp(levelRamp, volume, 0, NFS_OBJ(data_008EE6C4), 0);
}

// State 6 (0x004C542D): on to state 7.
void ShiftSoundController::Settle() {
    if (rpmRamp.complete == 0) {
        return;
    }
    void* const owner = voice;
    this->state = 7;
    enteredState = 7;
    const float idle = At<float>(At<void*>(owner, 0x30), 0x2c);
    void* const layout = PatternLayout();
    const long double spread =
        (Slot<SourceWideValue>(owner, 0x44)(owner) - idle) *
        At<float>(layout, 0x2c);
    void* const again = voice;
    const unsigned to = At<unsigned>(At<void*>(again, 0x30), 0x2c);
    const int length = ::nfs::math::IntegerConversion::ToInt32(
        ::nfs::Named<::nfs::math::LargerThenCappedFn>(&::nfs::math::LargerThenCapped)(
            static_cast<float>(__builtin_fabsl(spread)), 0.0f, 800.0f));
    const unsigned from = NarrowWord(Slot<SourceWideValue>(again, 0x44)(again));
    StartRamp(rpmRamp, from, to, static_cast<unsigned>(length), 5);

    void* const engine = EngineState();
    const unsigned level = NarrowWord(Slot<SourceWideValue>(engine, 0x34)(engine));
    StartRamp(levelRamp, 0, level, 0x3c, 0);
}

// 0x004C4DB0, 1848 bytes. SFXCTL_Shifting::UpdateGearShiftState: the
// engine watch, the step callees, and the shift state machine at +0x38
// (switch 0x004C54E8). Thiscall, `ret 0x4`. The float step is taken as
// its word: the original hands that word on with `push ebp` untouched.
void ShiftSoundController::UpdateState(unsigned word) {
    // 0x41 + jne: only when 0x009142DC is greater than +0x60.
    if (NFS_OBJ(bss_009142DC, .field_00) > deadline &&
        timeoutActive != 0) {
        expired = 1;
        timeoutActive = 0;
    }
    neutral = At<int>(EngineState(), 0x8c) == 0;
    void* const engine = At<void*>(base.car, 0x34);
    if (At<int>(engine, 0x228) == 0) {
        WatchThrottle(engine);
    }
    const int state = this->state;
    enteredState = 0;
    if (state == 0) {
        return;
    }
    AdvanceRpm(word);
    AdvanceLevel(word);
    engageRamp.Advance(word);
    AdvancePostEffects(word);
    float step = 0.0f;
    __builtin_memcpy(&step, &word, sizeof step);
    const long double wide =
        static_cast<long double>(step) * NFS_OBJ(rdata_00896480);
    const float scaled = Narrow(wide);
    const float elapsed = Narrow(wide + elapsedMilliseconds);
    elapsedMilliseconds = elapsed;

    switch (this->state) {
    case 1:
        Disengage(word, scaled, elapsed);
        return;
    case 2:
        if (elapsed > curveDuration) {
            this->state = 3;
            enteredState = 3;
            return;
        }
        referenceRpm = static_cast<unsigned short>(
            ::nfs::math::IntegerConversion::ToInt32(At<float>(EngineState(), 0x2c)));
        Retune(elapsed);
        return;
    case 3:
        if (!(postLevelRamp.complete != 0 &&
              postPitchRamp.complete != 0) &&
            postActive != 0) {
            return;
        }
        FinishShift();
        return;
    case 4:
        BeginRpmRise();
        return;
    case 5:
        BeginRpmFall();
        return;
    case 6:
        Settle();
        return;
    case 7:
        if (rpmRamp.complete != 0) {
            FinishShift();
        }
        return;
    default:
        return;
    }
}

}  // namespace nfs::audio

#endif
