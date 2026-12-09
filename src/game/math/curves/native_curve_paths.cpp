#include "game/math/sampling/sample_bits.h"
#if defined(__x86_64__)
#define NFS_CURVE_REAL Real
#else
#define NFS_CURVE_REAL ::nfs::math::Calculation
#endif
#include "game/math/calculation.h"
#include "game/math/curves/native_curve_paths.h"
#if defined(__x86_64__)
#include "game/math/curves/quickspline.h"
#include "game/math/curves/spline_runtime_layout.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/math/vectors/vector_transform.h"
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include "game/math/curves/spline_arc_length_resolutions.h"

namespace nfs::math {
void QuickSpline_FixupEndpoints(void*);
namespace {
template<class T> T& QuickField(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + QuickSplineField(offset));
}
}
Calculation FMod_45dac0(float value, float span);
float CurveWrap(float value, float period) {
    return static_cast<float>(FMod_45dac0(value, period));
}

void TakeNativeSplinePoints(void* self, void* result, int first) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#endif

    auto& spline = *static_cast<QuickSpline*>(self);
    const int count = spline.field_1e;
    const float* const table = spline.field_24;
    float* out = static_cast<float*>(result);
    for (int i = 0; i < 4; ++i, ++first, out += 4) {
        if (first < -1 || first > count) {
            const float* const base = first < -1 ? table : table + (count - 1) * 4;
            const float* const other = first < -1 ? table + 4 : table + (count - 2) * 4;
            float delta[4];
            for (int c = 0; c < 4; ++c) delta[c] = static_cast<float>(static_cast<NFS_CURVE_REAL>(base[c]) - other[c]);
            const float scale = static_cast<float>(first < -1 ? -first : first - count + 1);
            MultiplyAdd4Through(out, base, delta, scale);
        } else {
            unsigned words[4];
            __builtin_memcpy(words, table + first * 4, sizeof words);
            out[0] = __builtin_bit_cast(float, words[0]);
            out[1] = QuietSample(words[1]);
            out[2] = QuietSample(words[2]);
            __builtin_memcpy(out + 3, words + 3, sizeof(unsigned));
        }
    }

#if defined(__x86_64__)
    });
#endif
}
void EvaluateNativeCubic(void* self, void* result, unsigned bits,
                         unsigned selector, const void* matrix) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#endif

    const float t = __builtin_bit_cast(float, bits);
    const NFS_CURVE_REAL square = static_cast<NFS_CURVE_REAL>(t) * t;
    const float powers[4]{1.0f, t, static_cast<float>(square), static_cast<float>(square * t)};
    const auto* basis = QuickField<const unsigned char*>(self, 0x28) + (selector << 6);
    float temporary[4];
    eMulVector(temporary, basis, powers);
    eMulVector(result, matrix, temporary);

#if defined(__x86_64__)
    });
#endif
}
void* SampleNativeSpline(void* self, void* result, unsigned bits, unsigned selector) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void* {
#endif

    auto& spline = *static_cast<QuickSpline*>(self);
    if (spline.field_18 != 0) {
        QuickSpline_FixupEndpoints(self);
        spline.field_18 = 0;
    }
    if (spline.field_1e == 0) { __builtin_memset(result, 0, 16); return result; }
    const NFS_CURVE_REAL parameter = ClampNativeSplineParameter(self, __builtin_bit_cast(float, bits));
    Calculation whole = IntegerConversion::ToInt32(parameter);
    if (whole > parameter) whole = static_cast<NFS_CURVE_REAL>(whole - 1.0f);
    const int key = IntegerConversion::ToInt32(whole);
    const unsigned fraction = __builtin_bit_cast(unsigned, static_cast<float>(parameter - whole));
    if (spline.field_4 == 2 && (key < 0 || key >= static_cast<int>(spline.field_1e) - 1)) {
        alignas(16) float points[16];
        TakeNativeSplinePoints(self, points, key - 1);
        EvaluateNativeCubic(self, result, fraction, selector, points);
    } else {
        EvaluateNativeCubic(self, result, fraction, selector, spline.field_24 + static_cast<std::ptrdiff_t>(key) * 4 - 4);
    }
    return result;

#if defined(__x86_64__)
    });
#endif
}
void EvaluateNativeSpline(void* self, void* result, float parameter, int selector) {
    SampleNativeSpline(self, result, __builtin_bit_cast(unsigned, parameter), static_cast<unsigned>(selector));
}
float* SampleNativePath(void* self, float parameter) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#endif

    auto& path = *static_cast<CubicPath*>(self);
    const int kind = path.kind;
    const float limit = kind == 0 || kind == 2 ? static_cast<float>(path.count - 1) : kind == 1 ? static_cast<float>(path.count) : 0.0f;
    // This borrowed reply is overwritten by the next extended-point sample.
    static float extended[3];
    if (kind == 2 && (parameter < 0.0f || parameter > limit)) {
        const bool before = parameter < 0.0f;
        const float* const base = before ? path.points : path.points + (path.count - 1) * 4;
        const float* const other = before ? path.points + 4 : path.points + (path.count - 2) * 4;
        NFS_CURVE_REAL delta[3];
        for (int c = 0; c < 3; ++c) delta[c] = before ? static_cast<NFS_CURVE_REAL>(other[c]) - base[c] : static_cast<NFS_CURVE_REAL>(base[c]) - other[c];
        const float beyond = before ? parameter : static_cast<float>(static_cast<NFS_CURVE_REAL>(parameter) - limit);
        if (before) delta[2] = static_cast<float>(delta[2]);
        else for (auto& component : delta) component = static_cast<float>(component);
        for (int c = 0; c < 3; ++c) extended[c] = static_cast<float>(delta[c] * beyond);
        // The base reload follows all three scratch publications in the original.
        const float* const endpoint = before ? path.points : path.points + (path.count - 1) * 4;
        for (int c = 0; c < 3; ++c) extended[c] = static_cast<float>(static_cast<NFS_CURVE_REAL>(extended[c]) + endpoint[c]);
        return extended;
    }
    if (kind == 1) parameter = CurveWrap(parameter, limit);
    else if (kind == 0) {
        if (parameter < 0.0f) parameter = 0.0f;
        else if (parameter > limit) parameter = limit;
    }
    return path.points + static_cast<std::ptrdiff_t>(IntegerConversion::ToInt32(parameter)) * 4;

#if defined(__x86_64__)
    });
#endif
}
void AccumulateNativePath(void* self, float* result, float whole, float a,
                           float b, float c, float d) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#endif

    const float* const first = SampleNativePath(self, whole - 1.0f);
    alignas(16) float total[4]{first[0] * a, first[1] * a, first[2] * a};
    MultiplyAdd3IntoFirst(total, total, SampleNativePath(self, whole), b);
    MultiplyAdd3IntoFirst(total, total, SampleNativePath(self, whole + 1.0f), c);
    MultiplyAdd3IntoFirst(total, total, SampleNativePath(self, whole + 2.0f), d);
    result[0] = total[0]; result[1] = total[1]; result[2] = total[2];

#if defined(__x86_64__)
    });
#endif
}
void BendNativePath(void* self, float* result, float value) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#endif

    const int truncated = IntegerConversion::ToInt32(value);
    float whole = static_cast<float>(truncated);
    if (static_cast<NFS_CURVE_REAL>(truncated) > value) whole = static_cast<float>(static_cast<NFS_CURVE_REAL>(whole) - 1.0f);
    const NFS_CURVE_REAL part = static_cast<NFS_CURVE_REAL>(value) - whole;
    const NFS_CURVE_REAL squared = part * part;
    const float thrice = static_cast<float>(3.0f * squared);
    const NFS_CURVE_REAL ninefold = squared * 9.0f;
    AccumulateNativePath(self, result, whole,
        static_cast<float>(((part * 4.0f - thrice) - 1.0f) * 0.5f),
        static_cast<float>((ninefold - part * 10.0f) * 0.5f),
        static_cast<float>(((part * 8.0f - ninefold) + 1.0f) * 0.5f),
        static_cast<float>((static_cast<NFS_CURVE_REAL>(thrice) - (part + part)) * 0.5f));

#if defined(__x86_64__)
    });
#endif
}
} // namespace nfs::math
namespace nfs::math {
namespace {

constexpr std::size_t NativePathField(unsigned offset) {
    switch (offset) {
    case 0x04: return offsetof(CubicPath, count);
    case 0x08: return offsetof(CubicPath, kind);
    case 0x14: return offsetof(CubicPath, dirty);
    case 0x18: return offsetof(CubicPath, room);
    case 0x1c: return offsetof(CubicPath, resolution);
    case 0x20: return offsetof(CubicPath, length);
    case 0x28: return offsetof(CubicPath, written);
    case 0x2c: return offsetof(CubicPath, arcTable);
    default: return offset;
    }
}
template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + NativePathField(offset));
}


// 0x00659DB0 -- the point on the curve at one parameter. This in ecx, the
// answer's address and the parameter on the stack, `ret 0x8`.
using EvalFn = void (void* self, float* answer, float at);

// 0x0045F340 -- the distance between two points of three floats. Cdecl, bare
// `ret`, answers in st0.
using DistanceFn = float(const float* from, const float* to);

// 0x007C66D0 takes a block, 0x007C7250 gives one back. Both cdecl.
using AllocFn = void*(unsigned size);
using FreeFn = int (void* block);

constexpr unsigned kPointCountAt = 0x4u;
constexpr unsigned kKindAt = 0x8u;
constexpr unsigned kDirtyAt = 0x14u;
constexpr unsigned kRoomAt = 0x18u;
constexpr unsigned kClassAt = 0x1cu;
constexpr unsigned kLengthAt = 0x20u;
constexpr unsigned kWrittenAt = 0x28u;
constexpr unsigned kTableAt = 0x2cu;

// The step the first walk takes, and the step the second one takes.
constexpr float kCoarseStep = 0.1f;
constexpr float kFineStep = 0.0009765625f;  // 1/1024

// The length is scaled by these before it is compared against the resolution
// table, and each entry of that table is divided by 65536 to become a unit.
constexpr float kLengthMargin = 1.4f;
constexpr float kScale = 65536.0f;
constexpr float kInvScale = 0.0000152587890625f;  // 1/65536

constexpr int kClassCount = static_cast<int>(kSplineArcLengthResolutions.size());

float ScaledUnitLength(int resolutionClass) {
    return kSplineArcLengthResolutions[resolutionClass].scaledUnitLength;
}

// How far the parameter runs, which the kind at +0x08 decides. Anything but
// the three known kinds spans nothing.
float SpanOf(void* self) {
    switch (At<int>(self, kKindAt)) {
        case 0:
        case 2:
            return static_cast<float>(At<int>(self, kPointCountAt) - 1);
        case 1:
            return static_cast<float>(At<int>(self, kPointCountAt));
        default:
            return 0.0f;
    }
}

// The evaluator's answer is three floats, but the original keeps sixteen bytes
// for each of the two it holds -- the frame slots are 0x10 apart -- and copies
// twelve. Sixteen here for the same reason: what 0x00659DB0 hands on to
// 0x00659CE0 and from there to 0x0045F640 is not read in this body, and a
// buffer that is too small is the one mistake nothing downstream would catch.
constexpr unsigned kPointRoom = 4u;

void CopyPoint(float* to, const float* from) {
    to[0] = from[0];
    to[1] = from[1];
    to[2] = from[2];
}

}  // namespace

void BuildArcLengthTable_659ff0(void* self) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#endif

    const auto evaluate = &SplitAndCurve_659db0;
    const auto distance = &Distance3;

    const float span = SpanOf(self);

    // ---- how long the curve is, walked in steps of a tenth ----------------
    float previous[kPointRoom];
    float current[kPointRoom];
    float total = 0.0f;

    evaluate(self, previous, 0.0f);
    if (kCoarseStep <= span) {
        float at = kCoarseStep;
        for (;;) {
            evaluate(self, current, at);
            total = total + distance(previous, current);
            CopyPoint(previous, current);
            // The sum stays on the register stack for the test and is only
            // rounded on its way into the slot.
            const NFS_CURVE_REAL advanced =
                static_cast<NFS_CURVE_REAL>(at) + kCoarseStep;
            at = static_cast<float>(advanced);
            if (!(advanced <= span)) {
                break;
            }
        }
    }

    // ---- which resolution the table can hold ------------------------------
    const NFS_CURVE_REAL wanted =
        static_cast<NFS_CURVE_REAL>(total) * kLengthMargin * kScale;
    for (;;) {
        const int room = At<int>(self, kRoomAt);
        const float roomAsFloat = static_cast<float>(room);
        int found = 0;
        while (found < kClassCount) {
            if (static_cast<NFS_CURVE_REAL>(roomAsFloat) * ScaledUnitLength(found) >=
                wanted) {
                At<int>(self, kClassAt) = found;
                break;
            }
            ++found;
        }
        if (found == kClassCount) {
            At<int>(self, kRoomAt) = room + room;
            continue;
        }
        break;
    }

    // ---- room for the table ----------------------------------------------
    void* const stale = At<void*>(self, kTableAt);
    if (stale != nullptr) {
        std::free(stale);
    }
    float* const table = static_cast<float*>(
        std::malloc(At<unsigned>(self, kRoomAt) * 4u));
    At<float*>(self, kTableAt) = table;

    // One entry of the table stands for this much arc length.
    float thresholdSlot = static_cast<float>(
        static_cast<NFS_CURVE_REAL>(ScaledUnitLength(At<int>(self, kClassAt))) * kInvScale);

    table[0] = 0.0f;
    evaluate(self, previous, 0.0f);

    float accumulated = 0.0f;
    float atLastStep = 0.0f;
    int written = 1;
    NFS_CURVE_REAL threshold = thresholdSlot;

    // The parameter of the far end, brought down to a whole number the way the
    // original does it: truncate through the CRT, then take one off if the
    // truncation went the wrong way, which for a negative span it does.
    const float truncated =
        static_cast<float>(::nfs::math::IntegerConversion::ToInt32(static_cast<NFS_CURVE_REAL>(span)));

    int whole = 0;
    for (;;) {
        NFS_CURVE_REAL bound = truncated;
        if (bound > span) {
            bound = bound - 1.0f;
        }

        const float wholeAsFloat = static_cast<float>(whole);
        if (!(wholeAsFloat <= bound)) {
            break;
        }

        const int nextWhole = whole + 1;
        const float limit = static_cast<float>(nextWhole);
        float at = wholeAsFloat;
        // The hoisted first test of the walk below. No two consecutive
        // integers satisfy it while they are still distinct as floats.
        if (limit < at) {
            whole = nextWhole;
            continue;
        }

        for (;;) {
            evaluate(self, current, at);
            accumulated = accumulated + distance(previous, current);

            threshold = thresholdSlot;
            if (threshold <= accumulated) {
                // The parameter this step started from, which is what the
                // entries written here are measured out of.
                const float base =
                    static_cast<float>(static_cast<NFS_CURVE_REAL>(at) - kFineStep);
                for (;;) {
                    float* const into = At<float*>(self, kTableAt);
                    NFS_CURVE_REAL unit =
                        static_cast<NFS_CURVE_REAL>(
                            ScaledUnitLength(At<int>(self, kClassAt))) *
                        kInvScale;
                    ++written;
                    into[written - 1] = static_cast<float>(
                        ((threshold - atLastStep) / unit) * kFineStep + base);
                    unit = static_cast<NFS_CURVE_REAL>(
                               ScaledUnitLength(At<int>(self, kClassAt))) *
                           kInvScale;
                    threshold = threshold + unit;
                    if (!(threshold < accumulated)) {
                        break;
                    }
                }
                thresholdSlot = static_cast<float>(threshold);
            }

            const NFS_CURVE_REAL advanced =
                static_cast<NFS_CURVE_REAL>(at) + kFineStep;
            at = static_cast<float>(advanced);
            CopyPoint(previous, current);
            atLastStep = accumulated;
            if (!(advanced <= limit)) {
                break;
            }
        }

        whole = nextWhole;
    }

    // ---- the last entry, fitted to the far end ----------------------------
    const float end = SpanOf(self);
    float* const into = At<float*>(self, kTableAt);
    const int chosen = At<int>(self, kClassAt);
    const NFS_CURVE_REAL unit =
        static_cast<NFS_CURVE_REAL>(ScaledUnitLength(chosen)) * kInvScale;
    const NFS_CURVE_REAL reach =
        (static_cast<NFS_CURVE_REAL>(end) - into[written - 1]) * ScaledUnitLength(chosen) *
        kInvScale;
    const NFS_CURVE_REAL left =
        static_cast<NFS_CURVE_REAL>(accumulated) - (threshold - unit);
    const int slot = written;
    ++written;
    into[slot] = static_cast<float>(reach / left + into[slot - 1]);

    At<int>(self, kWrittenAt) = written;
    At<float>(self, kLengthAt) = accumulated;
    At<int>(self, kDirtyAt) = 0;

#if defined(__x86_64__)
    });
#endif
}

}  // namespace nfs::math
#endif
