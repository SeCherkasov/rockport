#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/world/roads/road_network.h"
#include "game/world/roads/road_profile_storage.h"
#include "game/world/roads/road_network_publication.h"
#include "game/world/roads/road_connections.h"
#include "game/world/roads/wroadnav.h"
#include "game/race/events/route_runtime.h"
#include "game/math/scalar/fixed_point16_scale.h"
#include "game/race/original_data/objects.h"
#include "game/world/roads/path_finder_publication.h"
#include "core/field.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "core/opaque.h"

namespace nfs::sweep04 {
void NFS_THISCALL RemoveByKey_76d320(void* self, unsigned key);
}  // namespace nfs::sweep04

namespace nfs::world {

namespace getpathdistanceremaining_detail {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// ---------------------------------------------------------------------------
// 0x007661D0 -- how much of a route is still ahead, in whatever unit the two
// scale factors below carry.
//
// The route is an array of section identifiers, sixteen bits each, at +0x2E4
// with its count at +0x2E0, and the body walks it from the front. The fields
// of `this` it reads:
//
//     +0x78   a state; nothing is measured unless it is three
//     +0x8E   the section the route is being measured from, a signed word
//     +0x90   how far into that section to start, subtracted from its length
//     +0x2DA  the section the route is measured to
//     +0x2DC  how far into THAT section to stop, used in place of a whole one
//     +0x2E0  the number of identifiers
//     +0x2E4  the identifiers
//
// Nothing is added until the walk reaches the section at +0x8E: the flag that
// says so is set there and never cleared, so every section after it counts
// whole. Reaching the section at +0x2DA ends the walk after that section has
// been counted, and it is counted as +0x2DC rather than as a whole one. A
// route whose start never appears therefore measures zero, and so does one
// that ends before the start.
//
// A section's own length is the word at +0x04 of its twenty-two byte record in
// the table at 0x009B38C0, scaled by the factor at 0x009B3A14. The high bit of
// the byte at +0x0A asks for a second scale: the word at the front of the
// eight-byte record that +0x06 selects out of the table at 0x009B38C8, shifted
// up eight places and divided by 65536 -- that is, that word over 256. Both
// tables and the factor are in .data and are read where the original reads
// them.
//
// The subtraction of +0x90 is clamped at zero, and the clamp is written as the
// original's: a value that is not a number survives it, because the original
// compares zero against the value and jumps away from the clamp when the pair
// is unordered.
//
// MSVC unrolled the walk four ways and kept the flag in cl for the unrolled
// part and in a stack byte for the tail, seeding the second from the first.
// The two halves do the same thing to the same fields and are written here as
// the one loop they came from.
//
// `ret` with no operand, `this` in ecx, and the answer stays on the register
// stack: thiscall returning a float. Both callers -- 0x004156F0 and
// 0x005FE840 -- take it from there.
//
// The running total is wide and has to be named so. The original never stores
// it: it is grown by `faddp st(1),st` at 0x00766506 and 0x00766603 and left on
// the register stack all the way to `ret` at 0x0076662C, so every section is
// added at the full width of the coprocessor. Written `float`, the total is
// rounded once per section and the route comes out a little short of the one
// the original measures. The two early exits are narrow in the original too --
// they answer the zero loaded from 0x00890968 -- and stay narrow here.
}  // namespace getpathdistanceremaining_detail

// 0x007661D0: preserved physical contract is in road_nav_entries.cpp.
math::Calculation WRoadNav::GetPathDistanceRemaining() {
    class Source final:public race::RouteRoads {
        unsigned char* Segment(int row) {
            return reinterpret_cast<unsigned char*>(PublishedRoadNetwork().segments)+row*0x16;
        }
        unsigned short& Half(int road,unsigned offset) {
            return *reinterpret_cast<unsigned short*>(reinterpret_cast<unsigned char*>(PublishedRoadNetwork().roads)+road*8+offset);
        }
    public:
        unsigned short SegmentFlags(int row) override { return getpathdistanceremaining_detail::At<unsigned short>(Segment(row),10); }
        void SetSegmentFlags(int row,unsigned short f) override { getpathdistanceremaining_detail::At<unsigned short>(Segment(row),10)=f; }
        short RoadKey(unsigned short row) override { return getpathdistanceremaining_detail::At<short>(Segment(row),6); }
        unsigned short SegmentLength(int row) override { return getpathdistanceremaining_detail::At<unsigned short>(Segment(row),4); }
        unsigned short RoadWeight(short road) override { return Half(road,2); }
        unsigned short RoadScale(short road) override { return Half(road,0); }
        void SetRoadScale(short road,unsigned short scale) override { Half(road,0)=scale; }
        float SegmentScale() override { return *reinterpret_cast<const float*>(NFS_AT(data_008F5B50)); }
        float WeightScale() override { return *reinterpret_cast<const float*>(NFS_AT(data_008F5B30)); }
        float PathLengthScale() override { return *reinterpret_cast<const float*>(NFS_AT(roadSegmentLengthScale)); }
        float FixedPointScale() override { return math::FixedPoint16Scale(); }
    } source;
    return race::RemainingRouteDistance({navigationMode,pathSegments,field_2e0,
        segmentIndex,segmentProgress,field_2da,field_2dc,
        &segmentIndex,&segmentProgress,&field_2dc},source);
}

namespace getshortcutnumber_detail {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(self) +
                                       offset);
}

// 0x0076FDE0. The byte at +4 of the slot the object's current record points at,
// or 0xFF when there is none.
//
// The record is picked out of the sixteen-plus-six-byte table by the signed
// halfword at +0x8E. When bit 0 of its byte at +0xA is clear the record itself
// is the answer's source. When it is set the record is a junction: its two
// halfwords name two entries in the other table, and the byte at +0x8C says
// which of the two to try first. If that side comes back empty, or comes back
// with the top bit of +0xA clear, the other side is tried -- and the answer of
// that second try is taken as it comes, with no third attempt.
//
// The two ways of reaching 0x0076FE61 are why the candidate is a variable here
// rather than the result of an expression: falling in from the non-junction
// case leaves the record itself in eax, and every test below applies to both.
}  // namespace getshortcutnumber_detail

// 0x0076FDE0: preserved physical contract is in road_nav_entries.cpp.
unsigned char WRoadNav::GetShortcutNumber() {
    using namespace getshortcutnumber_detail;
    if (this->field_50 == 0u) {
        return 0xffu;
    }

    const int index = this->segmentIndex;
    unsigned char* const records = reinterpret_cast<unsigned char*>(::nfs::world::PublishedRoadNetwork().segments);
    unsigned char* candidate = records + index * 0x16;

    if ((candidate[0xa] & 1u) != 0u) {
        unsigned char* const entries = reinterpret_cast<unsigned char*>(::nfs::world::PublishedRoadNetwork().nodes);
        void* sides[2];
        sides[0] = entries + At<unsigned short>(candidate, 0) * 0x20u;
        sides[1] = entries + At<unsigned short>(candidate, 2) * 0x20u;

        int side = static_cast<signed char>(this->segmentEnd);
        candidate = reinterpret_cast<unsigned char*>(
            RoadNetwork::FindAttachedDirectionalSegment(
                reinterpret_cast<const RoadJunction*>(sides[side]),
                static_cast<unsigned short>(index)));
        if (candidate == nullptr || ((candidate[0xa] >> 7) & 1u) == 0u) {
            side ^= 1;
            candidate = reinterpret_cast<unsigned char*>(
                RoadNetwork::FindAttachedDirectionalSegment(
                    reinterpret_cast<const RoadJunction*>(sides[side]),
                    static_cast<unsigned short>(index)));
        }
    }

    if (candidate == nullptr) {
        return 0xffu;
    }
    if (((candidate[0xa] >> 7) & 1u) == 0u) {
        return 0xffu;
    }
    const int slot = At<short>(candidate, 6);
    if (slot == -1) {
        return 0xffu;
    }
    return reinterpret_cast<unsigned char*>(::nfs::world::PublishedRoadNetwork().roads)[slot * 8 + 4];
}

namespace cancelpathfinding_detail {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<unsigned char*>(self) + offset);
}

// ---------------------------------------------------------------------------
// One class's construction/destruction, plus small unrelated helpers.
// ---------------------------------------------------------------------------

// 0x00770060. If the global registry at 0x009B38FC is live, unlinks `self`
// from it (RemoveByKey_76d320, already ours). Then, independent of that,
// downgrades a state field from 3 to 2.
}  // namespace cancelpathfinding_detail

// 0x00770060: preserved physical contract is in road_nav_entries.cpp.
void WRoadNav::CancelPathFinding() {
    using namespace cancelpathfinding_detail;
    auto* const registry = kPublishedPathFinder.Ref();
    if (registry != nullptr) {
        sweep04::RemoveByKey_76d320(registry, reinterpret_cast<unsigned>(this));
    }
    if (navigationMode == 3) {
        navigationMode = 2;
    }
}

namespace getoccludedposition_detail {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) + offset);
}

// 0x004106D0. One of two subobjects is answered: the far one at +0x164 when the
// byte at +0x55 stands and either word behind it does, the near one at +0x98
// otherwise.
}  // namespace getoccludedposition_detail

// 0x004106D0: preserved physical contract is in road_nav_entries.cpp.
void* WRoadNav::GetOccludedPosition() {
    using namespace getoccludedposition_detail;
    if (this->trailEnabled != 0 &&
        (static_cast<unsigned>(this->occlusionSide[0]) != 0 || static_cast<unsigned>(this->occlusionSide[1]) != 0)) {
        return occludedPosition;
    }
    return position;
}

}  // namespace nfs::world
