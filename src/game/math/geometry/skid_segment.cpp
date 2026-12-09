#if defined(__i386__)
#include "game/world/effects/skid_set_definition.h"
#include "game/math/geometry/skidsegment.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"
#endif
#include "game/math/geometry/skidsegment.h"
#if defined(__x86_64__)
#include <xmmintrin.h>
#endif

namespace nfs::math {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(self) + offset);
}

float LoadedFloat(float value) {
#if defined(__x86_64__)
    // FLD quieted an sNaN before the original float publication.
    volatile double loaded=value;
    return static_cast<float>(loaded);
#else
    return value;
#endif
}



// 0x007C4B80 in the original -- the CRT's _ftol, st(0) truncated toward zero
// into edx:eax. Its convention has no C spelling (the argument arrives on the
// x87 stack), so it is not called by name even though it is ours; the cast
// through long long makes GCC emit the same sixty-four-bit fistp under a
// round-toward-zero control word, and every caller here reads only eax.
int TruncateToInt(float value) {
#if defined(__x86_64__)
    return static_cast<int>(_mm_cvttss_si64(_mm_set_ss(value)));
#else
    return static_cast<int>(static_cast<long long>(value));
#endif
}

}  // namespace

// 0x00721FC0. A position and three angles packed into the object: the first
// word of the source copied over as a raw dword and the two after it as
// floats, each angle scaled by 64 and truncated into one byte. The original
// has both floats on the x87 stack and the third read pending before it
// stores anything, so the reads are all written out first here too.
__attribute__((force_align_arg_pointer))
void NFS_MATH_THISCALL SkidSegment::StorePointAndOffset(SkidSegment* self, const void* source,
                                             const float* angles) {
    auto* const skid_segment = static_cast<::nfs::math::SkidSegment*>(self);
    const float scale = 64.0f;
    const int firstAngle = TruncateToInt(angles[0] * scale);
    const int secondAngle = TruncateToInt(angles[1] * scale);
    const int thirdAngle = TruncateToInt(angles[2] * scale);
    const unsigned raw = At<unsigned>(source, 0x0);
    const float second = LoadedFloat(At<float>(source, 0x4));
    const float third = LoadedFloat(At<float>(source, 0x8));

    skid_segment->field_0 = raw;
    skid_segment->field_4 = second;
    skid_segment->field_8 = third;
    At<unsigned char>(self, 0xc) = static_cast<unsigned char>(firstAngle);
    At<unsigned char>(self, 0xd) = static_cast<unsigned char>(secondAngle);
    At<unsigned char>(self, 0xe) = static_cast<unsigned char>(thirdAngle);
}

// A word copied whole, two floats copied as floats, and three signed bytes
// opened out at a sixty-fourth each. The second destination is optional; the
// three bytes are converted whether it is there or not.
__attribute__((force_align_arg_pointer))
void NFS_MATH_THISCALL SkidSegment::ReadPointAndOffset(const SkidSegment* self, void* point,
                                            float* scaled) {
    auto* const skid_segment = static_cast<const SkidSegment*>(self);
    const float first = LoadedFloat(skid_segment->field_4);
    const float second = LoadedFloat(skid_segment->field_8);
    const float x =
        static_cast<float>(At<signed char>(self, 0x0c)) * (1.0f / 64.0f);
    const float y =
        static_cast<float>(At<signed char>(self, 0x0d)) * (1.0f / 64.0f);
    const float z =
        static_cast<float>(At<signed char>(self, 0x0e)) * (1.0f / 64.0f);

    At<unsigned>(point, 0x00) = skid_segment->field_0;
    At<float>(point, 0x04) = first;
    At<float>(point, 0x08) = second;

    if (scaled != nullptr) {
        scaled[0] = x;
        scaled[1] = y;
        scaled[2] = z;
    }
}

// The two corners of a box kept as a centre in floats and a half-extent in
// three signed bytes, unpacked into the pair of corners the caller wants.
__attribute__((force_align_arg_pointer))
void NFS_MATH_THISCALL SkidSegment::BuildCorners(const SkidSegment* self, float* high,
                                      float* low) {
    const float centreX = At<float>(self, 0x0);
    const float centreY = At<float>(self, 0x4);
    const float centreZ = At<float>(self, 0x8);
    const float scale = (1.0f / 64.0f);
    const float extentX = static_cast<float>(At<signed char>(self, 0xc)) * scale;
    const float extentY = static_cast<float>(At<signed char>(self, 0xd)) * scale;
    const float extentZ = static_cast<float>(At<signed char>(self, 0xe)) * scale;

    high[0] = centreX + extentX;
    high[1] = centreY + extentY;
    high[2] = centreZ + extentZ;
    low[0] = centreX - extentX;
    low[1] = centreY - extentY;
    low[2] = centreZ - extentZ;
}

}  // namespace nfs::math

#if defined(__i386__)
NFS_BIND_CODE(0x00721fc0, nfs::math::SkidSegment::StorePointAndOffset);
NFS_DIAGNOSTIC_CODE(0x00721fc0, nfs::math::SkidSegment::StorePointAndOffset);
NFS_BIND_CODE(0x00722030, nfs::math::SkidSegment::ReadPointAndOffset);
NFS_DIAGNOSTIC_CODE(0x00722030, nfs::math::SkidSegment::ReadPointAndOffset);
NFS_BIND_CODE(0x007220b0, nfs::math::SkidSegment::BuildCorners);
NFS_DIAGNOSTIC_CODE(0x007220b0, nfs::math::SkidSegment::BuildCorners);

#endif
