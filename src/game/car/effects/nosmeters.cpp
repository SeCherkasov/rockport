#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/mid_rdata_numeric_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include <bit>
#include "game/car/powertrain/engine_drivetrain.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/car/powertrain/engineracer.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Two neighbouring slots of the same table -- 62 and 63 of vtable_008AB6A0,
// 67 and 68 of vtable_008ABF34 -- and the same object: the nitrous of a car,
// its charge at +0xF8, its recharge fraction at +0x100 and the three meters at
// +0x90, +0x94 and +0x98 that the gauge reads.
//
// Both take the step object the attribute helpers walk with and the seconds
// that went by, and both lean on the same four: 0x0066BB30 which of three
// states the block is in, 0x0066BC10 and 0x0066BC40 the two ends of a range,
// 0x0066BC60 the point between an owner's ends and 0x0066BCC0 the sample
// itself. All five are ours.

namespace nfs::car {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

float Constant(unsigned address) { return Global<const float>(address); }

inline long double Wide(float value) { return value; }

void* Part(void* self, unsigned offset) {
    return static_cast<unsigned char*>(self) + offset;
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

using AskFn = unsigned char NFS_THISCALL(void* object);
using ValueFn = long double NFS_THISCALL(void* object);
using KindFn = int NFS_THISCALL(void* object);

// 0x0066BB30, ours -- nfs::math::StateOfBlock. cdecl, one argument.
using StateFn = int(const void* owner);
// 0x0066BC10 and 0x0066BC40, ours -- nfs::math::BlendedRatio and
// ReduceByFraction. cdecl, two arguments, and neither rounds on the way out.
using EdgeFn = long double(void* handle, void* step);
// 0x0066BC60, ours -- nfs::math::LerpBetweenOwnerEnds. cdecl, three
// arguments, wide answer; 0x00692C50 compares it without rounding at all.
using LerpFn = long double(const void* first, const void* second,
                           const void* nudge);
// 0x0066BCC0, ours. cdecl, six arguments, wide answer.
// 0x00401AE0, ours -- nfs::math::InverseLerp_401ae0. cdecl, three floats,
// and it rounds the quotient itself.
using RampFn = float(float value, float low, float high);
// 0x00401DA0, ours -- nfs::math::Smaller. cdecl, two floats.
using MinFn = float(float left, float right);

constexpr unsigned kState = 0x0066bb30u;
constexpr unsigned kLowEnd = 0x0066bc10u;
constexpr unsigned kHighEnd = 0x0066bc40u;
constexpr unsigned kLerp = 0x0066bc60u;
constexpr unsigned kRamp = 0x00401ae0u;
constexpr unsigned kMin = 0x00401da0u;

constexpr auto kZero = NFS_DATA_LOCATION(sharedFloatZero);     // 0.0f
constexpr auto kOne = NFS_DATA_LOCATION(sharedUnitAndBaseInterface);      // 1.0f
constexpr auto kHalfDown = NFS_DATA_LOCATION(sharedFloatNegativeHalf); // -0.5f
constexpr auto kPerMinute = NFS_DATA_LOCATION(rdata_008A9394);// 9.549296f, radians a second to
                                            // turns a minute
constexpr auto kTiny = NFS_DATA_LOCATION(sharedVehicleAndMathEpsilon);     // 1e-6f
constexpr auto kMeterRate = NFS_DATA_LOCATION(rdata_008AAD94);// 20.0f
constexpr auto kSpeedScale = NFS_DATA_LOCATION(sharedMilesPerHourPerMetrePerSecond);  // 2.23699f
constexpr auto kFastMark = NFS_DATA_LOCATION(rdata_008AAC84); // 10.0f
constexpr auto kSlowMark = NFS_DATA_LOCATION(rdata_008AAC18); // 5.0f

}  // namespace

// 0x00692C50, slot 62. Walk the three meters one step towards where the
// sample says they should be. thiscall, two stack arguments, `ret 0x8`, no
// answer.
//
// The block at +0x130 has to be in some state at all: state zero puts all
// three meters down and leaves. Otherwise the target of the first meter is
// where +0x8C sits between 0 and a half, and three things take it down to
// nothing instead -- the object at +0x4C saying so through its slot +0x10,
// and, in state one only, the owner's own point standing above the turn rate
// at +0xEC.
//
// The rate the meter walks at is not one rate but two: +0x04 of the record at
// +0x138 going down and +0x10 going up, each refusing to divide below 1e-6 and
// putting the meter straight on the target instead. Each walk stores twice --
// the original's `fst` puts the narrow copy down before the comparison that
// decides whether the target replaces it -- and both stores are written out
// here.
//
// What the sample is asked for is the meter clamped to [0, 1]; the answer goes
// to +0x98 and the second word it writes through is what the third meter walks
// towards, at a flat 20 a second.
void NFS_THISCALL EngineRacer_DoInduction(void* self, void* nudge,
                                         float elapsed) {
    auto* const engine = static_cast<EngineRacer*>(self);
    const int state = ::nfs::CodeAt<StateFn>(kState)(Part(self, 0x130));
    if (state == 0) {
        At<float>(self, 0x90) = Constant(NFS_LOCATION_ADDRESS(kZero));
        At<float>(self, 0x98) = Constant(NFS_LOCATION_ADDRESS(kZero));
        At<float>(self, 0x94) = Constant(NFS_LOCATION_ADDRESS(kZero));
        return;
    }

    volatile float wantedSlot = ::nfs::CodeAt<RampFn>(kRamp)(
        At<float>(self, 0x8c), 0.0f, 0.5f);
    float wanted = wantedSlot;

    volatile float turnSlot = Wide(engine->field_ec) * Constant(NFS_LOCATION_ADDRESS(kPerMinute));
    const float turn = turnSlot;

    void* const gate = Part(self, 0x4c);
    if (Slot<AskFn>(gate, 0x10)(gate) != 0) {
        wanted = 0.0f;
    }

    if (state == 1) {
        if (::nfs::CodeAt<LerpFn>(kLerp)(Part(self, 0x144), Part(self, 0x130),
                                         nudge) > turn) {
            wanted = 0.0f;
        }
    }

    void* const rates = engine->field_138;
    if (At<float>(self, 0x90) > wanted) {
        const long double falling = At<float>(rates, 0x04);
        if (falling > Constant(NFS_LOCATION_ADDRESS(kTiny))) {
            const long double moved =
                Wide(At<float>(self, 0x90)) - Wide(elapsed) / falling;
            At<float>(self, 0x90) = static_cast<float>(moved);
            if (!(moved > wanted)) {
                At<float>(self, 0x90) = wanted;
            }
        } else {
            At<float>(self, 0x90) = wanted;
        }
    } else if (At<float>(self, 0x90) < wanted) {
        const long double rising = At<float>(rates, 0x10);
        if (rising > Constant(NFS_LOCATION_ADDRESS(kTiny))) {
            const long double moved =
                Wide(elapsed) / rising + At<float>(self, 0x90);
            At<float>(self, 0x90) = static_cast<float>(moved);
            if (!(moved < wanted)) {
                At<float>(self, 0x90) = wanted;
            }
        } else {
            At<float>(self, 0x90) = wanted;
        }
    }

    const float held = At<float>(self, 0x90);
    long double clamped;
    if (held < Constant(NFS_LOCATION_ADDRESS(kOne))) {
        clamped = Constant(NFS_LOCATION_ADDRESS(kZero)) > held ? Constant(NFS_LOCATION_ADDRESS(kZero)) : held;
    } else {
        clamped = Constant(NFS_LOCATION_ADDRESS(kOne));
    }
    volatile float clampedSlot = clamped;
    const float at = clampedSlot;
    At<float>(self, 0x90) = static_cast<float>(clamped);

    float target;
    At<float>(self, 0x98) = static_cast<float>(::nfs::car::EngineTuning::Boost({
        reinterpret_cast<unsigned>(Part(self, 0x144)),
        reinterpret_cast<unsigned>(Part(self, 0x130)), std::bit_cast<unsigned>(turn),
        std::bit_cast<unsigned>(at), reinterpret_cast<unsigned>(nudge),
        reinterpret_cast<unsigned>(&target)}));

    if (At<float>(self, 0x94) > target) {
        const long double moved = Wide(At<float>(self, 0x94)) -
                                  Wide(elapsed) * Constant(NFS_LOCATION_ADDRESS(kMeterRate));
        At<float>(self, 0x94) =
            static_cast<float>(moved > target ? moved : Wide(target));
    } else if (At<float>(self, 0x94) < target) {
        const long double moved = Wide(elapsed) * Constant(NFS_LOCATION_ADDRESS(kMeterRate)) +
                                  At<float>(self, 0x94);
        At<float>(self, 0x94) =
            static_cast<float>(moved < target ? moved : Wide(target));
    }
}

// 0x00692930, slot 63. Spend the charge while it is being asked for and put it
// back when it is not. thiscall, three stack arguments, `ret 0xC`, and the
// answer is the multiplier the caller scales by.
//
// The object at +0x54 refusing through its slot +0x2C answers 1 and does
// nothing else. Everything after that hangs on one byte the caller passes,
// which is only honoured when all of these hold: the gear count at +0x84 is at
// least two, +0x8C is above zero, the object at +0x78 does not object through
// its slot +0x04, and the speed is not below one of two marks -- 10 when the
// object at +0x54 says no through slot +0x20, 5 when it says yes.
//
// The rate the charge comes back at is read off the curve at +0x124 -- flat
// +0x0C below the mark at +0x1C and rising to +0x14 by +0x18 above it -- and
// stays zero until the gear count allows it.
//
// Spending is elapsed over the top end of the range at +0x11C, and two things
// cancel it outright: the byte at 0x00937804 and the object at +0x48 answering
// 6 through its slot +0x58. What is left is scaled by the object at +0x118,
// down by a half of what it answers while spending and up by the whole of it
// while recharging.
float NFS_THISCALL EngineRacer_DoNos(void* self, void* step, float elapsed,
                                        bool wanted) {
    auto* const engine2 = static_cast<EngineRacer*>(self);
    void* const owner = Part(self, 0x54);
    if (Slot<AskFn>(owner, 0x2c)(owner) == 0) {
        return Constant(NFS_LOCATION_ADDRESS(kOne));
    }

    void* const engine = engine2->field_48;
    volatile float speedSlot =
        Slot<ValueFn>(engine, 0x98)(engine) * Constant(NFS_LOCATION_ADDRESS(kSpeedScale));
    float rate = 0.0f;
    const float speed = speedSlot;

    void* const source = engine2->field_34;
    void* const holder = Slot<void* NFS_THISCALL(void*)>(source, 0x20)(source);

    bool armed = false;
    do {
        if (holder == nullptr || Slot<AskFn>(holder, 0x44)(holder) != 0) {
            void* const curve = engine2->field_124;
            const float mark = At<float>(curve, 0x1c);
            if (speed >= mark) {
                if (At<int>(self, 0x84) < 2) {
                    break;
                }
                rate = At<float>(curve, 0x0c);
                const float ramp = ::nfs::CodeAt<RampFn>(kRamp)(
                    speed, mark, At<float>(curve, 0x18));
                rate = static_cast<float>(
                    (Wide(At<float>(curve, 0x14)) - rate) * ramp + rate);
            }
        }
        if (At<int>(self, 0x84) < 2) {
            break;
        }
        if (!(At<float>(self, 0x8c) > Constant(NFS_LOCATION_ADDRESS(kZero)))) {
            break;
        }
        void* const brake = Part(self, 0x78);
        if (Slot<AskFn>(brake, 0x04)(brake) != 0) {
            break;
        }
        armed = wanted;
    } while (false);

    if (speed < Constant(NFS_LOCATION_ADDRESS(kFastMark)) && Slot<AskFn>(owner, 0x20)(owner) == 0) {
        armed = false;
    } else if (speed < Constant(NFS_LOCATION_ADDRESS(kSlowMark)) &&
               Slot<AskFn>(owner, 0x20)(owner) != 0) {
        armed = false;
    }

    volatile float spanSlot = ::nfs::CodeAt<EdgeFn>(kHighEnd)(
        Part(self, 0x11c), step);
    const float span = spanSlot;
    float answer = 1.0f;
    if (!(span > Constant(NFS_LOCATION_ADDRESS(kZero)))) {
        engine2->field_f8 = 0.0f;
        At<float>(self, 0x100) = 0.0f;
        return answer;
    }

    const float back = At<float>(engine2->field_124, 0x00);

    if (armed && engine2->field_f8 > Constant(NFS_LOCATION_ADDRESS(kZero))) {
        volatile float spentSlot = Wide(elapsed) / Wide(span);
        float spent = spentSlot;
        if (Global<const unsigned char>(NFS_AT(bss_00937804)) != 0 ||
            Slot<KindFn>(engine, 0x58)(engine) == 6) {
            spent = 0.0f;
        }
        void* const modifier = engine2->field_118;
        if (modifier != nullptr) {
            volatile float scaledSlot =
                (Slot<ValueFn>(modifier, 0x04)(modifier) * Constant(NFS_LOCATION_ADDRESS(kHalfDown)) +
                 Constant(NFS_LOCATION_ADDRESS(kOne))) *
                Wide(spent);
            spent = scaledSlot;
        }
        engine2->field_f8 =
            static_cast<float>(Wide(engine2->field_f8) - Wide(spent));
        answer = static_cast<float>(
            ::nfs::CodeAt<EdgeFn>(kLowEnd)(Part(self, 0x11c), step));
        At<float>(self, 0x100) = 1.0f;
        const float left = engine2->field_f8;
        engine2->field_f8 = left > Constant(NFS_LOCATION_ADDRESS(kZero)) ? left : Constant(NFS_LOCATION_ADDRESS(kZero));
        return answer;
    }

    if (At<float>(self, 0x100) > Constant(NFS_LOCATION_ADDRESS(kZero)) &&
        back > Constant(NFS_LOCATION_ADDRESS(kZero))) {
        const long double moved =
            Wide(At<float>(self, 0x100)) - Wide(elapsed) / Wide(back);
        At<float>(self, 0x100) = static_cast<float>(moved);
        if (!(moved > Constant(NFS_LOCATION_ADDRESS(kZero)))) {
            At<float>(self, 0x100) = Constant(NFS_LOCATION_ADDRESS(kZero));
        }
        return answer;
    }

    if (engine2->field_f8 < Constant(NFS_LOCATION_ADDRESS(kOne)) && rate > Constant(NFS_LOCATION_ADDRESS(kZero))) {
        // `fst`, not `fstp`: the narrow copy is what the modifier scales and
        // the wide one is what walks on when there is no modifier.
        const long double quotient = Wide(elapsed) / Wide(rate);
        volatile float quotientSlot = quotient;
        void* const modifier = engine2->field_118;
        long double gain;
        if (modifier != nullptr) {
            gain = (Slot<ValueFn>(modifier, 0x04)(modifier) + Constant(NFS_LOCATION_ADDRESS(kOne))) *
                   Wide(quotientSlot);
        } else {
            gain = quotient;
        }
        engine2->field_f8 = ::nfs::CodeAt<MinFn>(kMin)(
            static_cast<float>(gain + engine2->field_f8), 1.0f);
    }
    At<float>(self, 0x100) = Constant(NFS_LOCATION_ADDRESS(kZero));
    return answer;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00692c50, nfs::car::EngineRacer_DoInduction);
NFS_DIAGNOSTIC_CODE(0x00692c50, nfs::car::EngineRacer_DoInduction);
NFS_BIND_CODE(0x00692930, nfs::car::EngineRacer_DoNos);
NFS_DIAGNOSTIC_CODE(0x00692930, nfs::car::EngineRacer_DoNos);
