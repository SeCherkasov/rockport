#include "core/hook.h"
#include "core/original.h"
#include "game/math/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Keep the comparison stand on its original-address storage.
#define NFS_OBJ_DIRECT(object) (::nfs::copy::object)
#define NFS_PTR_DIRECT(object) (&::nfs::copy::object)

// Where on this path is parameter `t`?
//
// 0x00659AE0 turns a parameter into a point. thiscall, `ret 0x4`, and the
// answer is a pointer, not a value.
//
// The kind at +0x08 says what happens outside the path's own range:
//
//   0  clamp     -- the parameter is pinned to [0, count-1];
//   1  wrap      -- it is folded back into [0, count) by 0x0045DAC0;
//   2  extend    -- the path is carried on straight, along the direction of
//                   its first or its last segment, and the answer is a point
//                   that is not on the path at all.
//
// Kinds 0 and 1 and anything else end in the same place: the parameter is
// cut toward zero and the point at that index is returned, straight out of
// the path's own array. Only kind 2, and only when the parameter falls
// outside, builds a point -- and it builds it in three globals at 0x00926000
// and hands back their address. Every caller that keeps the answer past the
// next call to this function is keeping a pointer to those globals.
//
// -- what is transcribed carefully ---------------------------------------
//
// Where the original narrows. The direction of the first segment is worked
// out on the register stack; its z is stored to four bytes and read back
// before it is scaled, its x and y are not. So the z of an extended point can
// differ in the last bit from the x and y beside it. That is the original's
// register allocation showing through, and it is written the way it happens.
//
// The step at the end is `call 0x007C4B80` -- the CRT's `_ftol`. It takes its
// argument on the register stack and answers in edx:eax, which no C
// declaration can say, and the project writes such a call as the cast it is;
//
// The flag at 0x00926010 is read as a byte by the original and written back
// as a word. It is read here as a word too: the bit asked about is in the low
// byte either way, and one type at one address is worth more than the width
// of a load nothing else can see.

// Scratch values stay on the address access path: distinct objects let GCC
// reorder path reads across their writes in the extended-point branches.
namespace nfs::math {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x004102F0: `float* Subtract3(const float* self, float* out,
//                               const float* other)`, thiscall, `ret 0x8`.
// Writes `self - other` into `out` and answers `out`.
using Subtract3Fn = float* NFS_THISCALL(const void* self, float* out,
                                        const float* other);
constexpr unsigned kSubtract3 = 0x004102f0u;

// 0x0045DAC0: `float FoldIntoRange(float value, float span)`, cdecl, plain
// `ret`. `|span| * frac(value / |span|)` with the quotient floored.
//
// Declared as answering `long double`: the original leaves the product on the
// register stack and its caller is the one that narrows it.
using FoldFn = long double(float value, float span);
constexpr unsigned kFold = 0x0045dac0u;

}  // namespace

// 0x00659AE0: `Vector3* SampleAt(Path* self, float parameter)`
void* NFS_THISCALL SampleAt_659ae0(void* self, float parameter) {
    if ((NFS_OBJ_DIRECT(bss_00926010) & 1u) == 0u) {
        NFS_OBJ_DIRECT(bss_00926010) |= 1u;
    }

    const int kind = At<int>(self, 0x08);

    // How far the parameter may go before it is outside.
    float limit;
    if (kind == 0 || kind == 2) {
        limit = static_cast<float>(At<int>(self, 0x04) - 1);
    } else if (kind == 1) {
        limit = static_cast<float>(At<int>(self, 0x04));
    } else {
        limit = 0.0f;
    }

    if (kind == 2) {
        if (parameter < NFS_OBJ_DIRECT(sharedFloatZero)) {
            // Before the start: back along the first segment.
            const float* const points = At<const float*>(self, 0x0c);
            const long double alongX =
                static_cast<long double>(points[4]) - points[0];
            const long double alongY =
                static_cast<long double>(points[5]) - points[1];
            const float alongZ = static_cast<float>(
                static_cast<long double>(points[6]) - points[2]);

            NFS_OBJ(bss_00926000) = static_cast<float>(alongX * parameter);
            NFS_OBJ(bss_00926004) = static_cast<float>(alongY * parameter);
            NFS_OBJ(bss_00926008, .field_00) = static_cast<float>(alongZ * parameter);

            const float* const start = At<const float*>(self, 0x0c);
            const long double startY = start[1];
            const long double startZ = start[2];
            NFS_OBJ(bss_00926000) = static_cast<float>(
                static_cast<long double>(NFS_OBJ(bss_00926000)) + start[0]);
            NFS_OBJ(bss_00926004) =
                static_cast<float>(startY + NFS_OBJ(bss_00926004));
            NFS_OBJ(bss_00926008, .field_00) =
                static_cast<float>(startZ + NFS_OBJ(bss_00926008, .field_00));
            return NFS_PTR_DIRECT(bss_00926000);
        }

        if (parameter > limit) {
            // Past the end: on along the last segment.
            float segment[4];
            const int count = At<int>(self, 0x04);
            unsigned char* const points = At<unsigned char*>(self, 0x0c);
            const float* const along = ::nfs::CodeAt<Subtract3Fn>(kSubtract3)(
                points + (count - 1) * 16, segment,
                reinterpret_cast<const float*>(points + (count - 2) * 16));

            const long double alongY = along[1];
            const long double alongZ = along[2];
            const long double alongX = along[0];
            const float beyond = static_cast<float>(
                static_cast<long double>(parameter) - limit);

            NFS_OBJ(bss_00926000) = static_cast<float>(alongX * beyond);
            NFS_OBJ(bss_00926004) = static_cast<float>(alongY * beyond);
            NFS_OBJ(bss_00926008, .field_00) = static_cast<float>(alongZ * beyond);

            const int again = At<int>(self, 0x04);
            const float* const last = reinterpret_cast<const float*>(
                At<unsigned char*>(self, 0x0c) + (again - 1) * 16);
            const long double lastY = last[1];
            const long double lastZ = last[2];
            NFS_OBJ(bss_00926000) = static_cast<float>(
                static_cast<long double>(NFS_OBJ(bss_00926000)) + last[0]);
            NFS_OBJ(bss_00926004) =
                static_cast<float>(lastY + NFS_OBJ(bss_00926004));
            NFS_OBJ(bss_00926008, .field_00) =
                static_cast<float>(lastZ + NFS_OBJ(bss_00926008, .field_00));
            return NFS_PTR_DIRECT(bss_00926000);
        }
    } else if (kind == 1) {
        parameter =
            static_cast<float>(::nfs::CodeAt<FoldFn>(kFold)(parameter, limit));
    } else if (kind == 0) {
        if (parameter < NFS_OBJ_DIRECT(sharedFloatZero)) {
            parameter = 0.0f;
        } else if (parameter > limit) {
            parameter = limit;
        }
    }

    const int index = static_cast<int>(static_cast<long long>(parameter));
    return At<unsigned char*>(self, 0x0c) + index * 16;
}

}  // namespace nfs::math

NFS_BIND_CODE(0x00659ae0, nfs::math::SampleAt_659ae0);
NFS_DIAGNOSTIC_CODE(0x00659ae0, nfs::math::SampleAt_659ae0);
