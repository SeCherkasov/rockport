#include "game/math/geometry/legacy_geometry.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/audio/voices/voice_member_weight_tables.h"
#include "game/audio/device/audio_library_lifecycle.h"
#include "game/audio/voices/audio_voice_lane_storage.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// The geometry of the ninety-one-to-a-hundred-and-sixty-byte band: cross
// products with a named origin, the quaternion product, the two winding tests
// that differ only in which way round they are written, the box growers, and
// the transposed inverse of a rigid transform.
//
// Two of them read a table of bytes and turn it into a float. Those are the
// ones where the rounding matters, so the conversion goes through the x87
// instruction the original uses rather than a cast.

namespace nfs::math {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        reinterpret_cast<const char*>(self) + offset);
}

inline long double Wide(float value) { return value; }

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// fistp, so the current rounding mode decides. A cast would truncate, and the
// table index the caller builds out of this would be one short half the time.
inline int RoundToInt(float value) {
    int result;
    __asm__ volatile("fistpl %0" : "=m"(result) : "t"(value) : "st");
    return result;
}

}  // namespace

// Clearing a flag on every entry of a list that lies inside a sphere. The
// point arrives in one order and the entries hold it in another, with the
// first component negated; that is not a transcription slip, it is what the
// two coordinate systems differ by.
void NFS_THISCALL ClearFlagWithinSphere(void* self, const float* point,
                                        float radius) {
    const float first = point[2];
    const float second = -point[0];
    const float third = point[1];

    for (unsigned index = 0; index < At<unsigned>(self, 0x2bc); ++index) {
        void* const entry = At<void* const*>(self, 0x2c4)[index];
        if (At<short>(entry, 0) != 0xc) {
            continue;
        }
        const float dx = first - At<float>(entry, 0x10);
        const float dy = second - At<float>(entry, 0x14);
        const float dz = third - At<float>(entry, 0x18);
        // `fcompp` кладёт C0 и в «меньше», и в «несравнимы», а `jne` за
        // `test ah,0x1` обходит гашение в обоих случаях: не-число флага не
        // трогает. Написать это через отрицание `<` нельзя — у C++ отрицание
        // «меньше» истинно на NaN, и мы гасили бы там, где оригинал не гасит.
        if (radius * radius >= dx * dx + dy * dy + dz * dz) {
            At<unsigned char>(entry, 0x2) &= 0xfe;
        }
    }
}

// One record of the table at 0x009c21f4 brought up to date: a word field and a
// byte field multiplied together and scaled, then optionally passed through
// one or two byte-valued curves the record points at.
void RefreshRecordLevel(unsigned index) {
    void* const record =
        *reinterpret_cast<char* const*>(NFS_ADDR(::nfs::audio::AudioLibraryVoiceTable())) + index * 0x90;

    float level = static_cast<float>(At<short>(record, 0x42));
    level *= static_cast<float>(At<signed char>(record, 0x2b));
    level *= At<float>(record, 0x38);
    level *= Constant(static_cast<int>(::nfs::audio::VoiceMemberLevelScaleAddress()));
    At<float>(record, 0x48) = level;

    const signed char* const first = At<const signed char*>(record, 0x7c);
    if (first != nullptr) {
        const float shaped =
            static_cast<float>(first[At<unsigned char>(record, 0x6b)]);
        At<float>(record, 0x48) = shaped * level * Constant(NFS_AT_INT(earlySharedFloatOneOver127));
    }

    const signed char* const second = At<const signed char*>(record, 0x74);
    if (second != nullptr) {
        const float scaled = At<float>(record, 0x48) * Constant(NFS_AT_INT(sharedSignedByteMaximum));
        At<float>(record, 0x48) =
            static_cast<float>(second[RoundToInt(scaled)]);
    }

    At<float>(record, 0x48) *= Constant(static_cast<int>(NFS_ADDR(::nfs::audio::AudioVoiceLaneState().levelScale)));
}

// A two-dimensional range grown to hold a point with a margin around it. The
// low corner and the high corner are separate objects, and a NaN in either
// leaves that corner where it was.


// The normal of a triangle given by three points, with the second taken as the
// origin. The fourth component of the result is cleared and nothing else about
// it is touched.


// A box grown to hold a point, the two corners passed separately. The first
// component of the low corner goes back through the register stack and the
// other five as raw dwords, which is the original's own asymmetry and matters
// only for a signalling NaN.


// The inverse of a rigid transform: the rotation transposed and the
// translation carried back through it. The fourth column of the result is left
// alone — whatever the caller had there stays.


// A point inside a triangle, in the plane that drops the middle component.
// There are two of these and they are opposite windings, so the second is not
// the first with the arguments swapped: it is the same three cross products
// with the sign of the answer reversed. A NaN fails both.
bool PointInsideWindingNegative([[maybe_unused]] const float* point,
                                [[maybe_unused]] const void* triangle) {
    // Keep the three wide determinants, per-use reads, status gates and
    // partial AL reply in their original order. The true formals are read-only.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "mov ecx,DWORD PTR [esp+0x8]\n\t"
        "mov edx,DWORD PTR [esp+0x4]\n\t"
        "fld DWORD PTR [edx+0x8]\n\t"
        "fsub DWORD PTR [ecx+0x18]\n\t"
        "fld DWORD PTR [ecx]\n\t"
        "fsub DWORD PTR [ecx+0x10]\n\t"
        "fmulp st(1),st\n\t"
        "fld DWORD PTR [edx]\n\t"
        "fsub DWORD PTR [ecx+0x10]\n\t"
        "fld DWORD PTR [ecx+0x8]\n\t"
        "fsub DWORD PTR [ecx+0x18]\n\t"
        "fmulp st(1),st\n\t"
        "fsubp st(1),st\n\t"
        "fcomp DWORD PTR " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"  // 0x00890968
        "fnstsw ax\n\t"
        "test ah,0x41\n\t"
        "jp L_00762e66_%=\n\t"
        "fld DWORD PTR [ecx+0x10]\n\t"
        "fsub DWORD PTR [ecx+0x20]\n\t"
        "fld DWORD PTR [edx+0x8]\n\t"
        "fsub DWORD PTR [ecx+0x28]\n\t"
        "fmulp st(1),st\n\t"
        "fld DWORD PTR [ecx+0x18]\n\t"
        "fsub DWORD PTR [ecx+0x28]\n\t"
        "fld DWORD PTR [edx]\n\t"
        "fsub DWORD PTR [ecx+0x20]\n\t"
        "fmulp st(1),st\n\t"
        "fsubp st(1),st\n\t"
        "fcomp DWORD PTR " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"  // 0x00890968
        "fnstsw ax\n\t"
        "test ah,0x41\n\t"
        "jp L_00762e66_%=\n\t"
        "fld DWORD PTR [edx+0x8]\n\t"
        "fsub DWORD PTR [ecx+0x8]\n\t"
        "fld DWORD PTR [ecx+0x20]\n\t"
        "fsub DWORD PTR [ecx]\n\t"
        "fmulp st(1),st\n\t"
        "fld DWORD PTR [ecx+0x28]\n\t"
        "fsub DWORD PTR [ecx+0x8]\n\t"
        "fld DWORD PTR [edx]\n\t"
        "fsub DWORD PTR [ecx]\n\t"
        "fmulp st(1),st\n\t"
        "fsubp st(1),st\n\t"
        "fcomp DWORD PTR " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"  // 0x00890968
        "fnstsw ax\n\t"
        "test ah,0x41\n\t"
        "jp L_00762e66_%=\n\t"
        "mov al,0x1\n\t"
        "ret\n\t"
        "L_00762e66_%=:\n\t"
        "xor al,al\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

bool PointInsideWindingPositive([[maybe_unused]] const float* point,
                                [[maybe_unused]] const void* triangle) {
    // Keep the three wide determinants, per-use reads, status gates and
    // partial AL reply in their original order. The true formals are read-only.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "mov ecx,DWORD PTR [esp+0x8]\n\t"
        "mov edx,DWORD PTR [esp+0x4]\n\t"
        "fld DWORD PTR [edx+0x8]\n\t"
        "fsub DWORD PTR [ecx+0x18]\n\t"
        "fld DWORD PTR [ecx]\n\t"
        "fsub DWORD PTR [ecx+0x10]\n\t"
        "fmulp st(1),st\n\t"
        "fld DWORD PTR [edx]\n\t"
        "fsub DWORD PTR [ecx+0x10]\n\t"
        "fld DWORD PTR [ecx+0x8]\n\t"
        "fsub DWORD PTR [ecx+0x18]\n\t"
        "fmulp st(1),st\n\t"
        "fsubp st(1),st\n\t"
        "fcomp DWORD PTR " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"  // 0x00890968
        "fnstsw ax\n\t"
        "test ah,0x1\n\t"
        "jne L_00762ef6_%=\n\t"
        "fld DWORD PTR [ecx+0x10]\n\t"
        "fsub DWORD PTR [ecx+0x20]\n\t"
        "fld DWORD PTR [edx+0x8]\n\t"
        "fsub DWORD PTR [ecx+0x28]\n\t"
        "fmulp st(1),st\n\t"
        "fld DWORD PTR [ecx+0x18]\n\t"
        "fsub DWORD PTR [ecx+0x28]\n\t"
        "fld DWORD PTR [edx]\n\t"
        "fsub DWORD PTR [ecx+0x20]\n\t"
        "fmulp st(1),st\n\t"
        "fsubp st(1),st\n\t"
        "fcomp DWORD PTR " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"  // 0x00890968
        "fnstsw ax\n\t"
        "test ah,0x1\n\t"
        "jne L_00762ef6_%=\n\t"
        "fld DWORD PTR [edx+0x8]\n\t"
        "fsub DWORD PTR [ecx+0x8]\n\t"
        "fld DWORD PTR [ecx+0x20]\n\t"
        "fsub DWORD PTR [ecx]\n\t"
        "fmulp st(1),st\n\t"
        "fld DWORD PTR [ecx+0x28]\n\t"
        "fsub DWORD PTR [ecx+0x8]\n\t"
        "fld DWORD PTR [edx]\n\t"
        "fsub DWORD PTR [ecx]\n\t"
        "fmulp st(1),st\n\t"
        "fsubp st(1),st\n\t"
        "fcomp DWORD PTR " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"  // 0x00890968
        "fnstsw ax\n\t"
        "test ah,0x1\n\t"
        "jne L_00762ef6_%=\n\t"
        "mov al,0x1\n\t"
        "ret\n\t"
        "L_00762ef6_%=:\n\t"
        "xor al,al\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// The quaternion product, with the scalar part last.


// A four-by-four built out of the three rows of another and a translation
// vector kept apart from it. The rows are copied whole, the fourth component
// of each included.
//
// Копируется не всё одинаково: в каждой четвёрке первое и четвёртое слово
// идут через `mov`, а второе и третье — через сопроцессор (`fld`/`fstp` с
// 0x00466a67). Для числа это одно и то же, для сигнального не-числа — нет:
// проход через сопроцессор гасит его в тихое. Поэтому здесь два вида
// присваивания, а не один.


}  // namespace nfs::math

NFS_BIND_CODE(0x005e4850, nfs::math::ClearFlagWithinSphere);
NFS_DIAGNOSTIC_CODE(0x005e4850, nfs::math::ClearFlagWithinSphere);
NFS_BIND_CODE(0x008218a0, nfs::math::RefreshRecordLevel);
NFS_DIAGNOSTIC_CODE(0x008218a0, nfs::math::RefreshRecordLevel);
NFS_BIND_CODE(0x0045f8d0, nfs::math::GrowRange2D);
NFS_DIAGNOSTIC_CODE(0x0045f8d0, nfs::math::GrowRange2D);
NFS_BIND_CODE(0x0049c800, nfs::math::TriangleNormal);
NFS_DIAGNOSTIC_CODE(0x0049c800, nfs::math::TriangleNormal);
NFS_BIND_CODE(0x0045fbd0, nfs::math::GrowBoxCorners);
NFS_DIAGNOSTIC_CODE(0x0045fbd0, nfs::math::GrowBoxCorners);
NFS_BIND_CODE(0x00493670, nfs::math::InvertRigidTransform);
NFS_DIAGNOSTIC_CODE(0x00493670, nfs::math::InvertRigidTransform);
NFS_BIND_CODE(0x00762de0, nfs::math::PointInsideWindingNegative);
NFS_DIAGNOSTIC_CODE(0x00762de0, nfs::math::PointInsideWindingNegative);
NFS_BIND_CODE(0x00762e70, nfs::math::PointInsideWindingPositive);
NFS_DIAGNOSTIC_CODE(0x00762e70, nfs::math::PointInsideWindingPositive);
NFS_BIND_CODE(0x00466a60, nfs::math::ComposeTransform);
NFS_DIAGNOSTIC_CODE(0x00466a60, nfs::math::ComposeTransform);
