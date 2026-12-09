#include "game/audio/vehicle/hybrid_sound_computation.h"
#include "game/audio/controllers/physics_sound_computation.h"
#include "game/audio/curves/range_curve.h"
#include "game/audio/curves/gain_curve.h"
#include "game/math/geometry/legacy_geometry.h"
#include "game/math/curves/curvegraph.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include <algorithm>
#include <bit>
#include <cmath>
namespace nfs::math { unsigned RandomBelow_45d9a0(unsigned, unsigned*); }
namespace nfs::audio {
namespace {
int Add(int value, unsigned delta) { return std::bit_cast<int>(unsigned(value) + delta); }
int Around(int value, int centre, unsigned reach) {
    const int high = Add(centre, reach);
    if (value > high) return high;
    const int low = Add(centre, 0u - reach);
    return value < low ? low : value;
}
template<class Real> struct Arithmetic {
    using Wide = math::Calculation;
    static Wide R(Wide v) { return math::RoundCalculation<Real>(v); }
    static float F(Wide v) { return math::StoreCalculation32(v); }
    static Wide U(unsigned word) { const int value = std::bit_cast<int>(word); return value < 0 ? R(Wide(value) + 4294967296.0) : Wide(value); }
    static Wide Product(unsigned word, Wide factor) {
        const int value = std::bit_cast<int>(word);
        return value < 0 ? R(U(word) * factor) : math::IntegerCalculationProduct<Real>(value, factor);
    }
    static float Lerp(float from, float to, Wide fraction) { return F(R(R(R(Wide(to) - from) * fraction) + from)); }
    static float Fraction(float reach, float span) {
        const Wide wide = R(1.0f - R(R(Wide(span) - reach) / span));
        const float narrow = F(wide);
        return !(wide > 0) ? 0 : narrow > 1 ? 1 : narrow;
    }
    static float Approach(float published, float wanted) {
        const Wide high = R(Wide(published) + .2f);
        if (wanted > high) return F(high);
        const Wide low = R(Wide(published) - .2f);
        return wanted < low ? F(low) : wanted;
    }
    static float Settle(float wanted) {
        const float high = F(R(Wide(wanted) + .2f));
        if (wanted > high) return high;
        const float low = F(R(Wide(wanted) - .2f));
        return wanted < low ? low : wanted;
    }
};
template<class Real> void Mix(HybridSoundRuntime& self, bool dual) {
    using A = Arithmetic<Real>; using Wide = math::Calculation;
    RangeCurve control{0, 1, 0, 35, self.engine->controlReading, 0, 0, {}};
    control.Recalculate();
    const float reach = A::F(std::fabs(A::R(Wide(self.samples.mean) + 10.0f)));
    self.field_d0 = A::Fraction(reach, self.vehicle->bounds->firstSpan);
    self.field_d4 = A::Fraction(reach, self.vehicle->bounds->secondSpan);
    const float first = self.field_d0, second = self.field_d4;
    bool snapping = true;
    if (!dual || self.vehicle->sourceFlag == 0) {
        const bool late = self.vehicle->ownerLate != 0 || self.shape->kind != 0;
        if (late) {
            if (self.shape->kind == 2 || (!dual && self.shape->kind == 7 && self.vehicle->gear != 0)) snapping = false;
        } else if (self.mode->kind == 1) snapping = false;
    }
    HybridSoundBounds* const bounds = self.vehicle->bounds;
    const int ceiling = self.engine->ceiling;
    const float leading = A::Lerp(bounds->leadingFrom, bounds->leadingTo, first);
    const float middle = A::Lerp(bounds->middleFrom, bounds->middleTo, first);
    const float trailing = A::Lerp(bounds->trailingFrom, bounds->trailingTo, second);
    float carried = trailing, scaled = 0;
    if (dual) {
        const float rest = A::Lerp(bounds->restFrom, bounds->restTo, second);
        math::CurveGraphPrefix graph{self.graphPoints, 5};
        const float opening = A::F(A::R(1.0f - math::InterpolateKeyedTable(&graph, self.field_b8)));
        carried = A::F(A::R(A::R(math::InterpolateKeyedTable(&graph, self.field_b8) * trailing) + opening));
        scaled = A::F(A::R(math::InterpolateKeyedTable(&graph, self.field_b8) * rest));
    }
    const float* const foundRest = self.services->RestAttribute();
    const float resting = A::F(A::R(A::R(A::R(Wide(bounds->stationary) - bounds->stationary) * self.field_d4) + *foundRest));
    const int asked = *self.services->FloorAttribute();
    const int floor = std::min(asked, self.engine->ceiling);
    const Wide fraction = control.value;
    const float along = A::Lerp(carried, leading, fraction);
    const float across = dual ? A::F(A::R(A::R(-Wide(scaled) * fraction) + scaled)) : A::F(A::R(fraction * 0.0f));
    const float about = A::Lerp(resting, middle, fraction);
    const Wide difference = A::R(Wide(dual ? 25000 : ceiling) - floor);
    const int count = math::IntegerConversion::ToInt32(A::R(A::R(difference * fraction) + floor));
    if (dual) self.field_80 = 0;
    if (snapping) {
        self.field_c0 = dual ? A::Approach(self.field_c0, along) : A::Settle(along);
        self.field_c4 = dual ? A::Approach(self.field_c4, about) : A::Settle(about);
        self.field_c8 = dual ? A::Approach(self.field_c8, across) : A::Settle(across);
        self.field_cc = Around(count, dual ? self.field_cc : count, 6000);
    } else { self.field_c0 = along; self.field_c4 = about; self.field_c8 = across; self.field_cc = count; }
    if (dual) {
        const int answered = SampleGainCurve(7, self.field_cc, 1);
        self.field_7c = A::F(Wide(answered));
        self.field_7c = A::F(Wide(std::min(self.field_cc, self.engine->ceiling)));
    } else {
        const Wide scaledCount = math::IntegerFloatProduct<Real>(self.field_cc, .00004f);
        const int index = math::IntegerConversion::ToInt32(A::R(scaledCount * 32767.0f));
        const int answered = SampleGainCurve(7, index, 1);
        self.field_7c = A::F(Wide(std::bit_cast<int>(25000u - unsigned(answered))));
    }
    const Wide unit = math::IntegerFloatProduct<Real>(self.engine->volume, std::bit_cast<float>(0x38000100));
    HybridSoundBounds* const body = self.vehicle->bounds;
    Wide leadingCount = A::U(body->leadingCount);
    if (dual) {
        const Wide opening = A::U(body->openingCount);
        const int stepped = math::IntegerConversion::ToInt32(A::R(A::R(A::R(leadingCount - opening) * fraction) + opening));
        leadingCount = stepped;
    }
    const Wide leadingUnit = dual ? math::IntegerCalculationProduct<Real>(int(leadingCount), unit) : A::Product(body->leadingCount, unit);
    int leadingOutput = math::IntegerConversion::ToInt32(A::R(leadingUnit * self.field_c0));
    int middleOutput = math::IntegerConversion::ToInt32(A::R(A::Product(body->middleCount, self.field_c4) * unit));
    int trailingOutput = math::IntegerConversion::ToInt32(A::R(A::Product(body->trailingCount, self.field_c8) * unit));
    if (snapping) {
        leadingOutput = Around(leadingOutput, self.field_38, 7000);
        middleOutput = Around(middleOutput, self.field_3c, 7000);
        trailingOutput = Around(trailingOutput, self.field_40, 7000);
    }
    self.field_38 = leadingOutput; self.field_3c = middleOutput; self.field_40 = trailingOutput;
    self.field_74 = math::IntegerConversion::ToInt32(A::Product(self.vehicle->bounds->leadingCount, unit));
}
}
void SetHybridSoundRange(HybridSoundRuntime& self) {
    math::WithPrecision([&]<class Real> {
        using A = Arithmetic<Real>;
        self.field_24 = self.vehicle->rangeToken;
        HybridSoundBounds* const range = self.vehicle->bounds;
        const int span = std::bit_cast<int>(range->end - range->start);
        self.field_54 = A::F(A::U(range->start)); self.field_58 = 0;
        self.field_5c = A::F(A::R(math::IntegerFloatProduct<Real>(span, range->startShare) + A::U(range->start)));
        self.field_60 = 1;
        self.field_64 = A::F(A::R(A::U(range->end) - math::IntegerFloatProduct<Real>(span, range->endShare)));
        self.field_68 = 1; self.field_6c = A::F(A::U(range->end)); self.field_70 = 0;
    });
}
void FeedHybridSoundSamples(HybridSoundRuntime& self) {
    math::WithPrecision([&]<class Real> {
        using A = Arithmetic<Real>; using Wide = math::Calculation;
        self.previousDeltaBits = self.counterDeltaBits;
        const float moved = A::F(A::R(Wide(self.vehicle->counter) - self.lastCounter));
        self.counterDeltaBits = std::bit_cast<unsigned>(moved);
        const float gap = A::F(A::R(Wide(self.engine->rpm) - std::bit_cast<float>(self.engine->previousRpm)));
        self.gapBits = std::bit_cast<unsigned>(gap);
        __builtin_memcpy(&self.lastCounter, &self.vehicle->counter, 4);
        const int mode = self.mode->kind, kind = self.shape->kind;
        float value;
        bool flush = false;
        if (self.vehicle->sourceFlag != 0) value = gap;
        else if (mode != 0) { value = mode == 1 ? moved : gap; flush = true; }
        else if (kind == 0) value = moved;
        else if (kind == 5) { value = gap; flush = true; }
        else if (self.shape->phase == 2) { value = std::fabs(moved); flush = true; }
        else value = kind == 2 || kind == 3 ? std::fabs(gap) : gap;
        if (flush) self.samples.Flush(std::bit_cast<unsigned>(value));
        else self.samples.Record(std::bit_cast<unsigned>(value));
        self.samples.Recalculate();
    });
}
void UpdateHybridSoundSingleMix(HybridSoundRuntime& self) { math::WithPrecision([&]<class Real> { Mix<Real>(self, false); }); }
void UpdateHybridSoundDualMix(HybridSoundRuntime& self) { math::WithPrecision([&]<class Real> { Mix<Real>(self, true); }); }
void UpdateHybridSoundRedlining(HybridSoundRuntime& self) {
    math::WithPrecision([&]<class Real> {
        self.field_74 = math::IntegerConversion::ToInt32(math::IntegerFloatProduct<Real>(self.field_74, self.engine->volumeScale));
        for (int* field : {&self.field_38, &self.field_3c, &self.field_40})
            *field = math::IntegerConversion::ToInt32(math::IntegerFloatProduct<Real>(*field, self.engine->redlineScale));
    });
}
void UpdateHybridSoundParameters(HybridSoundRuntime& self) {
    if (self.vehicle->enginePresent == 0) return;
    FeedHybridSoundSamples(self);
    math::WithPrecision([&]<class Real> {
        using A = Arithmetic<Real>; using Wide = math::Calculation;
        const Wide value = self.engine->rangeReading;
        const float rounded = A::F(value);
        const float clamped = value > 1000 ? std::min(rounded, 10000.0f) : 1000.0f;
        const Wide blend = A::R(A::R(Wide(clamped) - 1000.0f) * std::bit_cast<float>(0x38e90453));
        HybridSoundBounds* const range = self.vehicle->bounds;
        self.field_b8 = A::F(A::R(A::R(blend * A::R(Wide(range->levelTo) - range->levelFrom)) + range->levelFrom));
    });
    if (self.vehicle->mixMode == 1) UpdateHybridSoundSingleMix(self); else UpdateHybridSoundDualMix(self);
    UpdateHybridSoundRedlining(self);
}
void UpdateHybridSoundMixerOutputs(HybridSoundRuntime& self) {
    math::WithPrecision([&]<class Real> {
        using A = Arithmetic<Real>; using Wide = math::Calculation;
        bool leaning = false;
        PhysicsSoundTelemetry motion{};
        __builtin_memcpy(motion.velocity, self.vehicle->velocity, sizeof motion.velocity);
        const Wide speed = PhysicsSoundVelocityMph(motion);
        if (speed > 30 && std::fabs(Wide(self.samples.mean)) < 30 && A::R(Wide(self.lastRefusedTime) + 3.0f) < *self.soundClock) {
            leaning = true;
            if (self.leanCountdown == 0) {
                self.leanCountdown = static_cast<unsigned short>(math::RandomBelow_45d9a0(150, self.randomSeed) + 60u);
                self.engine->compressionPending = 1;
            }
            --self.leanCountdown;
        } else __builtin_memcpy(&self.lastRefusedTime, self.soundClock, 4);
        const int steered = self.output[0], wanted = leaning ? 32767 : 0;
        const int high = Add(steered, 983), low = Add(steered, 0u - 196);
        self.output[0] = wanted > high ? high : wanted < low ? low : wanted;
        const Wide reading = std::fabs(self.samples.LastRecordedValue());
        const float span = self.vehicle->bounds->firstSpan;
        const Wide ratio = A::R(1.0f - A::R(A::R(Wide(span) - reading) / span));
        const float narrow = A::F(ratio);
        const Wide factor = ratio > 0 ? narrow > 1 ? 1 : Wide(narrow) : 0;
        const int raw = math::IntegerConversion::ToInt32(A::R(factor * 32767.0f));
        const int throttle = Around(raw, self.output[1], 3000);
        if (self.engine->risingRpm == 0 && self.engine->redlining != 0) self.previousThrottle = throttle / 2;
        if (self.shape->kind == 0) {
            int occupied = 0; for (bool value : self.vehicle->grounded) occupied += value;
            if (occupied > 0) self.output[1] = throttle;
        }
        if (self.engine->redlining != 0) self.output[1] = self.previousThrottle;
    });
}
}
