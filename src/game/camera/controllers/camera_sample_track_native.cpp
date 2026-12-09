#if defined(__x86_64__)
#include "core/hook.h"
#include "game/camera/controllers/cubiccameramover.h"
#include "game/camera/controllers/camera_pose_block.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include <bit>
#include <cstdint>
namespace nfs::math { void NFS_STDCALL BlendOne(float*, const float*, const float*, float); }
namespace nfs::sweep23 {
void NFS_STDCALL Lerp2_653530(float*, const float*, const float*, float);
void NFS_STDCALL Lerp3_653570(float*, const float*, const float*, float);
void NFS_STDCALL Lerp4_6535c0(float*, const float*, const float*, float);
}
namespace nfs::camera {
namespace {
using Word = unsigned __attribute__((may_alias));
template<class Blend> void Interior(const CubicCameraSampleTable& table, const CameraSampleArguments& args,
                                  int frame, unsigned stride, Blend blend) {
    math::WithPrecision([&]<class Real>() {
        math::Calculation base = frame;
        if (base > args.time) base = math::RoundCalculation<Real>(base - 1.0);
        const float fraction = static_cast<float>(math::RoundCalculation<Real>(math::Calculation(args.time) - base));
        const auto address = reinterpret_cast<std::uintptr_t>(table.data) + static_cast<unsigned>(frame) * stride;
        const void* const current = reinterpret_cast<const void*>(address);
        const void* const next = reinterpret_cast<const void*>(address + stride);
        void* const output = args.result;
        blend(output, next, current, fraction);
    });
}
}
CameraSampleLocation CubicCameraSampleTable::Locate(const CameraSampleArguments& args) const {
    return math::WithPrecision([&]<class Real>() {
        auto value = math::RoundCalculation<Real>(math::Calculation(args.time) - math::Calculation(first));
        const unsigned total = count;
        value = math::RoundCalculation<Real>(value * math::Calculation(step));
        args.time = static_cast<float>(value);
        return CameraSampleLocation{math::IntegerConversion::ToInt32(value), total};
    });
}
const void* CubicCameraSampleTable::Frame(unsigned index, unsigned stride) const {
    return reinterpret_cast<const void*>(reinterpret_cast<std::uintptr_t>(data) + index * stride);
}
bool CubicCameraSampleTable::CopyEndpoint(const CameraSampleArguments& args,
        const CameraSampleLocation& location, unsigned stride, unsigned words) const {
    const unsigned lastIndex = location.count - 1;
    unsigned index;
    if (location.frame < 0) index = 0;
    else if (location.frame >= std::bit_cast<int>(lastIndex)) index = lastIndex;
    else return false;
    auto* source = static_cast<const volatile Word*>(Frame(index, stride));
    if (words == 44) {
        auto* const output = static_cast<volatile Word*>(args.result);
        for (unsigned i = 0; i != words; ++i) output[i] = source[i];
    } else {
        const unsigned firstWord = source[0];
        auto* const output = static_cast<volatile Word*>(args.result);
        output[0] = firstWord;
        for (unsigned i = 1; i != words; ++i) output[i] = source[i];
    }
    return true;
}
void CubicCameraSampleTable::SampleScalar(const CameraSampleArguments& args) const {
    const auto location = Locate(args);
    if (!CopyEndpoint(args, location, 4, 1))
        Interior(*this, args, location.frame, 4, [](void* out, const void* from, const void* to, float t) {
            math::BlendOne(static_cast<float*>(out), static_cast<const float*>(from), static_cast<const float*>(to), t);
        });
}
void CubicCameraSampleTable::SampleVector2(const CameraSampleArguments& args) const {
    const auto location = Locate(args);
    if (!CopyEndpoint(args, location, 8, 2))
        Interior(*this, args, location.frame, 8, [](void* out, const void* from, const void* to, float t) {
            sweep23::Lerp2_653530(static_cast<float*>(out), static_cast<const float*>(from), static_cast<const float*>(to), t);
        });
}
void CubicCameraSampleTable::SampleVector3(const CameraSampleArguments& args) const {
    const auto location = Locate(args);
    if (!CopyEndpoint(args, location, 16, 4))
        Interior(*this, args, location.frame, 16, [](void* out, const void* from, const void* to, float t) {
            sweep23::Lerp3_653570(static_cast<float*>(out), static_cast<const float*>(from), static_cast<const float*>(to), t);
        });
}
void CubicCameraSampleTable::SampleVector4(const CameraSampleArguments& args) const {
    const auto location = Locate(args);
    if (!CopyEndpoint(args, location, 16, 4))
        Interior(*this, args, location.frame, 16, [](void* out, const void* from, const void* to, float t) {
            sweep23::Lerp4_6535c0(static_cast<float*>(out), static_cast<const float*>(from), static_cast<const float*>(to), t);
        });
}
void CubicCameraSampleTable::SamplePose(const CameraSampleArguments& args) const {
    const auto location = Locate(args);
    if (!CopyEndpoint(args, location, 176, 44))
        Interior(*this, args, location.frame, 176, [](void* out, const void* from, const void* to, float t) {
            static_cast<CameraPoseBlock*>(out)->BlendFrom(*static_cast<const CameraPoseBlock*>(from),
                *static_cast<const CameraPoseBlock*>(to), t);
        });
}
void NFS_THISCALL CubicCameraSampleTable::ReadVector2(void* table, void* result, float time) {
    const CameraSampleArguments args{result, time}; static_cast<CubicCameraSampleTable*>(table)->SampleVector2(args);
}
void NFS_THISCALL CubicCameraSampleTable::ReadVector3(void* table, void* result, float time) {
    const CameraSampleArguments args{result, time}; static_cast<CubicCameraSampleTable*>(table)->SampleVector3(args);
}
void NFS_THISCALL CubicCameraSampleTable::ReadVector4(void* table, void* result, float time) {
    const CameraSampleArguments args{result, time}; static_cast<CubicCameraSampleTable*>(table)->SampleVector4(args);
}
void NFS_THISCALL CubicCameraSampleTable::ReadPose(void* table, void* result, float time) {
    const CameraSampleArguments args{result, time}; static_cast<CubicCameraSampleTable*>(table)->SamplePose(args);
}
} // namespace nfs::camera
namespace nfs::world {
void NFS_THISCALL Sample_46f410(void* table, float* result, float time) {
    const camera::CameraSampleArguments args{result, time};
    static_cast<camera::CubicCameraSampleTable*>(table)->SampleScalar(args);
}
}
NFS_BIND_CODE(0x0046f410, nfs::world::Sample_46f410);
NFS_DIAGNOSTIC_CODE(0x0046f410, nfs::world::Sample_46f410);
NFS_BIND_CODE(0x0046f4a0, nfs::camera::CubicCameraSampleTable::ReadVector2);
NFS_DIAGNOSTIC_CODE(0x0046f4a0, nfs::camera::CubicCameraSampleTable::ReadVector2);
NFS_BIND_CODE(0x0046f540, nfs::camera::CubicCameraSampleTable::ReadVector3);
NFS_DIAGNOSTIC_CODE(0x0046f540, nfs::camera::CubicCameraSampleTable::ReadVector3);
NFS_BIND_CODE(0x0046f020, nfs::camera::CubicCameraSampleTable::ReadVector4);
NFS_DIAGNOSTIC_CODE(0x0046f020, nfs::camera::CubicCameraSampleTable::ReadVector4);
NFS_BIND_CODE(0x0046f2b0, nfs::camera::CubicCameraSampleTable::ReadPose);
NFS_DIAGNOSTIC_CODE(0x0046f2b0, nfs::camera::CubicCameraSampleTable::ReadPose);
#endif
