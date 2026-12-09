#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/ai/navigation/wroadsegment.h"
#include "game/world/roads/road_profile_storage.h"
#include "game/world/roads/road_network_publication.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/world/roads/wroadnav.h"
#include "game/world/roads/roadspline.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"
#include "core/hook.h"
#include "game/math/legacy/linepoint.h"
#include "game/ai/navigation/path_spot.h"

namespace nfs::world {
namespace {
using RawWord = unsigned __attribute__((may_alias));
unsigned ReadWord(const float& value) { return *reinterpret_cast<const volatile RawWord*>(&value); }
void WriteWord(float& value, unsigned word) { *reinterpret_cast<volatile RawWord*>(&value) = word; }
}
}

// WRoadNav's snap of a lateral offset to a lane the navigator may drive in:
// the road profile of the segment's end, the nearest selectable lane on
// either side of the centre line, and the offset clamped into the run of
// neighbouring lanes of the same kind.

namespace nfs::world {
namespace {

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

inline long double Wide(float value) { return value; }

// One lane word of the profile: bits 0..3 the kind, 4..17 the width and
// 18..31 the centre, both signed and scaled by the float at 0x009B3A68.
inline int LaneWord(unsigned profile, int lane) {
    return *reinterpret_cast<const int*>(profile + 4 + lane * 4);
}

inline int LaneCentre(int word) { return word >> 18; }

inline int LaneWidth(int word) {
    return static_cast<int>(static_cast<unsigned>(word) << 14) >> 18;
}

inline bool LaneAllowed(int word, unsigned mask) {
    return ((1u << (word & 0xf)) & mask) != 0;
}

}  // namespace

// 0x0076E340, 1357 bytes. Snaps `offset` (a float passed as its word) to a
// selectable lane of the profile at the segment's `end` byte: the profile
// comes from the node the segment names at +2*end (default 0x009B3830),
// lanes allowed by the type at +0x80 (masks 0x008B5AC0, runs 0x008B5AA0).
// The best distance and its lane centre live on the x87 stack through both
// searches (0x0076E3DB..0x0076E611), always float-exact; the last path
// (0x0076E63D..) answers `w + c` wide. Thiscall (offset, segment, end
// byte), ret 0xC, answer in st(0).
long double WRoadNav::SnapForSegment(unsigned offsetWord, int segment, int end) {
    const float offset = __builtin_bit_cast(float, offsetWord);
    
    const int type = this->laneType;
    const bool side = type == 3 || type == 4;
    const signed char direction = static_cast<signed char>(end);
    const bool isTwo = type == 2;
    const bool isSix = type == 6;
    const bool isZero = type == 0;

    // 0x0076E369..0x0076E3C5: the profile.
    const unsigned record = ::nfs::world::PublishedRoadNetwork().segments +
                            static_cast<unsigned>(segment) * 0x16;
    const unsigned node =
        static_cast<unsigned>(*reinterpret_cast<const unsigned short*>(
            record + static_cast<int>(direction) * 2))
            * 0x20 +
        ::nfs::world::PublishedRoadNetwork().nodes;
    unsigned profile = NFS_AT(defaultRoadLaneProfile);
    if (node != 0) {
        const short index = *reinterpret_cast<const short*>(node + 0xe);
        if (index >= 0) {
            profile = ::nfs::world::PublishedRoadNetwork().profiles +
                      static_cast<unsigned>(static_cast<int>(index)) * 0x40;
        }
    }
    unsigned flags = *reinterpret_cast<const unsigned short*>(record + 0xa);
    if (direction != 0) {
        flags >>= 9;
    } else {
        flags >>= 10;
    }
    const bool bit = (flags & 1) != 0;
    const unsigned char* const counts =
        reinterpret_cast<const unsigned char*>(profile);

    float best = Constant(NFS_AT(sharedMillisecondsPerSecond));
    float bestAt = Constant(NFS_AT(sharedFloatZero));
    int chosen = -1;
    bool foundAhead = false;
    bool foundBehind = false;
    const unsigned* const masks =
        ::nfs::OpaqueAt<const unsigned>(NFS_AT(roadLaneTypeMasks));

    // 0x0076E3DB..0x0076E4EB: the lanes on the first side.
    const bool positive = direction > 0;
    const bool flipFirst = positive != bit;
    int count = counts[1];
    if (flipFirst) {
        count = counts[0] - counts[1];
    }
    if (count > 0) {
        const unsigned mask = masks[type];
        int up = counts[1];
        int down = counts[1] - 1;
        do {
            int lane;
            if (flipFirst) {
                lane = up;
                if (!(up < counts[0])) {
                    lane = counts[0] - 1;
                }
            } else {
                lane = down;
                if (down < 0) {
                    lane = 0;
                }
            }
            const int word = LaneWord(profile, lane);
            if (LaneAllowed(word, mask)) {
                const long double centre = static_cast<long double>(
                    LaneCentre(word)) * NFS_OBJ(roadLaneProfileScale);
                volatile float at = centre;
                volatile float distance = centre - offset;
                const long double low = -Wide(best);
                const long double kept =
                    Wide(distance) > low ? Wide(distance) : low;
                const long double clamped =
                    Wide(best) < kept ? Wide(best) : kept;
                if (Wide(distance) == clamped) {
                    chosen = lane;
                    foundAhead = true;
                    bestAt = at;
                    best = __builtin_fabsf(distance);
                }
            }
            ++up;
            --down;
        } while (--count != 0);
    }

    // 0x0076E501..0x0076E542: the other side, unless a plain lane won.
    const bool flipSecond = !positive != bit;
    count = counts[1];
    if (flipSecond) {
        count = counts[0] - counts[1];
    }
    if (!side && !isSix && !isZero && !isTwo && foundAhead) {
        return bestAt;
    }

    // 0x0076E548..0x0076E611: the lanes on the second side, negated.
    if (count > 0) {
        const unsigned mask = masks[type];
        int up = counts[1];
        int down = counts[1] - 1;
        do {
            int lane;
            if (flipSecond) {
                lane = up;
                if (!(up < counts[0])) {
                    lane = counts[0] - 1;
                }
            } else {
                lane = down;
                if (down < 0) {
                    lane = 0;
                }
            }
            const int word = LaneWord(profile, lane);
            if (LaneAllowed(word, mask)) {
                const long double centre = -(static_cast<long double>(
                    LaneCentre(word)) * NFS_OBJ(roadLaneProfileScale));
                volatile float at = centre;
                volatile float distance = centre - offset;
                const long double low = -Wide(best);
                const long double kept =
                    Wide(distance) > low ? Wide(distance) : low;
                const long double clamped =
                    Wide(best) < kept ? Wide(best) : kept;
                if (Wide(distance) == clamped) {
                    chosen = lane;
                    foundBehind = true;
                    bestAt = at;
                    best = __builtin_fabsf(distance);
                }
            }
            ++up;
            --down;
        } while (--count != 0);
    }

    // 0x0076E61F..0x0076E637
    if (!side && !isZero) {
        return bestAt;
    }
    if (chosen < 0) {
        return bestAt;
    }

    // 0x0076E63D..0x0076E6B2: the offset inside the chosen lane, clamped
    // to its half width.
    const int word = LaneWord(profile, chosen);
    long double centre = static_cast<long double>(LaneCentre(word)) *
                         NFS_OBJ(roadLaneProfileScale);
    if (foundBehind) {
        centre = -centre;
    }
    const long double width = static_cast<long double>(LaneWidth(word)) *
                              NFS_OBJ(roadLaneProfileScale);
    volatile float shifted = Wide(offset) - centre;
    volatile float half = Wide(Constant(NFS_AT(sharedGeneralHalf))) * width;
    const long double low = width * Constant(NFS_AT(sharedFloatNegativeHalf));
    const long double kept = Wide(shifted) > low ? Wide(shifted) : low;
    const long double inside = Wide(half) < kept ? Wide(half) : kept;

    // 0x0076E6B6..0x0076E70B: the run of like lanes towards the centre.
    int start = chosen;
    if (flipSecond) {
        start = counts[0] - chosen - 1;
    }
    int lo = start;
    if (lo > 0) {
        const unsigned runs =
            ::nfs::OpaqueAt<const unsigned>(NFS_AT(rdata_008B5AA0))[type];
        int j = lo - 1;
        do {
            const int lane = flipSecond ? counts[0] - j - 1 : j;
            if (!LaneAllowed(LaneWord(profile, lane), runs)) {
                break;
            }
            --lo;
            --j;
        } while (lo > 0);
    }

    // 0x0076E70F..0x0076E765: and away from it.
    const int total = counts[0];
    int hi = start;
    if (hi < total - 1) {
        const unsigned runs =
            ::nfs::OpaqueAt<const unsigned>(NFS_AT(rdata_008B5AA0))[type];
        do {
            const int lane = flipSecond ? total - hi - 2 : hi + 1;
            if (!LaneAllowed(LaneWord(profile, lane), runs)) {
                break;
            }
            ++hi;
        } while (hi < total - 1);
    }

    // 0x0076E767..0x0076E84F: the outer edges of the run.
    const int split = flipSecond ? total - counts[1] : counts[1];
    const int hiLane = flipSecond ? total - hi - 1 : hi;
    long double outer = static_cast<long double>(
        LaneCentre(LaneWord(profile, hiLane))) *
                        NFS_OBJ(roadLaneProfileScale);
    if (hi < split) {
        outer = -outer;
    }
    outer = outer + static_cast<long double>(
                        LaneWidth(LaneWord(profile, hiLane))) *
                        NFS_OBJ(roadLaneProfileScale) *
                        Constant(NFS_AT(sharedGeneralHalf));
    const int loLane = flipSecond ? total - lo - 1 : lo;
    long double inner = static_cast<long double>(
        LaneCentre(LaneWord(profile, loLane))) *
                        NFS_OBJ(roadLaneProfileScale);
    if (lo < split) {
        inner = -inner;
    }
    const long double margin =
        Wide(this->field_88) + Constant(NFS_AT(rdata_008B5A78));
    volatile float upper = outer - margin;
    volatile float lower =
        inner -
        static_cast<long double>(LaneWidth(LaneWord(profile, loLane))) *
            NFS_OBJ(roadLaneProfileScale) * Constant(NFS_AT(sharedGeneralHalf)) +
        margin;

    // 0x0076E851..0x0076E88A
    long double answer = centre + inside;
    if (!(answer > Wide(lower))) {
        answer = lower;
    }
    if (Wide(upper) < answer) {
        return upper;
    }
    return answer;
}

}  // namespace nfs::world


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.


// Seat the object on a link of the road graph, one function at 0x00777D30.
//
// The tables are the ones seatworldpoint.cpp already names, with the same
// strides: 0x009B38C0 the links, stride 0x16, and 0x009B38BC the nodes, stride
// 0x20. The link index is the signed word at `this[0x8E]`, which this function
// is the one that writes.
//
// `mov esi,ecx` at 0x00777D41 with nothing having written ecx before it, and
// `ret 0x14` at the end, so it is thiscall over five stack arguments. The five
// are read at [esp+0x4] as a word, at [esp+0x20], [esp+0x24], [esp+0x28] and
// [esp+0x2c] once the frame stands (esp is the entry value less 0x18 there:
// `sub esp,0xc` and three pushes). The fourth is dereferenced as three floats
// at 0x00777D75, the third goes on to 0x00777770 which takes a point, and the
// fifth is compared as a byte.
//
// What it does: ask 0x0076DDA0 for the link's own direction, decide which way
// round the object sits on it, publish that direction (or its opposite) at
// +0xBC, the position along the link at +0x90, and the two node positions at
// +0xC8 and +0xD4 -- swapped between the two branches, which is the whole point
// of the fork -- and then run the five refreshers over the link.
//
// Which way round is decided twice over. When `this[0x51]` is nought it is the
// sign of the dot product of the link direction with the caller's reference:
// `fcomp` against nought under mask 0x5 with `jp` at 0x00777D94 leaves only
// "below" on the far side, so the answer is a plain `dot < 0` and a NaN counts
// as not reversed -- exactly what C++ gives. When `this[0x51]` is set the sign
// comes from the link's own flag byte instead, bit 2 of record[0x0A], read
// through `shr al,2; not al; and al,1`: reversed when the bit is clear.
//
// The absolute value at 0x00777DF9 is the same mask 0x5 with `jp`, this time
// skipping an `fchs`, so it too negates only what is strictly below nought and
// leaves a NaN alone. It is written out rather than called: the original spends
// no call on it, and `make calls` counts the ones we invent.
//
// The `mov ecx,DWORD PTR ds:0x9b38b4` at 0x00777D43 is dead -- nothing reads
// ecx before 0x00777E08 overwrites it -- and is not reproduced.
//
// 0x0076DDA0 is stdcall over the link and an out buffer, returning that buffer
// in EAX. 0x0076F4A0 is thiscall over the link, a float and a byte -- the
// float is what 0x0076F592 reads out of that slot. Both zeroes the
// original pushes for it are plain zero words either way.

namespace nfs::world {
namespace seat_detail {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) +
                                       offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

inline long double Wide(float value) { return value; }

// 0x0076DDA0 returns out in EAX; 0x0076F4A0 refreshes the link.

// 0x0076F140, 0x00765C30, 0x007753E0, 0x00777770 and 0x0076EC70, all ours.

// The node at a link's endpoint word: index by 0x20 into 0x009B38BC.
inline const void* NodeAt(const void* link, unsigned wordOffset) {
    return reinterpret_cast<unsigned char*>(::nfs::world::PublishedRoadNetwork().nodes) +
           At<unsigned short>(link, wordOffset) * 0x20u;
}

inline void CopyTriple(float* destination, const void* node) {
    ::nfs::CopyWords(destination, node, 3);
}

}  // namespace seat_detail


// 0x00777D30.
void WRoadNav::SeatOnLink(short index, unsigned alongWord, const float* point,
                          const float* reference, unsigned char keepSeat) {
    
    // 0x00777D3B. The index is signed, the stride 0x16.
    void* const link = reinterpret_cast<unsigned char*>(::nfs::world::PublishedRoadNetwork().segments) + index * 0x16;

    this->segmentIndex = index;
    this->field_50 = 1;
    this->field_2c0 = 0;

    float direction[3];
    ai::WRoadSegment::ForwardDirection(
        reinterpret_cast<const ai::WRoadSegment*>(link), &direction[0]);

    // 0x00777D71. The dot product with the caller's reference, in the
    // original's order: the third term first, then the second, then the first.
    const long double dot =
        (seat_detail::Wide(direction[2]) * reference[2] +
         seat_detail::Wide(direction[1]) * reference[1]) +
        seat_detail::Wide(direction[0]) * reference[0];

    // 0x00777D91 and 0x00777D9C. Below nought means reversed, unless the
    // object is holding a seat of its own, in which case the link's flag
    // decides and a clear bit 2 means reversed.
    bool reversed = dot < seat_detail::Constant(NFS_AT_INT(sharedFloatZero));
    if (this->field_51 != 0) {
        reversed = (seat_detail::At<unsigned char>(link, 0xa) & 0x04u) == 0;
    }

    if (reversed) {
        // 0x00777DB3.
        this->segmentEnd = 0;
        this->field_bc = seat_detail::Wide(direction[0]) * seat_detail::Constant(NFS_AT_INT(earlySharedFloatNegativeOne));
        this->field_c0 = seat_detail::Wide(direction[1]) * seat_detail::Constant(NFS_AT_INT(earlySharedFloatNegativeOne));
        this->field_c4 = seat_detail::Wide(direction[2]) * seat_detail::Constant(NFS_AT_INT(earlySharedFloatNegativeOne));

        // 0x00777DE9. The distance measured from the other end, taken without
        // its sign.
        const long double back = seat_detail::Constant(NFS_AT_INT(sharedUnitAndBaseInterface)) - __builtin_bit_cast(float, alongWord);
        this->segmentProgress =
            back < seat_detail::Constant(NFS_AT_INT(sharedFloatZero)) ? -back : back;

        seat_detail::CopyTriple(&field_d4, seat_detail::NodeAt(link, 0x2));
        seat_detail::CopyTriple(&field_c8, seat_detail::NodeAt(link, 0x0));
    } else {
        // 0x00777E52. Straight through, and the two nodes the other way round.
        this->segmentEnd = 1;
        this->field_bc = direction[0];
        this->field_c0 = direction[1];
        this->field_c4 = direction[2];
        WriteWord(this->segmentProgress, alongWord);

        seat_detail::CopyTriple(&field_d4, seat_detail::NodeAt(link, 0x0));
        seat_detail::CopyTriple(&field_c8, seat_detail::NodeAt(link, 0x2));
    }

    // 0x00777EC5.
    WriteWord(this->laneOffset, 0u);
    WriteWord(this->laneTarget, 0u);
    WriteWord(this->laneStart, 0u);

    SetBoundPos(link, 0u, 0);
    SetBoundPos(link, 0u, 1);
    SetControlPos(link, 1);
    SetControlPos(link, 0);
    RebuildSplines(link);
    EvaluateSplines(link);

    // 0x00777F0F. The seat is re-taken from the point only when the caller has
    // not asked for the one already held.
    if (keepSeat == 0) {
        InitLaneOffset(point);
    }

    // 0x00777F21. The record the object hangs off, if it has one, is emptied.
    void* const record = this->cookieTrail;
    if (record != nullptr) {
        static_cast<CookieTrail*>(record)->Clear();
    }
    this->field_4 = 0;

    // 0x00777F31 pushes the three as an immediate word, not out of .rdata.
    UpdateCookieTrail(0x40400000u);
}

}  // namespace nfs::world


namespace nfs::world {
void WRoadNav::InitializeFromSpot(const ai::path_spot* spot) {
    
    const int index = spot->field_0;
    const unsigned char* const segment =
        reinterpret_cast<unsigned char*>(::nfs::world::PublishedRoadNetwork().segments) + index * 0x16;
    // The parameter travels as a word (0x00408B18, `mov`); only the
    // reversed one passes through the coprocessor.
    unsigned parameter = ReadWord(spot->field_8);
    float forward[3];
    ai::WRoadSegment::ForwardDirection(
        reinterpret_cast<const ai::WRoadSegment*>(segment), forward);
    if (spot->field_4 == 0u) {
        asm volatile(
            "flds %[one]\n\t"
            "fsubs %[parameter]\n\t"
            "fstps %[parameter]\n\t"
            "flds %[x]\n\t"
            "fchs\n\t"
            "fstps %[x]\n\t"
            "flds %[y]\n\t"
            "fchs\n\t"
            "fstps %[y]\n\t"
            "flds %[z]\n\t"
            "fchs\n\t"
            "fstps %[z]"
            : [parameter] "+m"(parameter), [x] "+m"(forward[0]),
              [y] "+m"(forward[1]), [z] "+m"(forward[2])
            : [one] "m"(Global<const float>(NFS_AT(sharedUnitAndBaseInterface)))
            : "st", "memory");
    }
    float control[3];
    ai::WRoadSegment::StartControl(reinterpret_cast<const ai::WRoadSegment*>(segment), control);
    field_7c = 0;
    laneType = 3u;
    navigationMode = 2u;
    SeatOnLink(static_cast<unsigned short>(spot->field_0), parameter, control, forward, 1);
    ChangeLanes(spot->field_c, 0u);
}
int WRoadNav::ClosestCookie(unsigned first, unsigned last) {
    const unsigned count = static_cast<unsigned>(cookieTrail->count);
    return ClosestCookieAhead(reinterpret_cast<const void*>(first), nullptr,
                              static_cast<int>(count), last);
}
}
