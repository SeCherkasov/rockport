#include "game/math/native_exponent.h"
#include "platform/render/math.h"
#include "game/math/calculation.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/native_transcendentals.h"
#include "game/math/f32_nan_selection.h"

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstring>
#include <type_traits>
#include <xmmintrin.h>

namespace nfs::platform::render {
namespace {

// GCC may commute the operands of the SSE intrinsics, changing which NaN
// payload survives. These two instruction boundaries retain D3DX's operands.
__attribute__((target("sse"))) __m128 Product(__m128 left, __m128 right) {
    asm("mulps %1,%0" : "+x"(left) : "x"(right));
    return left;
}
__attribute__((target("sse"))) __m128 Sum(__m128 left, __m128 right) {
    asm("addps %1,%0" : "+x"(left) : "x"(right));
    return left;
}

// D3DX's scalar x87 paths retain their exponent range between F32 stores.
__attribute__((noipa)) math::Calculation LoadedNaN(unsigned word) {
    return std::bit_cast<float>(word|0x400000u);
}
template<class Real> struct D3dxScalar {
    math::Calculation value;
    D3dxScalar(math::Calculation incoming):value(incoming){
#if defined(__i386__)
        volatile math::Calculation loaded=incoming;value=loaded;
#endif
        if(std::isnan(incoming))value=LoadedNaN(std::bit_cast<unsigned>(math::StoreCalculation32(incoming)));
    }
    operator math::Calculation()const{return value;}
    static D3dxScalar Rounded(math::Calculation value){return math::RoundCalculation<Real>(value);}
    static D3dxScalar Select(D3dxScalar a,D3dxScalar b,math::Calculation result) {
        if(!std::isnan(a.value)||!std::isnan(b.value))return Rounded(result);
        const unsigned left=std::bit_cast<unsigned>(math::StoreCalculation32(a.value));
        const unsigned right=std::bit_cast<unsigned>(math::StoreCalculation32(b.value));
        const unsigned answer=std::bit_cast<unsigned>(math::StoreCalculation32(result));
        if((left&0x7fffffffu)>0x7f800000u && (right&0x7fffffffu)>0x7f800000u)
            return std::bit_cast<float>(math::SelectLoadedFloatNaN(left,right,answer));
        return Rounded(result);
    }
    friend D3dxScalar operator+(D3dxScalar a,D3dxScalar b){return Select(a,b,a.value+b.value);}
    friend D3dxScalar operator-(D3dxScalar a,D3dxScalar b){return Select(a,b,a.value-b.value);}
    friend D3dxScalar operator*(D3dxScalar a,D3dxScalar b){return Select(a,b,a.value*b.value);}
    friend D3dxScalar operator/(D3dxScalar a,D3dxScalar b){return Select(a,b,a.value/b.value);}
    static D3dxScalar Memory(D3dxScalar reg,unsigned raw,math::Calculation result) {
        const float memory=std::bit_cast<float>(raw);
        if(!std::isnan(reg.value)||!std::isnan(memory))return Rounded(result);
        const unsigned loaded=std::bit_cast<unsigned>(math::StoreCalculation32(reg.value));
        if((loaded&0x7fffffffu)>0x7f800000u && (raw&0x7fffffffu)>0x7f800000u)
            return std::bit_cast<float>(math::SelectLoadedFloatNaN(loaded,raw,0));
        return Rounded(result);
    }
    D3dxScalar DivideMemory(float memory)const{
        const volatile unsigned raw=std::bit_cast<unsigned>(memory);
        return Memory(*this,raw,value/memory);
    }
    D3dxScalar MultiplyMemory(float memory)const{
        const volatile unsigned raw=std::bit_cast<unsigned>(memory);
        return Memory(*this,raw,value*memory);
    }
    D3dxScalar AddMemory(float memory)const{
        const volatile unsigned raw=std::bit_cast<unsigned>(memory);
        return Memory(*this,raw,value+memory);
    }
    D3dxScalar DivideMemoryReverse(float memory)const{
        const volatile unsigned raw=std::bit_cast<unsigned>(memory);
        return Memory(*this,raw,math::Calculation(memory)/value);
    }
    float Store()const{return math::StoreCalculation32(value);}
};

}  // namespace

__attribute__((target("sse")))
void* NFS_PLATFORM_CALL MatrixMultiply(void* out, const void* first, const void* second) {
    const auto* a = static_cast<const float*>(first);
    const auto* b = static_cast<const float*>(second);
    const __m128 row0 = _mm_loadu_ps(b), row1 = _mm_loadu_ps(b + 4);
    const __m128 row2 = _mm_loadu_ps(b + 8), row3 = _mm_loadu_ps(b + 12);
    float result[16];
    // D3DXMatrixMultiply is an SSE boundary on both architectures. Each
    // product and sum rounds to F32 regardless of the x87 precision control.
    // Keep the provider's operand order, including NaN and signed-zero cases.
    for (unsigned row = 0; row < 4; ++row) {
        __m128 sum = Sum(Product(_mm_set1_ps(a[row * 4 + 1]), row1),
                          Product(_mm_set1_ps(a[row * 4]), row0));
        sum = Sum(sum, Product(_mm_set1_ps(a[row * 4 + 2]), row2));
        sum = Sum(sum, Product(_mm_set1_ps(a[row * 4 + 3]), row3));
        _mm_storeu_ps(result + row * 4, sum);
    }
    // No output is published until every input has been consumed.
    std::memcpy(out, result, sizeof result);
    return out;
}

void* NFS_PLATFORM_CALL MatrixTranspose(void* out, const void* matrix) {
    const auto* m = static_cast<const float*>(matrix);
    float result[16];
    for (unsigned i = 0; i < 4; ++i)
        for (unsigned j = 0; j < 4; ++j) result[i * 4 + j] = m[j * 4 + i];
    std::memcpy(out, result, sizeof(result));
    return out;
}

void* NFS_PLATFORM_CALL MatrixInverse(void* out, void* determinant, const void* matrix) {
#if defined(__x86_64__)
    return math::WithPrecision([&]<class Real>() -> void* {
    if constexpr (std::is_same_v<Real, float>) {
        // A tiny pivot's reciprocal may overflow binary32 even though the
        // other inverse entries remain finite. Condition the matrix, or keep
        // this exceptional elimination in binary64 and narrow only outputs.
        const auto* source = static_cast<const float*>(matrix);
        bool wideExponent = false;
        for (unsigned i = 0; i != 16; ++i) {
            const float magnitude = std::fabs(source[i]);
            if (std::isfinite(magnitude) && magnitude != 0 &&
                (magnitude < 0x1p-30f || magnitude > 0x1p30f)) wideExponent = true;
        }
        if (wideExponent) {
            int low = 1024;
            int high = -1024;
            bool finite = true;
            for (unsigned i = 0; i != 16; ++i) {
                if (!std::isfinite(source[i])) finite = false;
                else if (source[i] != 0) {
                    const int exponent = std::ilogb(source[i]);
                    if (exponent < low) low = exponent;
                    if (exponent > high) high = exponent;
                }
            }
            if (finite && high - low < 24) {
                float scaled[16];
                float inverse[16];
                float scaledDeterminant;
                for (unsigned i = 0; i != 16; ++i) scaled[i] = ::nfs::math::NativeScalbn(source[i], -high);
                if (MatrixInverse(inverse, determinant ? &scaledDeterminant : nullptr, scaled) == nullptr) {
                    if (determinant) *static_cast<float*>(determinant) = 0;
                    return nullptr;
                }
                auto* result = static_cast<float*>(out);
                for (unsigned i = 0; i != 16; ++i)
                    result[i] = static_cast<float>(::nfs::math::NativeScalbn(double(inverse[i]), -high));
                if (determinant)
                    *static_cast<float*>(determinant) = static_cast<float>(::nfs::math::NativeScalbn(double(scaledDeterminant), high * 4));
                return out;
            }
            const auto held = ::nfs::platform::CurrentPrecision();
            struct Restore {
                ::nfs::platform::NativeFpPrecision precision;
                ~Restore() { ::nfs::platform::SetPrecision(precision); }
            } restore{held};
            ::nfs::platform::SetPrecision(::nfs::platform::NativeFpPrecision::Double);
            return MatrixInverse(out, determinant, matrix);
        }
    }
#else
    using Real = double;
#endif
    const auto* m = static_cast<const float*>(matrix);
    Real a[4][8]{};
    for (unsigned i = 0; i < 4; ++i) {
        for (unsigned j = 0; j < 4; ++j) a[i][j] = m[i * 4 + j];
        a[i][i + 4] = 1;
    }
    Real det = 1;
    for (unsigned i = 0; i < 4; ++i) {
        unsigned pivot = i;
        for (unsigned j = i + 1; j < 4; ++j)
            if (std::abs(a[j][i]) > std::abs(a[pivot][i])) pivot = j;
        if (a[pivot][i] == 0) {
            if (determinant) *static_cast<float*>(determinant) = 0;
            return nullptr;
        }
        if (pivot != i) {
            for (unsigned k = 0; k < 8; ++k) std::swap(a[i][k], a[pivot][k]);
            det = -det;
        }
        Real scale = a[i][i];
        det *= scale;
        for (Real& value : a[i]) value /= scale;
        for (unsigned j = 0; j < 4; ++j) {
            if (j == i) continue;
            scale = a[j][i];
            for (unsigned k = 0; k < 8; ++k) a[j][k] -= scale * a[i][k];
        }
    }
    auto* result = static_cast<float*>(out);
    for (unsigned i = 0; i < 4; ++i)
        for (unsigned j = 0; j < 4; ++j) result[i * 4 + j] = a[i][j + 4];
    if (determinant) *static_cast<float*>(determinant) = det;
    return out;
#if defined(__x86_64__)
    });
#endif
}

__attribute__((target("sse")))
void* NFS_PLATFORM_CALL Vec3Transform(void* out, const void* vector, const void* matrix) {
    const auto* v = static_cast<const float*>(vector);
    const auto* m = static_cast<const float*>(matrix);
    __m128 sum = Sum(Product(_mm_set1_ps(v[1]), _mm_loadu_ps(m + 4)),
                      Product(_mm_set1_ps(v[0]), _mm_loadu_ps(m)));
    sum = Sum(sum, Product(_mm_set1_ps(v[2]), _mm_loadu_ps(m + 8)));
    sum = Sum(sum, _mm_loadu_ps(m + 12));
    // All three input coordinates and the matrix precede the single store.
    _mm_storeu_ps(static_cast<float*>(out), sum);
    return out;
}

__attribute__((target("sse")))
void* NFS_PLATFORM_CALL Vec4Transform(void* out, const void* vector, const void* matrix) {
    const auto* v = static_cast<const float*>(vector);
    const auto* m = static_cast<const float*>(matrix);
    const __m128 value = _mm_loadu_ps(v);
    const __m128 x = _mm_shuffle_ps(value, value, 0x00);
    const __m128 y = _mm_shuffle_ps(value, value, 0x55);
    const __m128 z = _mm_shuffle_ps(value, value, 0xaa);
    const __m128 w = _mm_shuffle_ps(value, value, 0xff);
    __m128 sum = Sum(Product(y, _mm_loadu_ps(m + 4)), Product(x, _mm_loadu_ps(m)));
    sum = Sum(sum, Product(z, _mm_loadu_ps(m + 8)));
    // D3DX 10029e10 adds the accumulated XYZ terms to W's product.
    // Operand order also determines NaN payloads and signed-zero results.
    _mm_storeu_ps(static_cast<float*>(out), Sum(Product(w, _mm_loadu_ps(m + 12)), sum));
    return out;
}

void* NFS_PLATFORM_CALL Vec3TransformNormal(void* out, const void* vector, const void* matrix) {
    return math::WithPrecision([&]<class Real>() -> void* {
        using Scalar=D3dxScalar<Real>;
        const auto* source=static_cast<const float*>(vector);
        const Scalar x=source[0],y=source[1],z=source[2];
        const auto* m=static_cast<const volatile float*>(matrix);
        auto* result=static_cast<float*>(out);
        // Input coordinates precede every store, but matrix columns stay live.
        for(unsigned i=0;i<2;++i)
            result[i]=((Scalar(m[i])*x+Scalar(m[4+i])*y)+Scalar(m[8+i])*z).Store();
        result[2]=((x.MultiplyMemory(m[2])+y.MultiplyMemory(m[6]))+z.MultiplyMemory(m[10])).Store();
        return out;
    });
}

void* NFS_PLATFORM_CALL Vec3Normalize(void* out, const void* vector) {
    return math::WithPrecision([&]<class Real>() -> void* {
        using Scalar=D3dxScalar<Real>;
        const auto* source=static_cast<const volatile float*>(vector);
        auto* result=static_cast<float*>(out);
        if(source==nullptr){result[0]=result[1]=result[2]=0;return out;}
        const Scalar x=source[0],y=source[1],z=source[2];
        const Scalar length=Scalar::Rounded(::nfs::SquareRoot((x*x+y*y)+z*z));
        if(length.value==0) {
            result[0]=result[1]=result[2]=0;
        } else {
            result[0]=(x/length).Store();
            result[1]=(Scalar(source[1])/length).Store();
            result[2]=length.DivideMemoryReverse(source[2]).Store();
        }
        return out;
    });
}

void* NFS_PLATFORM_CALL Vec3TransformCoordArray(void* out, unsigned outStride,
                                              const void* vectors, unsigned stride,
                                              const void* matrix, unsigned count) {
    return math::WithPrecision([&]<class Real>() -> void* {
        using Scalar=D3dxScalar<Real>;
        auto* dst=static_cast<unsigned char*>(out);
        const auto* src=static_cast<const unsigned char*>(vectors);
        const auto* m=static_cast<const volatile float*>(matrix);
        for(unsigned i=0;i<count;++i) {
            const auto* v=reinterpret_cast<const float*>(src+std::size_t(i)*stride);
            const Scalar x=v[0],y=v[1],z=v[2];
            const auto column=[&](unsigned j){return ((Scalar(m[j])*x+Scalar(m[4+j])*y)+Scalar(m[8+j])*z).AddMemory(m[12+j]);};
            const Scalar w=column(3);
            const Scalar yResult=column(1)/w,zResult=column(2)/w;
            const Scalar xResult=((x.MultiplyMemory(m[0])+y.MultiplyMemory(m[4]))+z.MultiplyMemory(m[8])).AddMemory(m[12])/w;
            auto* result=reinterpret_cast<float*>(dst+std::size_t(i)*outStride);
            result[0]=xResult.Store();result[1]=yResult.Store();result[2]=zResult.Store();
        }
        return out;
    });
}

void* NFS_PLATFORM_CALL MatrixTranslation(void* out, unsigned x, unsigned y, unsigned z) {
    float m[16]{};
    m[0] = m[5] = m[10] = m[15] = 1;
    m[12] = std::bit_cast<float>(x);
    m[13] = std::bit_cast<float>(y);
    m[14] = std::bit_cast<float>(z);
    std::memcpy(out, m, sizeof(m));
    return out;
}

void* NFS_PLATFORM_CALL MatrixOrthoLH(void* out, unsigned width, unsigned height,
                                    unsigned nearZ, unsigned farZ) {
    return math::WithPrecision([&]<class Real>() -> void* {
        using Scalar=D3dxScalar<Real>;
        const Scalar near=std::bit_cast<float>(nearZ),far=std::bit_cast<float>(farZ);
        auto* m=static_cast<float*>(out);
        for(unsigned i=0;i<16;++i)m[i]=0;
        m[15]=1;
        m[0]=(Scalar(2)/Scalar(std::bit_cast<float>(width))).Store();
        m[5]=(Scalar(2)/Scalar(std::bit_cast<float>(height))).Store();
        m[10]=(Scalar(1)/(far-near)).Store();
        m[14]=(near/(near-far)).Store();
        return out;
    });
}

void* NFS_PLATFORM_CALL MatrixPerspectiveLH(void* out, unsigned width, unsigned height,
                                          unsigned nearZ, unsigned farZ) {
    return math::WithPrecision([&]<class Real>() -> void* {
        using Scalar=D3dxScalar<Real>;
        const Scalar near=std::bit_cast<float>(nearZ),far=std::bit_cast<float>(farZ);
        auto* m=static_cast<float*>(out);
        for(unsigned i=0;i<16;++i)m[i]=0;
        m[11]=1;
        const Scalar twiceNear=near+near;
        m[0]=(twiceNear/Scalar(std::bit_cast<float>(width))).Store();
        m[5]=twiceNear.DivideMemory(std::bit_cast<float>(height)).Store();
        m[10]=(far/(far-near)).Store();
        m[14]=((far*near)/(near-far)).Store();
        return out;
    });
}

} // namespace nfs::platform::render
