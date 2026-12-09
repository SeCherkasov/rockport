#include "game/math/vectors/vector_middle.h"
#include "game/math/native_transcendentals.h"
#if defined(__i386__)
#include "game/math/vectors/yiq_rgb_coefficients.h"
#include "core/original_data/shared/objects.h"
#include "game/math/original_data/objects.h"
#else
#include "game/math/transforms/packed_rotation.h"
#endif
#include <cmath>
// AMD64 selects binary32 for device PC24 and binary64 for startup PC53.
// The i686 reference keeps its x87 precision-control setting.
namespace nfs::math {
namespace {
// Force the six FP loads of the original transpose to quiet signaling NaNs.
inline float LoadedFloat(float value) {
    volatile Calculation loaded = static_cast<Calculation>(value);
    return static_cast<float>(loaded);
}
template<class Scalar, class T> inline Scalar Wide(T value) { return static_cast<Scalar>(value); }
template<class Scalar> inline Scalar Sqrt(Scalar value) { return static_cast<Scalar>(::nfs::SquareRoot(value)); }
template<class Scalar> inline Calculation Sin(Scalar value) { return ::nfs::Sine(value); }
template<class Scalar> inline Calculation Cos(Scalar value) { return ::nfs::Cosine(value); }
template<class Scalar> inline Scalar Absolute(Scalar value) { return std::fabs(value); }
// Avoid a second rounding when a binary64 coefficient times a float lands
// exactly on a binary32 boundary in double. The x87 PC24 FMUL rounds once.
template<class Scalar>
Scalar CoefficientProduct(double coefficient, Scalar value) {
#if defined(__x86_64__)
    if constexpr (sizeof(Scalar)==sizeof(float)) {
        double product=coefficient*static_cast<double>(value);
        const float rounded=static_cast<float>(product);
        if (std::isfinite(product) && std::isfinite(rounded)) {
            const double roundedWide=rounded;
            const float neighbor=std::nextafter(rounded, product>roundedWide ?
                __builtin_inff() : -__builtin_inff());
            const double midpoint=(roundedWide+static_cast<double>(neighbor))*0.5;
            if (product==roundedWide || product==midpoint) {
                const double residue=std::fma(coefficient,static_cast<double>(value),-product);
                if (residue!=0.0)
                    product=std::nextafter(product,residue>0.0 ? __builtin_inf() : -__builtin_inf());
            }
        }
        return static_cast<float>(product);
    }
#endif
    return static_cast<Scalar>(coefficient*value);
}
template<class T> T& At(void* self, unsigned offset) { return *reinterpret_cast<T*>(static_cast<char*>(self)+offset); }
template<class T> const T& At(const void* self, unsigned offset) { return *reinterpret_cast<const T*>(static_cast<const char*>(self)+offset); }
} // namespace
void Add4IntoFirstArgument(float* result, const float* left,
                           const float* right) {
    return WithPrecision([&]<class Scalar>() -> void {
        const Scalar x = Wide<Scalar>(left[0]) + Wide<Scalar>(right[0]);
        const Scalar y = Wide<Scalar>(right[1]) + Wide<Scalar>(left[1]);
        const Scalar z = Wide<Scalar>(right[2]) + Wide<Scalar>(left[2]);
        const Scalar w = Wide<Scalar>(right[3]) + Wide<Scalar>(left[3]);
        result[0] = x;
        result[1] = y;
        result[2] = z;
        result[3] = w;
    });
}

void Subtract4IntoFirstArgument(float* result, const float* left,
                                const float* right) {
    return WithPrecision([&]<class Scalar>() -> void {
        const Scalar x = Wide<Scalar>(left[0]) - Wide<Scalar>(right[0]);
        const Scalar y = Wide<Scalar>(left[1]) - Wide<Scalar>(right[1]);
        const Scalar z = Wide<Scalar>(left[2]) - Wide<Scalar>(right[2]);
        const Scalar w = Wide<Scalar>(left[3]) - Wide<Scalar>(right[3]);
        result[0] = x;
        result[1] = y;
        result[2] = z;
        result[3] = w;
    });
}

void Add4Loose(float* result, const float* left, const float* right) {
    return WithPrecision([&]<class Scalar>() -> void {
        const Scalar x = Wide<Scalar>(left[0]) + Wide<Scalar>(right[0]);
        const Scalar y = Wide<Scalar>(left[1]) + Wide<Scalar>(right[1]);
        const Scalar z = Wide<Scalar>(left[2]) + Wide<Scalar>(right[2]);
        const Scalar w = Wide<Scalar>(left[3]) + Wide<Scalar>(right[3]);
        result[0] = x;
        result[1] = y;
        result[2] = z;
        result[3] = w;
    });
}

void Subtract4Loose(float* result, const float* left, const float* right) {
    return WithPrecision([&]<class Scalar>() -> void {
        const Scalar x = Wide<Scalar>(left[0]) - Wide<Scalar>(right[0]);
        const Scalar y = Wide<Scalar>(left[1]) - Wide<Scalar>(right[1]);
        const Scalar z = Wide<Scalar>(left[2]) - Wide<Scalar>(right[2]);
        const Scalar w = Wide<Scalar>(left[3]) - Wide<Scalar>(right[3]);
        result[0] = x;
        result[1] = y;
        result[2] = z;
        result[3] = w;
    });
}

void Multiply4Loose(float* result, const float* left, const float* right) {
    return WithPrecision([&]<class Scalar>() -> void {
        const Scalar y = Wide<Scalar>(left[1]) * Wide<Scalar>(right[1]);
        const Scalar z = Wide<Scalar>(left[2]) * Wide<Scalar>(right[2]);
        const Scalar w = Wide<Scalar>(left[3]) * Wide<Scalar>(right[3]);
        const Scalar x = Wide<Scalar>(left[0]) * Wide<Scalar>(right[0]);
        result[3] = w;
        result[0] = x;
        result[1] = y;
        result[2] = z;
    });
}

float* Scale4LooseTail(float* result, const float* source, float scale) {
    return WithPrecision([&]<class Scalar>() -> float* {
        const Scalar y = Wide<Scalar>(source[1]);
        const Scalar z = Wide<Scalar>(source[2]);
        const Scalar w = Wide<Scalar>(source[3]);
        result[0] = scale * Wide<Scalar>(source[0]);
        result[1] = y * scale;
        result[2] = z * scale;
        result[3] = w * scale;
        return result;
    });
}

float* NFS_THISCALL Add4OfSelf(const float* self, float* result,
                               const float* other) {
    return WithPrecision([&]<class Scalar>() -> float* {
        const Scalar y = Wide<Scalar>(other[1]) + Wide<Scalar>(self[1]);
        const Scalar z = Wide<Scalar>(other[2]) + Wide<Scalar>(self[2]);
        const Scalar w = Wide<Scalar>(other[3]) + Wide<Scalar>(self[3]);
        const Scalar x = Wide<Scalar>(other[0]) + Wide<Scalar>(self[0]);
        result[3] = w;
        result[0] = x;
        result[1] = y;
        result[2] = z;
        return result;
    });
}

float* NFS_THISCALL Subtract4OfSelf(const float* self, float* result,
                                    const float* other) {
    return WithPrecision([&]<class Scalar>() -> float* {
        const Scalar y = Wide<Scalar>(self[1]) - Wide<Scalar>(other[1]);
        const Scalar z = Wide<Scalar>(self[2]) - Wide<Scalar>(other[2]);
        const Scalar w = Wide<Scalar>(self[3]) - Wide<Scalar>(other[3]);
        const Scalar x = Wide<Scalar>(self[0]) - Wide<Scalar>(other[0]);
        result[3] = w;
        result[0] = x;
        result[1] = y;
        result[2] = z;
        return result;
    });
}

void ScaleAddInto4(float* accumulator, const float* source, float scale) {
    return WithPrecision([&]<class Scalar>() -> void {
        accumulator[0] = scale * Wide<Scalar>(source[0]) + Wide<Scalar>(accumulator[0]);
        accumulator[1] = scale * Wide<Scalar>(source[1]) + Wide<Scalar>(accumulator[1]);
        accumulator[2] = scale * Wide<Scalar>(source[2]) + Wide<Scalar>(accumulator[2]);
        accumulator[3] = scale * Wide<Scalar>(source[3]) + Wide<Scalar>(accumulator[3]);
    });
}

void MultiplyAddThrough(const float* base, const float* direction, float scale,
                        const float* bias, float* result) {
    return WithPrecision([&]<class Scalar>() -> void {
        const Scalar x = (Wide<Scalar>(direction[0]) - Wide<Scalar>(base[0])) * scale + Wide<Scalar>(base[0]) + Wide<Scalar>(bias[0]);
        const Scalar y = (Wide<Scalar>(direction[1]) - Wide<Scalar>(base[1])) * scale + Wide<Scalar>(bias[1]) + Wide<Scalar>(base[1]);
        const Scalar z = (Wide<Scalar>(direction[2]) - Wide<Scalar>(base[2])) * scale + Wide<Scalar>(bias[2]) + Wide<Scalar>(base[2]);
        result[0] = x;
        result[1] = y;
        result[2] = z;
    });
}

void NFS_THISCALL AddIntoPositionAndTotal(void* self, const float* source) {
    return WithPrecision([&]<class Scalar>() -> void {
        At<float>(self, 0x00) = Wide<Scalar>(source[0]) + Wide<Scalar>(At<float>(self, 0x00));
        At<float>(self, 0x04) = Wide<Scalar>(At<float>(self, 0x04)) + Wide<Scalar>(source[1]);
        At<float>(self, 0x08) = Wide<Scalar>(At<float>(self, 0x08)) + Wide<Scalar>(source[2]);
        At<float>(self, 0xa0) = Wide<Scalar>(At<float>(self, 0xa0)) + Wide<Scalar>(source[0]);
        At<float>(self, 0xa4) = Wide<Scalar>(At<float>(self, 0xa4)) + Wide<Scalar>(source[1]);
        At<float>(self, 0xa8) = Wide<Scalar>(At<float>(self, 0xa8)) + Wide<Scalar>(source[2]);
    });
}

void TransformXZLessTranslation(const float* point, const float* matrix,
                                float* result) {
    return WithPrecision([&]<class Scalar>() -> void {
        result[0] = (Wide<Scalar>(matrix[8]) * Wide<Scalar>(point[2]) + Wide<Scalar>(point[0]) * Wide<Scalar>(matrix[0])) - Wide<Scalar>(matrix[12]);
        result[1] = (Wide<Scalar>(matrix[1]) * Wide<Scalar>(point[0]) + Wide<Scalar>(matrix[9]) * Wide<Scalar>(point[2])) - Wide<Scalar>(matrix[13]);
        result[2] = (Wide<Scalar>(matrix[2]) * Wide<Scalar>(point[0]) + Wide<Scalar>(matrix[10]) * Wide<Scalar>(point[2])) - Wide<Scalar>(matrix[14]);
        result[3] = (Wide<Scalar>(matrix[3]) * Wide<Scalar>(point[0]) + Wide<Scalar>(matrix[11]) * Wide<Scalar>(point[2])) - Wide<Scalar>(matrix[15]);
    });
}

void TransformByRows(const float* vector, const float* matrix, float* result) {
    return WithPrecision([&]<class Scalar>() -> void {
        result[0] = (Wide<Scalar>(matrix[2]) * Wide<Scalar>(vector[2]) + Wide<Scalar>(matrix[1]) * Wide<Scalar>(vector[1])) +
                    Wide<Scalar>(vector[0]) * Wide<Scalar>(matrix[0]);
        result[1] = (Wide<Scalar>(matrix[6]) * Wide<Scalar>(vector[2]) + Wide<Scalar>(matrix[5]) * Wide<Scalar>(vector[1])) +
                    Wide<Scalar>(matrix[4]) * Wide<Scalar>(vector[0]);
        result[2] = (Wide<Scalar>(matrix[10]) * Wide<Scalar>(vector[2]) + Wide<Scalar>(matrix[9]) * Wide<Scalar>(vector[1])) +
                    Wide<Scalar>(matrix[8]) * Wide<Scalar>(vector[0]);
    });
}

void bRotateVector(float* result, const float* matrix,
                        const float* vector) {
    return WithPrecision([&]<class Scalar>() -> void {
        result[0] = (Wide<Scalar>(matrix[8]) * Wide<Scalar>(vector[2]) + Wide<Scalar>(matrix[4]) * Wide<Scalar>(vector[1])) +
                    Wide<Scalar>(matrix[0]) * Wide<Scalar>(vector[0]);
        result[1] = (Wide<Scalar>(matrix[9]) * Wide<Scalar>(vector[2]) + Wide<Scalar>(matrix[1]) * Wide<Scalar>(vector[0])) +
                    Wide<Scalar>(matrix[5]) * Wide<Scalar>(vector[1]);
        result[2] = (Wide<Scalar>(matrix[10]) * Wide<Scalar>(vector[2]) + Wide<Scalar>(matrix[2]) * Wide<Scalar>(vector[0])) +
                    Wide<Scalar>(matrix[6]) * Wide<Scalar>(vector[1]);
    });
}

void ScaleMatrixRows(float* matrix, const float* scale) {
    return WithPrecision([&]<class Scalar>() -> void {
        const Scalar first = Wide<Scalar>(scale[0]);
        matrix[0] *= first;
        matrix[1] *= first;
        matrix[2] *= first;
        const Scalar second = Wide<Scalar>(scale[1]);
        matrix[4] *= second;
        matrix[5] *= second;
        matrix[6] *= second;
        const Scalar third = Wide<Scalar>(scale[2]);
        matrix[8] *= third;
        matrix[9] *= third;
        matrix[10] *= third;
    });
}

void NFS_THISCALL TransposeInPlace(float* matrix) {
    return WithPrecision([&]<class Scalar>() -> void {
        unsigned* const words = reinterpret_cast<unsigned*>(matrix);
        const Scalar a = LoadedFloat(matrix[1]);
        const unsigned b = words[4];
        const unsigned c = words[8];
        matrix[4] = a;
        words[1] = b;
        const Scalar d = LoadedFloat(matrix[2]);
        const unsigned e = words[12];
        matrix[8] = d;
        words[2] = c;
        const Scalar f = LoadedFloat(matrix[3]);
        const unsigned g = words[9];
        matrix[12] = f;
        words[3] = e;
        const Scalar h = LoadedFloat(matrix[6]);
        const unsigned i = words[13];
        matrix[9] = h;
        words[6] = g;
        const Scalar j = LoadedFloat(matrix[7]);
        const unsigned k = words[14];
        matrix[13] = j;
        words[7] = i;
        const Scalar l = LoadedFloat(matrix[11]);
        matrix[14] = l;
        words[11] = k;
    });
}

// 0x005C64E9: only the sine is materialized before the matrix stores.
void MakeRotationAboutZ(float* matrix, float turns) {
    return WithPrecision([&]<class Scalar>() -> void {
        const Scalar angle = Wide<Scalar>(turns) * 0x1.921fb6p+2f;
        matrix[8] = 1.0f;
        const volatile float sine = static_cast<float>(Sin(angle));
        const Calculation cosine = Cos(angle);
        matrix[1] = sine;
        matrix[2] = 0.0f;
        matrix[5] = 0.0f;
        matrix[6] = 0.0f;
        matrix[7] = 0.0f;
        matrix[0] = cosine;
        matrix[3] = -sine;
        matrix[4] = cosine;
    });
}

void MakeRotationAboutY(float* matrix, float turns) {
    return WithPrecision([&]<class Scalar>() -> void {
        const Scalar angle = Wide<Scalar>(turns) * 0x1.921fb6p+2f;
        matrix[1] = 0.0f;
        matrix[3] = 0.0f;
        matrix[4] = 1.0f;
        const volatile float sine = static_cast<float>(Sin(angle));
        matrix[5] = 0.0f;
        matrix[7] = 0.0f;
        const Calculation cosine = Cos(angle);
        matrix[0] = cosine;
        matrix[2] = -sine;
        matrix[6] = sine;
        matrix[8] = cosine;
    });
}

void MakeRotationAboutX(float* matrix, float turns) {
    return WithPrecision([&]<class Scalar>() -> void {
        const Scalar angle = Wide<Scalar>(turns) * 0x1.921fb6p+2f;
        matrix[0] = 1.0f;
        matrix[1] = 0.0f;
        matrix[2] = 0.0f;
        matrix[3] = 0.0f;
        matrix[6] = 0.0f;
        const volatile float sine = static_cast<float>(Sin(angle));
        const Calculation cosine = Cos(angle);
        matrix[5] = sine;
        matrix[4] = cosine;
        matrix[7] = -sine;
        matrix[8] = cosine;
    });
}

// 0x0048DC3A: cosine reloads a binary32 half-angle; sine uses the wide half.
void AxisAngleToQuaternion(const float* axis, float angle, float* result) {
    return WithPrecision([&]<class Scalar>() -> void {
        const Scalar x = Wide<Scalar>(axis[0]);
        const Scalar y = Wide<Scalar>(axis[1]);
        const Scalar z = Wide<Scalar>(axis[2]);
        const Scalar half = angle * Wide<Scalar>(0.5f);
        const volatile float halfPutDown = static_cast<float>(half);
        const Scalar factor =
            Sin(half) / Sqrt((Wide<Scalar>(x) * x + Wide<Scalar>(y) * y) + Wide<Scalar>(z) * z);
        result[0] = factor * x;
        result[1] = factor * y;
        result[2] = factor * z;
        result[3] = Cos(halfPutDown);
    });
}

void NFS_THISCALL AxisAngleToUnitQuaternion(float* self, const float* axis,
                                            float turns) {
    return WithPrecision([&]<class Scalar>() -> void {
        const Scalar half = Wide<Scalar>(turns) * 0.5f * 0x1.921fb6p+2f;
        const Calculation sine = Sin(half);
        self[3] = Cos(half);
        self[0] = sine * Wide<Scalar>(axis[0]);
        self[1] = sine * Wide<Scalar>(axis[1]);
        self[2] = sine * Wide<Scalar>(axis[2]);
    });
}

void NFS_REGPARM3 SpinProductForward(const float* first, float* second,
                                     const float* third) {
    return WithPrecision([&]<class Scalar>() -> void {
        const float* const left = third;
        const Scalar sine = Wide<Scalar>(first[2]);
        const Scalar cosine = Wide<Scalar>(first[3]);
        const Scalar x = Wide<Scalar>(left[0]) * cosine - sine * Wide<Scalar>(left[1]);
        const Scalar y = Wide<Scalar>(left[1]) * cosine + sine * Wide<Scalar>(left[0]);
        const Scalar z = sine * Wide<Scalar>(left[3]) + Wide<Scalar>(left[2]) * cosine;
        const Scalar w = Wide<Scalar>(left[3]) * cosine - sine * Wide<Scalar>(left[2]);
        second[0] = x;
        second[1] = y;
        second[2] = z;
        second[3] = w;
    });
}

void NFS_REGPARM3 SpinProductReverse(const float* first, float* second,
                                     const float* third) {
    return WithPrecision([&]<class Scalar>() -> void {
        const float* const left = third;
        const Scalar x = Wide<Scalar>(left[0]) * Wide<Scalar>(first[3]) + Wide<Scalar>(left[3]) * Wide<Scalar>(first[0]);
        const Scalar y = Wide<Scalar>(left[3]) * Wide<Scalar>(first[1]) + Wide<Scalar>(first[2]) * Wide<Scalar>(left[0]);
        const Scalar z = Wide<Scalar>(left[3]) * Wide<Scalar>(first[2]) - Wide<Scalar>(first[1]) * Wide<Scalar>(left[0]);
        const Scalar w = Wide<Scalar>(left[3]) * Wide<Scalar>(first[3]) - Wide<Scalar>(left[0]) * Wide<Scalar>(first[0]);
        second[0] = x;
        second[1] = y;
        second[2] = z;
        second[3] = w;
    });
}

void NFS_REGPARM3 MixThreeInPlace(float* first, float* second, float* third) {
    return WithPrecision([&]<class Scalar>() -> void {
        const Scalar a = *first;
        const Scalar c = *second;
        const Scalar b = *third;
#if defined(__i386__)
        const auto& coefficients = ::nfs::math::yiqToRgbCoefficients;
#else
        // Algorithm coefficients from 0x008B0148..0x008B0170.
        struct Coefficients { double blueQ, blueI, greenQ, greenI, redQ, redI; };
        constexpr Coefficients coefficients{1.702, 1.105, 0.647, 0.272, 0.621, 0.956};
#endif
        *second = static_cast<float>(Scalar(c + Scalar(CoefficientProduct<Scalar>(coefficients.redI, b) + CoefficientProduct<Scalar>(coefficients.redQ, a))));
        *third = static_cast<float>(Scalar(Scalar(c - CoefficientProduct<Scalar>(coefficients.greenI, b)) - CoefficientProduct<Scalar>(coefficients.greenQ, a)));
        *first = static_cast<float>(Scalar(Scalar(c - CoefficientProduct<Scalar>(coefficients.blueI, b)) + CoefficientProduct<Scalar>(coefficients.blueQ, a)));
    });
}

Calculation Distance4(const float* left, const float* right) {
    return WithPrecision([&]<class Scalar>() -> Calculation {
        const Scalar x = Wide<Scalar>(left[0]) - Wide<Scalar>(right[0]);
        const Scalar y = Wide<Scalar>(left[1]) - Wide<Scalar>(right[1]);
        const Scalar z = Wide<Scalar>(left[2]) - Wide<Scalar>(right[2]);
        const Scalar w = Wide<Scalar>(left[3]) - Wide<Scalar>(right[3]);
        return Sqrt(((Wide<Scalar>(w) * w + Wide<Scalar>(z) * z) + Wide<Scalar>(y) * y) + Wide<Scalar>(x) * x);
    });
}

void ScaleToFourth(const float* source, float* result) {
    return WithPrecision([&]<class Scalar>() -> void {
        const Scalar x = Wide<Scalar>(source[0]);
        const Scalar y = Wide<Scalar>(source[1]);
        const Scalar z = Wide<Scalar>(source[2]);
        const Scalar factor = Wide<Scalar>(source[3]) / Sqrt((Wide<Scalar>(x) * x + Wide<Scalar>(y) * y) + Wide<Scalar>(z) * z);
        result[0] = factor * x;
        result[1] = factor * y;
        result[2] = factor * z;
        result[3] = Wide<Scalar>(source[3]);
    });
}

void NormaliseInto(const float* source, float* result) {
    return WithPrecision([&]<class Scalar>() -> void {
        const Scalar x = Wide<Scalar>(source[0]);
        const Scalar y = Wide<Scalar>(source[1]);
        const Scalar z = Wide<Scalar>(source[2]);
        const Scalar factor = 1.0f / Sqrt((Wide<Scalar>(x) * x + Wide<Scalar>(y) * y) + Wide<Scalar>(z) * z);
        result[0] = factor * x;
        result[1] = factor * y;
        result[2] = factor * z;
    });
}

void DifferenceAndInverseSquare(const float* base, const float* point,
                                float* inverse, float* difference) {
    return WithPrecision([&]<class Scalar>() -> void {
        difference[0] = Wide<Scalar>(point[0]) - Wide<Scalar>(base[0]);
        difference[1] = Wide<Scalar>(point[1]) - Wide<Scalar>(base[1]);
        const Scalar z = Wide<Scalar>(point[2]) - Wide<Scalar>(base[2]);
        difference[2] = z;
        const float y = Wide<Scalar>(difference[1]);
        const float x = Wide<Scalar>(difference[0]);
        *inverse = 1.0f / ((Wide<Scalar>(x) * x + Wide<Scalar>(y) * y) + Wide<Scalar>(z) * z);
    });
}

void NFS_THISCALL StoreInertiaDiagonal(float* self, float mass, float x,
                                       float y, float z) {
    return WithPrecision([&]<class Scalar>() -> void {
        const Scalar xx = Wide<Scalar>(x) * x;
        const Scalar yy = Wide<Scalar>(y) * y;
        const Scalar zz = Wide<Scalar>(z) * z;
        self[0] = (Wide<Scalar>(zz) + yy) * mass;
        self[1] = (Wide<Scalar>(zz) + xx) * mass;
        self[2] = (Wide<Scalar>(yy) + xx) * mass;
    });
}

void NFS_THISCALL StoreInertiaDiagonalTwelfth(float* self, float mass, float x,
                                              float y, float z) {
    return WithPrecision([&]<class Scalar>() -> void {
        const Scalar xx = Wide<Scalar>(x) * x;
        const Scalar yy = Wide<Scalar>(y) * y;
        const Scalar zz = Wide<Scalar>(z) * z;
        const Scalar twelfth = 0x1.555556p-4f;
        self[0] = (Wide<Scalar>(zz) + yy) * mass * twelfth;
        self[1] = (Wide<Scalar>(zz) + xx) * mass * twelfth;
        self[2] = (Wide<Scalar>(yy) + xx) * mass * twelfth;
    });
}

// 0x006C8528: Z is rounded to binary32 before the half-scale; X/Y are not.
void NFS_THISCALL MidpointOfStoredPair(const float* self, float* result) {
    return WithPrecision([&]<class Scalar>() -> void {
        const Scalar half = 0.5f;
        const Scalar x = Wide<Scalar>(self[3]) + Wide<Scalar>(self[0]);
        const Scalar y = Wide<Scalar>(self[4]) + Wide<Scalar>(self[1]);
        const volatile float z = Wide<Scalar>(self[5]) + Wide<Scalar>(self[2]);
        result[0] = x * half;
        result[1] = y * half;
        result[2] = z * half;
    });
}

void NFS_THISCALL SelectTripleByFlags(void* self, float* result,
                                      unsigned flags) {
    return WithPrecision([&]<class Scalar>() -> void {
        const Scalar z = (flags & 4u) != 0 ? Wide<Scalar>(At<float>(self, 0x08))
                                          : Wide<Scalar>(At<float>(self, 0x14));
        const Scalar y = (flags & 2u) != 0 ? Wide<Scalar>(At<float>(self, 0x04))
                                          : Wide<Scalar>(At<float>(self, 0x10));
        const Scalar x = (flags & 1u) != 0 ? Wide<Scalar>(At<float>(self, 0x00))
                                          : Wide<Scalar>(At<float>(self, 0x0c));
        result[0] = x;
        result[1] = y;
        result[2] = z;
    });
}

void NFS_THISCALL UnpackFourShorts(const short* self, float* result) {
    return WithPrecision([&]<class Scalar>() -> void {
        const Scalar scale = 0x1.0002p-15f;
        result[0] = Wide<Scalar>(self[0]) * scale;
        result[1] = Wide<Scalar>(self[1]) * scale;
        result[2] = Wide<Scalar>(self[2]) * scale;
        result[3] = Wide<Scalar>(self[3]) * scale;
    });
}

void NFS_THISCALL UnpackThreeMillimetres(const short* self, float* result) {
    return WithPrecision([&]<class Scalar>() -> void {
        const Scalar scale = 0x1.0624dep-10f;
        result[0] = Wide<Scalar>(self[0]) * scale;
        result[1] = Wide<Scalar>(self[1]) * scale;
        result[2] = Wide<Scalar>(self[2]) * scale;
    });
}

void NFS_THISCALL UnpackStridedShorts(const short* self, float* result,
                                      unsigned index) {
    return WithPrecision([&]<class Scalar>() -> void {
        const Scalar quarter = 0.25f;
        const Scalar second = Wide<Scalar>(self[index + 3]) * quarter;
        const Scalar third =
            Wide<Scalar>(self[index + 6]) * 0.0625f;
        result[0] = Wide<Scalar>(self[index]) * quarter;
        result[1] = second;
        result[2] = third;
    });
}

void NFS_STDCALL UnpackBytesScaled(const void* self, const unsigned char* source,
                       unsigned index, float* result) {
    return WithPrecision([&]<class Scalar>() -> void {
        const unsigned char* const record = source + index * 3;
        result[0] = Wide<Scalar>(record[0]) * Wide<Scalar>(At<float>(self, 0x24)) +
                    Wide<Scalar>(At<float>(self, 0x18));
        result[1] = Wide<Scalar>(record[1]) * Wide<Scalar>(At<float>(self, 0x28)) +
                    Wide<Scalar>(At<float>(self, 0x1c));
        result[2] = Wide<Scalar>(record[2]) * Wide<Scalar>(At<float>(self, 0x2c)) +
                    Wide<Scalar>(At<float>(self, 0x20));
    });
}

void NFS_STDCALL UnpackShortsScaled(const void* self, const unsigned short* source,
                        float* result) {
    return WithPrecision([&]<class Scalar>() -> void {
        result[0] = Wide<Scalar>(source[0]) * Wide<Scalar>(At<float>(self, 0x0c)) +
                    Wide<Scalar>(At<float>(self, 0x00));
        result[1] = Wide<Scalar>(source[1]) * Wide<Scalar>(At<float>(self, 0x10)) +
                    Wide<Scalar>(At<float>(self, 0x04));
        result[2] = Wide<Scalar>(source[2]) * Wide<Scalar>(At<float>(self, 0x14)) +
                    Wide<Scalar>(At<float>(self, 0x08));
    });
}

void NFS_STDCALL UnpackSignedShortsScaled(const void* self, const short* source,
                              float* result) {
    return WithPrecision([&]<class Scalar>() -> void {
        result[0] = Wide<Scalar>(source[0]) * Wide<Scalar>(At<float>(self, 0x10));
        result[1] = Wide<Scalar>(source[1]) * Wide<Scalar>(At<float>(self, 0x14));
        result[2] = Wide<Scalar>(source[2]) * Wide<Scalar>(At<float>(self, 0x18));
    });
}

void SubtractFromEach(int count, const float* source, const float* value,
                      float* result) {
    return WithPrecision([&]<class Scalar>() -> void {
        for (int index = 0; index < count; ++index) {
            result[0] = Wide<Scalar>(source[0]) - Wide<Scalar>(value[0]);
            result[1] = Wide<Scalar>(source[1]) - Wide<Scalar>(value[1]);
            result[2] = Wide<Scalar>(source[2]) - Wide<Scalar>(value[2]);
            source += 3;
            result += 3;
        }
    });
}

void AddToEach(int count, const float* source, const float* value,
               float* result) {
    return WithPrecision([&]<class Scalar>() -> void {
        for (int index = 0; index < count; ++index) {
            result[0] = Wide<Scalar>(source[0]) + Wide<Scalar>(value[0]);
            result[1] = Wide<Scalar>(source[1]) + Wide<Scalar>(value[1]);
            result[2] = Wide<Scalar>(source[2]) + Wide<Scalar>(value[2]);
            source += 3;
            result += 3;
        }
    });
}

void ScaleEach(int count, const float* source, float scale, float* result) {
    return WithPrecision([&]<class Scalar>() -> void {
        for (int index = 0; index < count; ++index) {
            result[0] = scale * Wide<Scalar>(source[0]);
            result[1] = scale * Wide<Scalar>(source[1]);
            result[2] = scale * Wide<Scalar>(source[2]);
            source += 3;
            result += 3;
        }
    });
}

void ScaleEachKeepingFourth(int count, const float* source, float scale,
                            float* result) {
    return WithPrecision([&]<class Scalar>() -> void {
        for (int index = 0; index < count; ++index) {
            result[0] = scale * Wide<Scalar>(source[0]);
            result[1] = scale * Wide<Scalar>(source[1]);
            result[2] = scale * Wide<Scalar>(source[2]);
            reinterpret_cast<unsigned*>(result)[3] =
                reinterpret_cast<const unsigned*>(source)[3];
            source += 4;
            result += 4;
        }
    });
}

void DotEachWith(int count, const float* source, const float* vector,
                 float* result) {
    return WithPrecision([&]<class Scalar>() -> void {
        for (int index = 0; index < count; ++index) {
            result[index] = (Wide<Scalar>(source[1]) * Wide<Scalar>(vector[1]) + Wide<Scalar>(source[2]) * Wide<Scalar>(vector[2])) +
                            Wide<Scalar>(source[0]) * Wide<Scalar>(vector[0]);
            source += 3;
        }
    });
}

int PointInsideSphere(const float* point, const void* sphere) {
    return WithPrecision([&]<class Scalar>() -> int {
        const Scalar x = Absolute(Wide<Scalar>(point[0]) - Wide<Scalar>(At<float>(sphere, 0x58)));
        const Scalar y = Absolute(Wide<Scalar>(point[1]) - Wide<Scalar>(At<float>(sphere, 0x5c)));
        const Scalar z = Absolute(Wide<Scalar>(point[2]) - Wide<Scalar>(At<float>(sphere, 0x60)));
        const Scalar radius = Wide<Scalar>(At<float>(sphere, 0x64));
        return Wide<Scalar>(radius) * radius > ((Wide<Scalar>(z) * z + Wide<Scalar>(y) * y) + Wide<Scalar>(x) * x) ? 1 : 0;
    });
}

int PointsWithinRadius2D(float x, float y, float otherX, float otherY,
                         float radius) {
    return WithPrecision([&]<class Scalar>() -> int {
        const Scalar dx = Wide<Scalar>(otherX) - x;
        const Scalar dy = Wide<Scalar>(otherY) - y;
        return Wide<Scalar>(radius) * radius > (Wide<Scalar>(dy) * dy + Wide<Scalar>(dx) * dx) ? 1 : 0;
    });
}

int ComponentsWithinTolerance3(const float* left, const float* right,
                               float tolerance) {
    return WithPrecision([&]<class Scalar>() -> int {
        if (Absolute(Wide<Scalar>(left[0]) - Wide<Scalar>(right[0])) > tolerance) {
            return 0;
        }
        if (Absolute(Wide<Scalar>(left[1]) - Wide<Scalar>(right[1])) > tolerance) {
            return 0;
        }
        return Absolute(Wide<Scalar>(left[2]) - Wide<Scalar>(right[2])) > tolerance ? 0 : 1;
    });
}

int ComponentsWithinTolerance2(const float* left, const float* right, float tolerance) {
    return WithPrecision([&]<class Scalar>() -> int {
        if (Absolute(Wide<Scalar>(left[0])-Wide<Scalar>(right[0])) > tolerance) return 0;
        return Absolute(Wide<Scalar>(left[1])-Wide<Scalar>(right[1])) > tolerance ? 0 : 1;
    });
}

bool ComponentsUnderTolerance3(const float* left, const float* right,
                               float tolerance) {
    return WithPrecision([&]<class Scalar>() -> bool {
        if (!(Absolute(Wide<Scalar>(left[0]) - Wide<Scalar>(right[0])) < tolerance)) {
            return false;
        }
        if (!(Absolute(Wide<Scalar>(left[1]) - Wide<Scalar>(right[1])) < tolerance)) {
            return false;
        }
        return Absolute(Wide<Scalar>(left[2]) - Wide<Scalar>(right[2])) < tolerance;
    });
}

int NFS_THISCALL PointInsideBox(const void* self, float x, float y, float z) {
    return WithPrecision([&]<class Scalar>() -> int {
        if (!(Absolute(Wide<Scalar>(x) - Wide<Scalar>(At<float>(self, 0x00))) < Wide<Scalar>(At<float>(self, 0x10)))) {
            return 0;
        }
        if (!(Absolute(Wide<Scalar>(y) - Wide<Scalar>(At<float>(self, 0x04))) < Wide<Scalar>(At<float>(self, 0x14)))) {
            return 0;
        }
        if (!(Absolute(Wide<Scalar>(z) - Wide<Scalar>(At<float>(self, 0x08))) < Wide<Scalar>(At<float>(self, 0x18)))) {
            return 0;
        }
        return 1;
    });
}

int NFS_THISCALL BoxInsideBox(const void* self, const void* other) {
    return WithPrecision([&]<class Scalar>() -> int {
        if (!(Absolute(Wide<Scalar>(At<float>(other, 0x00)) - Wide<Scalar>(At<float>(self, 0x00))) +
                  Wide<Scalar>(At<float>(other, 0x10)) <
              Wide<Scalar>(At<float>(self, 0x10)))) {
            return 0;
        }
        if (!(Absolute(Wide<Scalar>(At<float>(other, 0x04)) - Wide<Scalar>(At<float>(self, 0x04))) +
                  Wide<Scalar>(At<float>(other, 0x14)) <
              Wide<Scalar>(At<float>(self, 0x14)))) {
            return 0;
        }
        if (!(Absolute(Wide<Scalar>(At<float>(other, 0x08)) - Wide<Scalar>(At<float>(self, 0x08))) +
                  Wide<Scalar>(At<float>(other, 0x18)) <
              Wide<Scalar>(At<float>(self, 0x18)))) {
            return 0;
        }
        return 1;
    });
}

// Preserve the six ordered comparison polarities, including unordered input.
int NFS_THISCALL BoxesCross(const void* self, const void* other) {
    return WithPrecision([&]<class Scalar>() -> int {

        if (Wide<Scalar>(At<float>(self, 0x00)) + Wide<Scalar>(At<float>(self, 0x10)) <
            Wide<Scalar>(At<float>(other, 0x00)) - Wide<Scalar>(At<float>(other, 0x10))) {
            return 0;
        }
        if (Wide<Scalar>(At<float>(self, 0x00)) - Wide<Scalar>(At<float>(self, 0x10)) >
            Wide<Scalar>(At<float>(other, 0x00)) + Wide<Scalar>(At<float>(other, 0x10))) {
            return 0;
        }
        if (Wide<Scalar>(At<float>(self, 0x04)) + Wide<Scalar>(At<float>(self, 0x14)) <
            Wide<Scalar>(At<float>(other, 0x04)) - Wide<Scalar>(At<float>(other, 0x14))) {
            return 0;
        }
        if (Wide<Scalar>(At<float>(self, 0x04)) - Wide<Scalar>(At<float>(self, 0x14)) >
            Wide<Scalar>(At<float>(other, 0x04)) + Wide<Scalar>(At<float>(other, 0x14))) {
            return 0;
        }
        if (Wide<Scalar>(At<float>(self, 0x08)) + Wide<Scalar>(At<float>(self, 0x18)) <
            Wide<Scalar>(At<float>(other, 0x08)) - Wide<Scalar>(At<float>(other, 0x18))) {
            return 0;
        }
        if (Wide<Scalar>(At<float>(self, 0x08)) - Wide<Scalar>(At<float>(self, 0x18)) >
            Wide<Scalar>(At<float>(other, 0x08)) + Wide<Scalar>(At<float>(other, 0x18))) {
            return 0;
        }

        if (BoxInsideBox(other, self) != 0) {
            return 0;
        }
        return BoxInsideBox(self, other) == 0 ? 1 : 0;
    });
}

int RangeContainsRange(const float* low, const float* high,
                       const float* otherLow, const float* otherHigh) {
    return WithPrecision([&]<class Scalar>() -> int {
        if (Wide<Scalar>(otherLow[0]) < Wide<Scalar>(low[0])) {
            return 0;
        }
        if (Wide<Scalar>(otherHigh[0]) > Wide<Scalar>(high[0])) {
            return 0;
        }
        if (Wide<Scalar>(otherLow[1]) < Wide<Scalar>(low[1])) {
            return 0;
        }
        if (Wide<Scalar>(otherHigh[1]) > Wide<Scalar>(high[1])) {
            return 0;
        }
        return 1;
    });
}

int RangesOverlap(const float* low, const float* high, const float* otherLow,
                  const float* otherHigh) {
    return WithPrecision([&]<class Scalar>() -> int {
        if (!(Wide<Scalar>(otherLow[0]) < Wide<Scalar>(high[0]))) {
            return 0;
        }
        if (!(Wide<Scalar>(otherHigh[0]) > Wide<Scalar>(low[0]))) {
            return 0;
        }
        if (!(Wide<Scalar>(otherLow[1]) < Wide<Scalar>(high[1]))) {
            return 0;
        }
        if (!(Wide<Scalar>(otherHigh[1]) > Wide<Scalar>(low[1]))) {
            return 0;
        }
        return 1;
    });
}

int PointInsideGrownRange(const float* low, const float* high,
                          const float* point, float margin) {
    return WithPrecision([&]<class Scalar>() -> int {
        if ((Wide<Scalar>(low[0]) - margin) > Wide<Scalar>(point[0])) {
            return 0;
        }
        if ((margin + Wide<Scalar>(high[0])) < Wide<Scalar>(point[0])) {
            return 0;
        }
        if ((Wide<Scalar>(low[1]) - margin) > Wide<Scalar>(point[1])) {
            return 0;
        }
        if ((margin + Wide<Scalar>(high[1])) < Wide<Scalar>(point[1])) {
            return 0;
        }
        return 1;
    });
}

bool NFS_THISCALL RectangleOverlaps(const void* self, const float* other) {
    return WithPrecision([&]<class Scalar>() -> bool {
        if (Wide<Scalar>(other[0]) > Wide<Scalar>(At<float>(self, 0x08))) {
            return false;
        }
        if (Wide<Scalar>(other[1]) > Wide<Scalar>(At<float>(self, 0x0c))) {
            return false;
        }
        if (Wide<Scalar>(other[2]) < Wide<Scalar>(At<float>(self, 0x00))) {
            return false;
        }
        return !(Wide<Scalar>(other[3]) < Wide<Scalar>(At<float>(self, 0x04)));
    });
}

int PlaneSideIsPositive(const float* plane, const float* point) {
    return WithPrecision([&]<class Scalar>() -> int {
        return ((plane[2] * Wide<Scalar>(point[2]) + plane[1] * Wide<Scalar>(point[1])) + plane[0] * Wide<Scalar>(point[0])) +
                       plane[3] >
                       0.0f
                   ? 1
                   : 0;
    });
}

bool NFS_THISCALL SegmentNotOpposed(const void* self, const float* pair) {
    return WithPrecision([&]<class Scalar>() -> bool {
        const Scalar x = Wide<Scalar>(pair[4]) - pair[0];
        const Scalar y = Wide<Scalar>(pair[5]) - pair[1];
        const Scalar z = Wide<Scalar>(pair[6]) - pair[2];
        const Scalar dot = (y * Wide<Scalar>(At<float>(self, 0x24)) + z * Wide<Scalar>(At<float>(self, 0x28))) +
                          x * Wide<Scalar>(At<float>(self, 0x20));
        return !(dot < 0.0f);
    });
}

int TurnIsNotLeft(void* const* table, unsigned first, unsigned second,
                  unsigned third) {
    return WithPrecision([&]<class Scalar>() -> int {
        const float* const point = static_cast<const float*>(table[third]);
        const float* const middle = static_cast<const float*>(table[second]);
        const float* const other = static_cast<const float*>(table[first]);
        const Scalar cross = (Wide<Scalar>(point[1]) - middle[1]) * (Wide<Scalar>(other[0]) - middle[0]) -
                            (Wide<Scalar>(other[1]) - middle[1]) * (Wide<Scalar>(point[0]) - middle[0]);
        return cross > 0.0f ? 0 : 1;
    });
}

void StoreRatioAndComplement(void* self, const int* source) {
    return WithPrecision([&]<class Scalar>() -> void {
        // FILD/FIDIV consume exact integers even in PC24 (0x00824F3E..49).
        const Scalar twice = static_cast<Scalar>(Calculation(source[0]) * 2.0);
        const Scalar ratio = static_cast<Scalar>(twice / Calculation(source[1]));
        At<float>(self, 0x24) = ratio;
        At<float>(self, 0x20) = 1.0f - ratio;
        const Scalar unit = 0.00390625f;
        At<float>(self, 0x24) =
            Scalar(Calculation(source[2]) * At<float>(self, 0x24)) * unit;
        At<float>(self, 0x20) =
            Scalar(Calculation(source[2]) * At<float>(self, 0x20)) * unit;
    });
}

void ToViewSpace(const float* point, float* result, const void* view) {
    return WithPrecision([&]<class Scalar>() -> void {
        result[0] = (Wide<Scalar>(point[0]) - Wide<Scalar>(At<float>(view, 0xac))) / Wide<Scalar>(At<float>(view, 0xb4));
        result[1] = (Wide<Scalar>(At<float>(view, 0xb0)) - Wide<Scalar>(point[1])) / Wide<Scalar>(At<float>(view, 0xb4)) +
                    1.0f;
    });
}

void OrderTwoPairs(float* record) {
    return WithPrecision([&]<class Scalar>() -> void {
        if (Wide<Scalar>(record[0]) > Wide<Scalar>(record[4])) {
            const unsigned other = reinterpret_cast<unsigned*>(record)[4];
            const Scalar own = Wide<Scalar>(record[0]);
            record[4] = own;
            record[8] = own;
            reinterpret_cast<unsigned*>(record)[0] = other;
            reinterpret_cast<unsigned*>(record)[12] = other;
        }
        if (Wide<Scalar>(record[1]) > Wide<Scalar>(record[13])) {
            const unsigned other = reinterpret_cast<unsigned*>(record)[13];
            const Scalar own = Wide<Scalar>(record[1]);
            record[9] = own;
            record[13] = own;
            reinterpret_cast<unsigned*>(record)[1] = other;
            reinterpret_cast<unsigned*>(record)[5] = other;
        }
    });
}


// The private-register x86 entries remain in vecmid.cpp. Native callers use
// the ordinary target ABI, with each variant preserving its store order.
#if defined(__x86_64__)
void CrossIntoFirst(float* result, const float* left, const float* right) {
    return WithPrecision([&]<class Scalar>() -> void {
        const Scalar y = Wide<Scalar>(right[0])*left[2]-Wide<Scalar>(right[2])*left[0];
        const Scalar z = Wide<Scalar>(right[1])*left[0]-Wide<Scalar>(left[1])*right[0];
        const Scalar x = Wide<Scalar>(right[2])*left[1]-Wide<Scalar>(right[1])*left[2];
        result[0]=x; result[1]=y; result[2]=z;
    });
}
float* CrossIntoLast(const float* left, const float* right, float* result) {
    return WithPrecision([&]<class Scalar>() -> float* {
        CrossIntoFirst(result,left,right); return result;
    });
}
void CrossIntoLastSwapped(const float* left, const float* right, float* result) {
    return WithPrecision([&]<class Scalar>() -> void {
        result[0]=Wide<Scalar>(right[2])*left[1]-Wide<Scalar>(left[2])*right[1];
        result[1]=Wide<Scalar>(left[2])*right[0]-Wide<Scalar>(left[0])*right[2];
        result[2]=Wide<Scalar>(left[0])*right[1]-Wide<Scalar>(left[1])*right[0];
    });
}
float* CrossOfSelf(const float* self, float* result, const float* right) {
    return WithPrecision([&]<class Scalar>() -> float* {
        const volatile float x =Wide<Scalar>(self[1])*right[2]-Wide<Scalar>(self[2])*right[1];
        const volatile float y =Wide<Scalar>(self[2])*right[0]-Wide<Scalar>(self[0])*right[2];
        const Scalar z=Wide<Scalar>(self[0])*right[1]-Wide<Scalar>(self[1])*right[0];
        result[0]=x; result[1]=y; result[2]=z; return result;
    });
}
float* CrossThroughLocals(float* result, const float* left, const float* right) {
    return WithPrecision([&]<class Scalar>() -> float* {
        return CrossOfSelf(left,result,right);
    });
}
#endif

Calculation DistanceToPoint3(const float* stored, const float* point) {
    return WithPrecision([&]<class Scalar>() -> Calculation {
        const Scalar x = Wide<Scalar>(stored[0])-point[0];
        const Scalar y = Wide<Scalar>(stored[1])-point[1];
        const Scalar z = Wide<Scalar>(stored[2])-point[2];
        return Sqrt((Wide<Scalar>(x)*x+Wide<Scalar>(z)*z)+Wide<Scalar>(y)*y);
    });
}
void UnpackTwoAnglesScaled(const unsigned short* source, float* first,
                           float* second, float scale) {
    return WithPrecision([&]<class Scalar>() -> void {
        // 0x008A2C74 and 0x00895444: unsigned angle normalization and pi.
        *first=Wide<Scalar>(source[0])*scale*0x1.0001p-16f-0x1.921fb6p+1f;
        *second=Wide<Scalar>(source[1])*scale*0.000015259022f-0x1.921fb6p+1f;
    });
}
void PublishUnitShift(unsigned shift) {
    return WithPrecision([&]<class Scalar>() -> void {
        const int unit=static_cast<int>(1u<<shift);
#if defined(__i386__)
        *reinterpret_cast<unsigned*>(NFS_AT_INT(data_008F5928))=~(0xffffffffu<<shift);
        *reinterpret_cast<float*>(NFS_AT_INT(bss_0091DD50))=static_cast<float>(unit);
        *reinterpret_cast<float*>(NFS_AT_INT(bss_0091DD54))=1.0f/static_cast<float>(unit);
#else
        packedRotationState.mask=~(0xffffffffu<<shift);
        packedRotationState.packScale=static_cast<float>(unit);
        packedRotationState.unpackScale=1.0f/packedRotationState.packScale;
#endif
    });
}


int VisibleStateForPlanes(const float* plane, const float* point) {
    return WithPrecision([&]<class Scalar>() -> int {
        for (int index=0;index<6;++index,plane+=4) {
            const Scalar distance=((Wide<Scalar>(plane[2])*point[2]+Wide<Scalar>(plane[0])*point[0])+Wide<Scalar>(plane[1])*point[1])+plane[3];
            if (!(distance>0.0f)) return 0;
        }
        return 2;
    });
}
void ScaleAddTriple(float* accumulator, const float* direction, float scale) {
    return WithPrecision([&]<class Scalar>() -> void {
        accumulator[0]=Wide<Scalar>(scale)*direction[0]+accumulator[0];
        accumulator[1]=Wide<Scalar>(scale)*direction[1]+accumulator[1];
        accumulator[2]=Wide<Scalar>(scale)*direction[2]+accumulator[2];
    });
}
} // namespace nfs::math
