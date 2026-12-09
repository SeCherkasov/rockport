#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::math {
void NormalisePlanar(float* result, const float* source);;
using NormalisePlanarFn = void(float* result, const float* source);;
}  // namespace nfs::math

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
}  // namespace nfs::math



// MostParallelEdge, zTrack.obj.

namespace nfs::world {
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

// 0x0045F3C0, `out = in / |in|` on a pair of floats, with 1,0 for a zero
// vector. Both arguments are pointers and the original calls it with the same
// pointer twice; it reads the whole of the source before it writes the first
// field of the answer, so that is safe and is reproduced literally below.
using Normalise2Fn = void(void*, const void*);

}  // namespace

// ---------------------------------------------------------------------------
// 0x00722E90. Of the edges of a closed polyline held by the object, the one
// whose direction is most nearly parallel to the segment given -- sign
// disregarded, because the dot product of the two unit vectors is taken
// absolute. The two ends of the winner are written out through the last two
// arguments, and the answer left in eax is the second of them.
//
// The polyline is a count of points as a SIGNED sixteen-bit word at +0x40 and
// the points themselves, two floats each, from +0x44. Every index is taken
// modulo the count with a signed division, so the last edge closes the ring.
// A count of zero divides by zero exactly as the original does: the loop is
// skipped and the division at the end is still reached.
//
// The edge that IS the segment given is passed over, in either orientation --
// four float equalities each way. All eight are `fucompp` and skip the edge
// only when the values ARE equal, so a coordinate that is a NaN never matches
// and the edge is considered.
//
// Both direction vectors are normalised by 0x0045F3C0, and both calls are
// made with one pointer for both arguments the way the original makes them.
// That is safe there: the callee reads both fields of the source and the
// length before it writes the first field of the answer. It also writes over
// its own second stack slot, which is why the original pushes the pointer
// twice rather than keeping it.
void* NFS_THISCALL MostParallelEdge_722e90(void* self, const void* firstEnd,
                                           const void* secondEnd,
                                           void* outFirst, void* outSecond) {
    float segment[2];
    segment[0] = At<float>(firstEnd, 0x0u) - At<float>(secondEnd, 0x0u);
    segment[1] = At<float>(firstEnd, 0x4u) - At<float>(secondEnd, 0x4u);
    ::nfs::Named<::nfs::math::NormalisePlanarFn>(&::nfs::math::NormalisePlanar)(segment, segment);

    float best = 0.0f;
    int bestEdge = 0;

    for (int edge = 0; edge < At<short>(self, 0x40u); ++edge) {
        const int count = At<short>(self, 0x40u);
        const unsigned char* const points =
            static_cast<const unsigned char*>(self) + 0x44u;

        const void* const from = points + (edge % count) * 8;
        const void* const to = points + ((edge + 1) % count) * 8;

        if (At<float>(from, 0x0u) == At<float>(firstEnd, 0x0u) &&
            At<float>(from, 0x4u) == At<float>(firstEnd, 0x4u) &&
            At<float>(to, 0x0u) == At<float>(secondEnd, 0x0u) &&
            At<float>(to, 0x4u) == At<float>(secondEnd, 0x4u)) {
            continue;
        }
        if (At<float>(from, 0x0u) == At<float>(secondEnd, 0x0u) &&
            At<float>(from, 0x4u) == At<float>(secondEnd, 0x4u) &&
            At<float>(to, 0x0u) == At<float>(firstEnd, 0x0u) &&
            At<float>(to, 0x4u) == At<float>(firstEnd, 0x4u)) {
            continue;
        }

        float along[2];
        along[0] = At<float>(from, 0x0u) - At<float>(to, 0x0u);
        along[1] = At<float>(from, 0x4u) - At<float>(to, 0x4u);
        ::nfs::Named<::nfs::math::NormalisePlanarFn>(&::nfs::math::NormalisePlanar)(along, along);

        float dot = along[1] * segment[1] + along[0] * segment[0];
        if (dot < 0.0f) {
            dot = -dot;
        }
        if (dot > best) {
            best = dot;
            bestEdge = edge;
        }
    }

    {
        const int count = At<short>(self, 0x40u);
        const unsigned char* const points =
            static_cast<const unsigned char*>(self) + 0x44u;

        const void* const from = points + (bestEdge % count) * 8;
        At<float>(outFirst, 0x4u) = At<float>(from, 0x4u);
        At<float>(outFirst, 0x0u) = At<float>(from, 0x0u);

        const void* const to = points + ((bestEdge + 1) % count) * 8;
        At<float>(outSecond, 0x4u) = At<float>(to, 0x4u);
        At<float>(outSecond, 0x0u) = At<float>(to, 0x0u);
    }

    return outSecond;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00722e90, nfs::world::MostParallelEdge_722e90);
NFS_DIAGNOSTIC_CODE(0x00722e90, nfs::world::MostParallelEdge_722e90);
