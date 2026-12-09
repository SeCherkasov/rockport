#if defined(__x86_64__)
#include "game/audio/legacy/cpathline.h"
#include "game/audio/curves/gain_curve.h"
#include "game/math/calculation.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
namespace nfs::audio {
namespace {
constexpr float kMilliseconds = __builtin_bit_cast(float, 0x3a83126fu);
constexpr float kMinimum = __builtin_bit_cast(float, 0x3c23d70au);
constexpr float kSigned16Scale = __builtin_bit_cast(float, 0x38000100u);
float StoreInput(float value) {
    volatile double loaded = static_cast<double>(value);
    return static_cast<float>(loaded);
}
void Clear(cPathLine* s) {
    s->field_74 = 0;
    s->field_0 = 0;
    s->field_70 = 0;
    s->field_6c = 0;
    for (unsigned i = 0; i < 6; ++i) {
        s->starts[i] = s->finishes[i] = s->durations[i] = 0;
        s->continuous[i] = 0;
        s->shapes[i] = 0;
    }
}
}
void cPathLine::Destroy(cPathLine*) {}
void cPathLine::ClearStages(void* object) {
    auto* s = static_cast<cPathLine*>(object);
    Clear(s);
    s->field_78 = 0;
}
void* cPathLine::Construct(void* object) {
    auto* s = static_cast<cPathLine*>(object);
    Clear(s);
    s->field_78 = 1;
    return object;
}
void cPathLine::Rewind(void* object) {
    auto* s = static_cast<cPathLine*>(object);
    s->field_70 = 0;
    s->field_0 = 0;
    s->field_78 = 0;
    s->field_74 = __builtin_bit_cast(unsigned, s->starts[0]);
}
int cPathLine::AddStage(void* object, float first, float second, int millis, int tag) {
    auto* s = static_cast<cPathLine*>(object);
    if (s->field_6c == 5) return -1;
    nfs::math::WithPrecision([&]<class Real>() {
        s->durations[s->field_6c] = static_cast<float>(nfs::math::IntegerFloatProduct<Real>(millis, kMilliseconds));
    });
    if (s->durations[s->field_6c] <= 0) s->durations[s->field_6c] = kMinimum;
    s->finishes[s->field_6c] = StoreInput(second);
    s->starts[s->field_6c] = StoreInput(first);
    s->shapes[s->field_6c] = tag;
    s->continuous[s->field_6c] = 0;
    const unsigned count = static_cast<unsigned>(s->field_6c);
    s->field_78 = 0;
    if (!count) s->field_74 = __builtin_bit_cast(unsigned, s->starts[0]);
    s->field_6c = __builtin_bit_cast(int, count + 1);
    return s->field_6c;
}
int cPathLine::AppendContinuous(void* object, unsigned endBits, unsigned millis, unsigned shape) {
    auto* s = static_cast<cPathLine*>(object);
    if (!s->field_6c) return -1;
    AddStage(s, 0, __builtin_bit_cast(float, endBits),
             __builtin_bit_cast(int, millis), __builtin_bit_cast(int, shape));
    s->continuous[s->field_6c - 1] = 1;
    return s->field_6c;
}
void cPathLine::Update(void* object, float step) {
    auto* s = static_cast<cPathLine*>(object);
    if (s->field_78 || !s->field_6c) return;
    nfs::math::WithPrecision([&]<class Real>() {
        const unsigned index = s->field_70;
        const Real moved = Real(step) + Real(s->field_0);
        s->field_0 = static_cast<float>(moved);
        if (moved > Real(s->durations[index])) {
            s->field_74 = __builtin_bit_cast(unsigned, s->finishes[index]);
            if (__builtin_bit_cast(int, index) >= s->field_6c - 1) {
                s->field_78 = 1;
                return;
            }
            const Real remaining = moved - Real(s->durations[index]);
            const unsigned next = index + 1;
            s->field_70 = next;
            s->field_0 = static_cast<float>(remaining);
            if (s->continuous[next]) s->starts[next] = s->finishes[next - 1];
            return;
        }
        const int shape = s->shapes[index];
        const float start = s->starts[index], finish = s->finishes[index];
        const Real delta = Real(finish) - Real(start);
        Real value;
        if (shape == 1) {
            const Real part = moved / Real(s->durations[index]);
            value = delta * part * part + Real(s->starts[index]);
        } else if (shape == 2) {
            const Real part = moved * (Real(1) / Real(s->durations[index])) - Real(1);
            const Real weight = Real(1) - part * part;
            value = weight * delta + Real(s->starts[index]);
        } else if (shape == 5) {
            volatile float span = static_cast<float>(delta);
            int asked = nfs::math::IntegerConversion::ToInt32(
                moved / Real(s->durations[index]) * Real(32767));
            if (asked <= 0) asked = 0;
            else if (asked > 32767) asked = 32767;
            const int sample = SampleGainCurve(3, asked, 0);
            value = (Real(sample) * Real(kSigned16Scale)) * Real(span) + Real(s->starts[s->field_70]);
        } else {
            const Real part = moved / Real(s->durations[index]);
            value = delta * part + Real(s->starts[index]);
        }
        s->field_74 = __builtin_bit_cast(unsigned, static_cast<float>(value));
    });
}
}
#endif
