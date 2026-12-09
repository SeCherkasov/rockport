#include "game/math/geometry/geometry_kernels.h"
#include "game/containers/linked_list.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::math {
void PublishUnitVector_40feb0(const float* source, float* destination);;
using PublishUnitVector_40feb0Fn = void(const float* source, float* destination);;
}  // namespace nfs::math

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void UMath_ScaleAdd(const float* a, float amount, const float* b, float* result);
}  // namespace nfs::math



namespace nfs::math {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

// Four words at a time, written out rather than looped: at -O3 a loop would
// come back as a call to memcpy, and the original makes no call there.
inline void CopyFour(void* to, const void* from) {
    const unsigned* const source = static_cast<const unsigned*>(from);
    unsigned* const target = static_cast<unsigned*>(to);
    target[0] = source[0];
    target[1] = source[1];
    target[2] = source[2];
    target[3] = source[3];
}

// The object holds six four-word vectors in a row, then the split flag, then
// the list it walks.
constexpr unsigned kHereAt = 0x00u;
constexpr unsigned kFromAt = 0x10u;
constexpr unsigned kToAt = 0x20u;
constexpr unsigned kFarAt = 0x30u;
constexpr unsigned kExtraOneAt = 0x40u;
constexpr unsigned kExtraTwoAt = 0x50u;
constexpr unsigned kSplitAt = 0x60u;
constexpr unsigned kNodesAt = 0x64u;
constexpr unsigned kEndAt = 0x68u;
constexpr unsigned kCountAt = 0x6cu;

// The fourth word of the first four vectors is cleared on the way out.
constexpr unsigned kFourthWord = 0x0cu;

constexpr float kBack = -1.0f;  // 0x00890DA8

}  // namespace

// 0x0040FEB0 -- bring a three-vector to unit length. Cdecl, bare `ret`, and
// the original calls it with one and the same pointer for both arguments.
using NormalizeFn = void(float* out, const float* in);

// 0x005D4170 -- walk the node list for the one that carries the given point,
// and answer it through the pointer handed in. Cdecl, bare `ret`. It never
// reads that first argument, only writes through it.
using FindNodeFn = void* (void** found, void* nodes, const float* point);

// 0x00486960 -- lay the far vector out from the near one. Cdecl, bare `ret`.
using BridgeFn = void(const float* direction, float reach, const float* point,
                      float* out);

// ---------------------------------------------------------------------------
// 0x005D42A0 -- set up one segment: where it starts, where it ends, and the
// two points a length of reach away along each end's direction.
//
// Both direction vectors are brought to unit length first, but only when they
// are not all zero -- and each of the two calls hands the same pointer in
// twice, so the normalisation is in place. That is the original's own doing
// and it is kept: 0x0040FEB0 reads all three components before it writes any.
//
// The reach is the distance between the two points, times the scale. Which of
// two shapes the object takes then depends on the count at +0x6C.
//
// With one node or none, the object is the straight case: the near point as it
// stands, the near point pushed forward along its direction by the reach, the
// far point pushed *back* along its direction by the same, and the far point
// as it stands. The list header is reset, because the walk has nothing to walk.
//
// With more, the list is walked for the node carrying the near point. Landing
// on the end marker means there is nothing to do at all. Landing on the list's
// first node keeps the near point where it is and pushes only backward from
// it; landing anywhere else shifts the previous near point down into the first
// vector and takes the new one. Either way the far vector comes from the node
// the walk found -- its own second vector -- unless that node is the end
// marker, in which case it is laid out from the far point the same way the
// straight case does it.
//
// The fourth word of each of the first four vectors is cleared last, and the
// two spare vectors are taken only when both of them are given.
//
// thiscall, seven arguments, `ret 0x1C`. Nothing in the image reaches it
// directly and it leaves nothing of its own in eax.
// ---------------------------------------------------------------------------

void NFS_THISCALL PlaceSegment_5d42a0(void* self, float* from, float* fromWay,
                                      float* to, float* toWay,
                                      const float* extraOne,
                                      const float* extraTwo, float scale) {
    if (fromWay[0] != 0.0f || fromWay[1] != 0.0f || fromWay[2] != 0.0f) {
        ::nfs::Named<::nfs::math::PublishUnitVector_40feb0Fn>(&::nfs::math::PublishUnitVector_40feb0)(fromWay, fromWay);
    }
    if (toWay[0] != 0.0f || toWay[1] != 0.0f || toWay[2] != 0.0f) {
        ::nfs::Named<::nfs::math::PublishUnitVector_40feb0Fn>(&::nfs::math::PublishUnitVector_40feb0)(toWay, toWay);
    }

    const float reach = geometry::SegmentReach(from,to,scale);

    if (At<unsigned>(self, kCountAt) > 1u) {
        At<unsigned>(self, kSplitAt) = 1u;

        // The original hands 0x005D4170 the address of its own first argument
        // slot and reads the answer back out of it; the slot still holds the
        // near point going in, and the called function never looks at it.
        void* found = from;
        ::nfs::CodeAt<FindNodeFn>(0x005d4170u)(
            &found, static_cast<unsigned char*>(self) + kNodesAt, to);

        void* const end = At<void*>(self, kEndAt);
        if (found == end) {
            return;
        }

        void* node;
        bool laidOut = false;
        if (found == *static_cast<void**>(end)) {
            geometry::ScaleAddThree(fromWay,-reach,from,&At<float>(self,kHereAt));
            CopyFour(static_cast<unsigned char*>(self) + kFromAt, from);
            CopyFour(static_cast<unsigned char*>(self) + kToAt, to);
            node = *static_cast<void**>(found);
        } else {
            CopyFour(static_cast<unsigned char*>(self) + kHereAt,
                     static_cast<unsigned char*>(self) + kFromAt);
            CopyFour(static_cast<unsigned char*>(self) + kFromAt, from);
            CopyFour(static_cast<unsigned char*>(self) + kToAt, to);
            node = *static_cast<void**>(found);
            laidOut = (node == end);
        }

        if (laidOut) {
            ::nfs::Named<BridgeFn>(&::nfs::math::UMath_ScaleAdd)(
                toWay, reach, to,
                &At<float>(self, kFarAt));
        } else {
            CopyFour(static_cast<unsigned char*>(self) + kFarAt,
                     static_cast<unsigned char*>(node) + 8);
        }
    } else {
        At<unsigned>(self, kSplitAt) = 0u;

        CopyFour(static_cast<unsigned char*>(self) + kHereAt, from);
        geometry::ScaleAddThree(fromWay,reach,from,&At<float>(self,kFromAt));
        geometry::ScaleAddThree(toWay,-reach,to,&At<float>(self,kToAt));

        CopyFour(static_cast<unsigned char*>(self) + kFarAt, to);
        reinterpret_cast<::nfs::containers::NodeList*>(
            reinterpret_cast<unsigned>(self) + kNodesAt)->ClearFast16Nodes();
    }

    At<unsigned>(self, kHereAt + kFourthWord) = 0u;
    At<unsigned>(self, kFromAt + kFourthWord) = 0u;
    At<unsigned>(self, kToAt + kFourthWord) = 0u;
    At<unsigned>(self, kFarAt + kFourthWord) = 0u;

    if (extraOne == nullptr || extraTwo == nullptr) {
        return;
    }
    CopyFour(static_cast<unsigned char*>(self) + kExtraOneAt, extraOne);
    CopyFour(static_cast<unsigned char*>(self) + kExtraTwoAt, extraTwo);
}

}  // namespace nfs::math

NFS_BIND_CODE(0x005d42a0, nfs::math::PlaceSegment_5d42a0);
NFS_DIAGNOSTIC_CODE(0x005d42a0, nfs::math::PlaceSegment_5d42a0);
