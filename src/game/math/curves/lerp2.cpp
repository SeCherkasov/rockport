#include "game/math/curves/curve_operands.h"
#include "game/math/curves/spline_runtime_layout.h"
#include <cstdint>
#include "game/math/curves/spline_basis.h"
#include "core/field.h"
#if !defined(__x86_64__)
#include "core/hook.h"
#endif
#include "core/original.h"
#if !defined(__x86_64__)
#include "game/file/legacy/file.h"
#endif
#if !defined(__x86_64__)
#include "game/memory/pools/objpool.h"
#endif
#if !defined(__x86_64__)
#include "game/math/original_data/objects.h"
#endif
#if !defined(__x86_64__)
#include "core/original_data/shared/objects.h"
#endif

namespace nfs::math {

float* MultiplyAdd2IntoFirst(float* result, const float* base,
                             const float* direction, float amount);
float* MultiplyAdd3IntoFirst(float* result, const float* base,
                             const float* direction, float amount);
void MultiplyAdd4Through(float* result, const float* base,
                         const float* direction, float scale);

}  // namespace nfs::math

namespace nfs::sweep23 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

}  // namespace

// -------------------------------------------------------------- records ----

// 0x00650E10. A record laid out from a four-vector: the three components in
// place, and the fourth word copied into three separate fields.
void NFS_THISCALL InitFromVector_650e10(void* self, const void* source) {
    const float y = At<float>(source, 0x04);
    const unsigned w = At<unsigned>(source, 0x0c);
    const float z = At<float>(source, 0x08);
    const unsigned x = At<unsigned>(source, 0x00);
    At<unsigned>(self, 0x00) = x;
    At<float>(self, 0x04) = y;
    At<unsigned>(self, 0x14) = w;
    At<float>(self, 0x08) = z;
    At<unsigned>(self, 0x10) = w;
    At<unsigned>(self, 0x18) = w;
    At<unsigned short>(self, 0x0c) = 0;
    At<unsigned short>(self, 0x0e) = 0;
    At<unsigned>(self, 0x1c) = 0;
    At<unsigned>(self, 0x20) = 0;
    At<unsigned>(self, 0x24) = 0;
    At<unsigned>(self, 0x28) = 0;
    At<unsigned>(self, 0x2c) = 0;
}

// ------------------------------------------------------------ interpolate ----

// 0x00653530, 0x00653650 (two components); 0x00653570, 0x00653690 (three);
// 0x006535C0, 0x006536E0 (four). Six bodies, three shapes, each in two
// identical copies MSVC did not fold.
//
// The destination is scaled by t first and the second source added at 1-t
// afterwards, by the multiply-add of the matching width. The components of the
// first source are all loaded before the first store, which is what lets the
// original be called with destination and source the same.
void NFS_STDCALL Lerp2_653530(float* dest, const float* from, const float* to,
                              float t) {
    const float y = from[1];
    dest[0] = t * from[0];
    dest[1] = y * t;
    nfs::math::MultiplyAdd2IntoFirst(dest, dest, to, ::nfs::math::CurveOperands::One() - t);
}

void NFS_STDCALL Lerp3_653570(float* dest, const float* from, const float* to,
                              float t) {
    const float y = from[1];
    const float z = from[2];
    dest[0] = t * from[0];
    dest[1] = y * t;
    dest[2] = z * t;
    nfs::math::MultiplyAdd3IntoFirst(dest, dest, to, ::nfs::math::CurveOperands::One() - t);
}

void NFS_STDCALL Lerp4_6535c0(float* dest, const float* from, const float* to,
                              float t) {
    const float y = from[1];
    const float w = from[3];
    const float z = from[2];
    dest[0] = t * from[0];
    dest[1] = y * t;
    dest[2] = z * t;
    dest[3] = w * t;
    nfs::math::MultiplyAdd4Through(dest, dest, to, ::nfs::math::CurveOperands::One() - t);
}

// 0x00654990. Two thirty-two-bit numbers woven into one sixty-four-bit one.
// Each is spread over the doubled width by the usual four masked shifts, and
// the two are then merged by the select idiom `((t ^ a) & m) ^ t`, which takes
// a's bit where the mask is set and t's where it is not.
//
// Transcribed step for step rather than rewritten as an interleave: the last
// stage of the original is not the symmetric one the first four suggest, and
// what it computes is only what it computes.
unsigned long long NFS_STDCALL InterleaveBits_654990(unsigned first,
                                                     unsigned second) {
    unsigned long long a = first;
    a = (a | (a << 16)) & 0x0000ffff0000ffffull;
    a = (a | (a << 8)) & 0x00ff00ff00ff00ffull;
    a = (a | (a << 4)) & 0x0f0f0f0f0f0f0f0full;
    a = (a | (a << 2)) & 0x3333333333333333ull;

    unsigned long long b = second;
    b = (b | (b << 16)) & 0x0000ffff0000ffffull;
    b = (b | (b << 8)) & 0x00ff00ff00ff00ffull;
    b = (b | (b << 4)) & 0x0f0f0f0f0f0f0f0full;
    b = (b | (b << 2)) & 0x3333333333333333ull;

    const unsigned long long spread = b | (b << 1);
    unsigned long long mixed = ((spread ^ a) & 0x2aaaaaaaaaaaaaaaull) ^ spread;
    mixed <<= 1;
    return mixed | (a & 0x5555555555555555ull);
}

// 0x00651FC0. Eight settling springs laid out at a stride of 0x2C from +4.
// The original passes a second argument the callee does not read; ours calls
// the restored function by its own arity.
//
// 0x0046C9D0 is the same eight calls against a different spring -- 0x0046C550,
// which is not a copy of 0x00651B50 but a body of its own -- so the address is
// a parameter and the call goes through it.
template <unsigned SpringAt>
void RunEightSprings(void* record, unsigned /*unused*/) {
    unsigned char* const base = static_cast<unsigned char*>(record);
    const auto Spring = ::nfs::CodeAt<void(void*)>(SpringAt);
    Spring(base + 0x004);
    Spring(base + 0x030);
    Spring(base + 0x05c);
    Spring(base + 0x088);
    Spring(base + 0x0b4);
    Spring(base + 0x0e0);
    Spring(base + 0x10c);
    Spring(base + 0x138);
    // Without the barrier GCC turns the last of the eight into a tail jump and
    // the body ends with no `ret` at all, which `make abi` has nothing to
    // compare against. The original returns normally.
    __asm__ __volatile__("" ::: "memory");
}

// 0x0065D430. A curve reader set up over a stream: two sources, a table, and a
// count three less than what came in. A missing second source substitutes the
// global at 0x009259D0; a missing first source raises the mode from two to
// three. The spline basis is built before the object is handed back.
void* NFS_THISCALL InitCurve_65d430(void* self, void* first, void* second,
                                    void* table, int count) {
    At<unsigned short>(self, 0x1c) = static_cast<unsigned short>(count - 3);
    At<unsigned>(self, 0x00) = 0;
    At<unsigned char>(self, 0x19) = 0;
    At<void*>(self, 0x20) = table;
    #if defined(__x86_64__)
    At<unsigned>(self, 0x04) = static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(first));
#else
    At<void*>(self, 0x04) = first;
#endif
    #if defined(__x86_64__)
    At<unsigned>(self, 0x08) = static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(second));
#else
    At<void*>(self, 0x08) = second;
#endif
    At<void*>(self, ::nfs::math::QuickSplineField(0x28)) = nullptr;
    if (second == nullptr) {
        At<void*>(self, ::nfs::math::QuickSplineField(0x28)) = ::nfs::math::DefaultSplineBasis();
    }
    At<void*>(self, ::nfs::math::QuickSplineField(0x24)) = static_cast<unsigned char*>(table) + 0x10;
    At<unsigned char>(self, 0x1a) = 2;
    if (first == nullptr) {
        At<unsigned char>(self, 0x1a) = 3;
    }
    At<unsigned>(self, 0x14) = 0;
    At<unsigned char>(self, 0x18) = 1;
    At<unsigned short>(self, 0x1e) = 0;
    At<unsigned>(self, 0x0c) = 0;
    At<unsigned>(self, 0x10) = 0;
    nfs::math::BuildSplineBasis();
    return self;
}

}  // namespace nfs::sweep23

#if !defined(__x86_64__)
NFS_BIND_CODE(0x00650e10, nfs::sweep23::InitFromVector_650e10);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x00650e10, nfs::sweep23::InitFromVector_650e10);
#endif
#if !defined(__x86_64__)
NFS_BIND_CODE(0x00651fc0, nfs::sweep23::RunEightSprings<0x00651b50u>);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x00651fc0, nfs::sweep23::RunEightSprings<0x00651b50u>);
#endif
#if !defined(__x86_64__)
NFS_BIND_CODE(0x00653530, nfs::sweep23::Lerp2_653530);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x00653530, nfs::sweep23::Lerp2_653530);
#endif
#if !defined(__x86_64__)
NFS_BIND_CODE(0x00653650, nfs::sweep23::Lerp2_653530);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x00653650, nfs::sweep23::Lerp2_653530);
#endif
#if !defined(__x86_64__)
NFS_BIND_CODE(0x00653570, nfs::sweep23::Lerp3_653570);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x00653570, nfs::sweep23::Lerp3_653570);
#endif
#if !defined(__x86_64__)
NFS_BIND_CODE(0x00653690, nfs::sweep23::Lerp3_653570);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x00653690, nfs::sweep23::Lerp3_653570);
#endif
#if !defined(__x86_64__)
NFS_BIND_CODE(0x006535c0, nfs::sweep23::Lerp4_6535c0);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x006535c0, nfs::sweep23::Lerp4_6535c0);
#endif
#if !defined(__x86_64__)
NFS_BIND_CODE(0x006536e0, nfs::sweep23::Lerp4_6535c0);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x006536e0, nfs::sweep23::Lerp4_6535c0);
#endif
#if !defined(__x86_64__)
NFS_BIND_CODE(0x00654990, nfs::sweep23::InterleaveBits_654990);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x00654990, nfs::sweep23::InterleaveBits_654990);
#endif
#if !defined(__x86_64__)
NFS_BIND_CODE(0x0065d430, nfs::sweep23::InitCurve_65d430);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x0065d430, nfs::sweep23::InitCurve_65d430);
#endif
