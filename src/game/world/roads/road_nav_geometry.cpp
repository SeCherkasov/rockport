#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/ai/navigation/wroadsegment.h"
#include "game/world/roads/road_profile_storage.h"
#include "game/world/roads/road_network_publication.h"
#include "game/world/roads/road_lane_profile.h"
#include "game/world/roads/road_segment_queries.h"
#include "game/world/roads/wroadnav.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"
#include "game/world/roads/roadspline.h"
#include "game/math/legacy/rawmath.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/opaque.h"

namespace nfs::world {
namespace {
using RawWord = unsigned __attribute__((may_alias));
using RawFloat = float __attribute__((may_alias));
unsigned ReadWord(const volatile float& value) {
    return *reinterpret_cast<const volatile RawWord*>(&value);
}
float& FloatWord(unsigned& value) { return *reinterpret_cast<RawFloat*>(&value); }
}

namespace setboundpos_detail {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline long double Wide(float value) { return value; }

// A float the original reads out of the image at the point of use.
inline long double Constant(unsigned address) {
    return *reinterpret_cast<const volatile float*>(address);
}

constexpr auto kZero = NFS_DATA_LOCATION(sharedFloatZero);       // 0.0f
constexpr auto kOne = NFS_DATA_LOCATION(sharedUnitAndBaseInterface);        // 1.0f
constexpr auto kMinusOne = NFS_DATA_LOCATION(earlySharedFloatNegativeOne);   // -1.0f
constexpr auto kByteScale = NFS_DATA_LOCATION(earlySharedFloatOneOver127);  // 1/127
constexpr auto kNegByteScale = NFS_DATA_LOCATION(roadDirectionReverseByteScale);  // -1/127
constexpr auto kHalf = NFS_DATA_LOCATION(sharedGeneralHalf);       // 0.5f
constexpr auto kTwo = NFS_DATA_LOCATION(earlySharedFloatTwo);        // 2.0f
constexpr auto kMargin = NFS_DATA_LOCATION(rdata_008B5A78);     // 1.5f
constexpr auto kTenth = NFS_DATA_LOCATION(earlySharedFloat0p1);      // 0.1f
// A variable in .bss: the scale of a lane word's width fields.
constexpr auto kLaneScale = NFS_DATA_LOCATION(roadLaneProfileScale);
// Per navigation kind (+0x80), the mask of lane types it may drive on.
constexpr auto kLaneMasks = NFS_DATA_LOCATION(rdata_008B5AA0);

// A profile: +0x0 the lane count (byte), +0x1 the index of the middle (byte),
// one word per lane from +0x4. The lanes are walked from the far side when
// the segment runs the other way (`flip`).
struct LaneProfile {
    const unsigned char* profile;
    int count;
    unsigned char flip;
    unsigned mask;

    int Word(int i) const {
        const int lane = flip ? count - 1 - i : i;
        return *reinterpret_cast<const int*>(profile + 4 + lane * 4);
    }
    bool Usable(int i) const {
        return (mask & (1u << (Word(i) & 0xf))) != 0;
    }
};

// A lane's offset from the middle: the top fourteen bits of the lane word,
// negated on the near side of the middle (`split`).
long double LaneCentre(const LaneProfile& lanes, int i, int split) {
    long double centre = static_cast<long double>(lanes.Word(i) >> 18) *
                         Constant(NFS_LOCATION_ADDRESS(kLaneScale));
    if (i < split) {
        centre = -centre;
    }
    return centre;
}

// A lane's half width: bits 4..17 of the lane word.
long double LaneHalfWidth(const LaneProfile& lanes, int i) {
    const int bits =
        static_cast<int>(static_cast<unsigned>(lanes.Word(i)) << 14) >> 18;
    return static_cast<long double>(bits) * Constant(NFS_LOCATION_ADDRESS(kLaneScale)) *
           Constant(NFS_LOCATION_ADDRESS(kHalf));
}

// node + direction * scale, each coordinate rounded on its store.
void PlacePoint(float* destination, const float* node,
                  const float* direction, long double scale) {
    destination[0] = direction[0] * scale + node[0];
    destination[1] = direction[1] * scale + node[1];
    destination[2] = direction[2] * scale + node[2];
}

// 0x0076F4A0, 1959 bytes. thiscall (the navigator), three words (the
// segment, the lane offset as a float, the end: a byte), `ret 0xC`.
//
// 0x0076F4A0..0x0076F568: the node at the segment's end (the reverse flag
//   +0x8C xor the end picks it), the sign of the direction (+1/-1 kept on
//   the register stack to the end) and the direction across the road from
//   two signed bytes of the segment, each rounded to a float.
// 0x0076F56C..0x0076F5A0: without the flag +0x55 only the lane position is
//   placed. Otherwise the bounds are the offset -/+ half the width (+0x88),
//   the upper one kept wide.
// 0x0076F5A6..0x0076F5D6: for navigation other than traffic (+0x78 != 1)
//   the bounds are the offset -/+ 2, and the node's lane profile is asked.
// 0x0076F5DC..0x0076F91B: the closest usable lane to the offset; MSVC
//   unrolled the walk four times with the tail loop at 0x0076F890.
// 0x0076F91B..0x0076F9F3: the run of usable lanes around it.
// 0x0076F9F5..0x0076FB34: the run's outer edges become the bounds, less a
//   margin, which are pulled apart evenly when the run is too narrow.
// 0x0076FB38..0x0076FB78: the offset is clamped into the bounds shrunk by
//   0.1 on each side.
// 0x0076FB7C..0x0076FBFE: the two bounds placed (+0xF8/+0x128 at the start,
//   +0x104/+0x134 at the end).
// 0x0076FC00..0x0076FC44: the lane position placed (+0xC8 / +0xD4).
}  // namespace setboundpos_detail

// 0x0076F4A0: preserved physical contract is in road_nav_entries.cpp.
void WRoadNav::SetBoundPos(void* segment, unsigned offsetWord, unsigned char end) {
    using namespace setboundpos_detail;
    // 0x0076F4A4..0x0076F4EE
    const unsigned char reverse = this->segmentEnd;
    const bool reversed = reverse != 0;
    const unsigned char side =
        static_cast<unsigned char>(static_cast<unsigned char>(reversed) ^ end);
    const float* node = reinterpret_cast<const float*>(
        reinterpret_cast<unsigned char*>(::nfs::world::PublishedRoadNetwork().nodes) +
        static_cast<unsigned>(At<unsigned short>(segment, side * 2u)) * 32u);
    const long double sign = reversed ? Constant(NFS_LOCATION_ADDRESS(kOne)) : Constant(NFS_LOCATION_ADDRESS(kMinusOne));

    // 0x0076F4F0..0x0076F564
    volatile float across;
    volatile float along;
    if (side == 0) {
        across = static_cast<long double>(At<signed char>(segment, 0x15)) *
                 Constant(NFS_LOCATION_ADDRESS(kByteScale));
        along = static_cast<long double>(At<signed char>(segment, 0x13)) *
                Constant(NFS_LOCATION_ADDRESS(kNegByteScale));
    } else {
        across = static_cast<long double>(At<signed char>(segment, 0x12)) *
                 Constant(NFS_LOCATION_ADDRESS(kNegByteScale));
        along = static_cast<long double>(At<signed char>(segment, 0x10)) *
                Constant(NFS_LOCATION_ADDRESS(kByteScale));
    }
    const float direction[3] = {across, 0.0f, along};

    // 0x76F56C: the incoming word first enters x87 after the direction stores.
    const volatile unsigned offsetCapture = offsetWord;
    const float offset = __builtin_bit_cast(float, offsetCapture);
    volatile float position = offset;
    if (this->trailEnabled != 0) {
        // 0x0076F576..0x0076F5A0
        const float width = this->field_88;
        const long double half = Wide(width) * Constant(NFS_LOCATION_ADDRESS(kHalf));
        volatile float low = Wide(offset) - half;
        long double high = half + Wide(offset);

        if (this->navigationMode != 1) {
            // 0x0076F5A6..0x0076F5D6
            low = Wide(offset) - Constant(NFS_LOCATION_ADDRESS(kTwo));
            high = Wide(offset) + Constant(NFS_LOCATION_ADDRESS(kTwo));
            LaneProfile lanes;
            lanes.profile = reinterpret_cast<const unsigned char*>(
                ai::WRoadSegment::ProfileForEnd(
                    reinterpret_cast<const ai::WRoadSegment*>(segment), side));
            lanes.count = lanes.profile[0];
            if (lanes.count > 0) {
                // 0x0076F5DC..0x0076F61F
                const unsigned word = At<unsigned short>(segment, 0xa);
                const unsigned char bit = static_cast<unsigned char>(
                    (reverse == 0 ? word >> 10 : word >> 9) & 1u);
                lanes.flip =
                    static_cast<unsigned char>((reversed ? 0 : 1) ^ bit);
                const int middle = lanes.profile[1];
                const int split = lanes.flip ? lanes.count - middle : middle;
                lanes.mask =
                    Global<unsigned>(NFS_LOCATION_ADDRESS(kLaneMasks) + static_cast<int>(this->laneType) * 4u);

                // 0x0076F622..0x0076F915
                int best = -1;
                volatile float bestDistance = 0.0f;
                for (int i = 0; i < lanes.count; ++i) {
                    if (!lanes.Usable(i)) {
                        continue;
                    }
                    const long double distance = __builtin_fabsl(
                        Wide(offset) - LaneCentre(lanes, i, split));
                    if (best < 0 || distance < bestDistance) {
                        bestDistance = distance;
                        best = i;
                    }
                }

                if (best > -1) {
                    // 0x0076F928..0x0076F9F3
                    int first = best;
                    while (first > 0 && lanes.Usable(first - 1)) {
                        --first;
                    }
                    int last = best;
                    while (last < lanes.count - 1 && lanes.Usable(last + 1)) {
                        ++last;
                    }

                    // 0x0076F9F5..0x0076FAF7
                    low = LaneCentre(lanes, first, split);
                    const long double lastCentre =
                        LaneCentre(lanes, last, split);
                    volatile float margin = Wide(width) + Constant(NFS_LOCATION_ADDRESS(kMargin));
                    low = (Wide(low) - LaneHalfWidth(lanes, first)) +
                          margin;
                    const long double top =
                        (lastCentre + LaneHalfWidth(lanes, last)) - margin;

                    // 0x0076FAFB..0x0076FB34
                    long double gap =
                        (Wide(margin) + margin) - (top - Wide(low));
                    if (Constant(NFS_LOCATION_ADDRESS(kZero)) > gap) {
                        gap = Constant(NFS_LOCATION_ADDRESS(kZero));
                    }
                    const long double spread = gap * Constant(NFS_LOCATION_ADDRESS(kHalf));
                    volatile float spreadRounded = spread;
                    high = top + spread;
                    low = Wide(low) - spreadRounded;
                }

                // 0x0076FB38..0x0076FB78
                volatile float ceiling = high - Constant(NFS_LOCATION_ADDRESS(kTenth));
                long double clamped = Wide(low) + Constant(NFS_LOCATION_ADDRESS(kTenth));
                if (Wide(offset) > clamped) {
                    clamped = offset;
                }
                if (Wide(ceiling) < clamped) {
                    clamped = ceiling;
                }
                position = clamped;
            }
        }

        // 0x0076FB7C..0x0076FBFE
        PlacePoint(end ? unk_104 : unk_f8, node, direction,
                     Wide(low) * sign);
        PlacePoint(end ? unk_134 : unk_128, node, direction,
                     high * sign);
    }

    // 0x0076FC00..0x0076FC44
    PlacePoint(end ? &field_d4 : &field_c8, node, direction,
                 sign * Wide(position));
}

namespace setcontrolpos_detail {

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline float* Field(void* base, unsigned offset) {
    return reinterpret_cast<float*>(static_cast<unsigned char*>(base) + offset);
}

// 0x005C5E80 -- `fld DWORD PTR [esp+4] ; fsqrt ; ret`. cdecl, one stack float,
// answer unnarrowed in st(0).
inline long double SquareRoot(float value) {
    return ::nfs::Named<long double(float)>(&::nfs::math::SquareRootRaw)(value);
}

// The copy MSVC inlined at 0x0076F1A4 and 0x0076F1F5: dz*dz + dy*dy + dx*dx,
// narrowed to a float on its way into the square root.
inline long double SpanInline(const float* from, const float* to) {
    const long double dx = static_cast<long double>(from[0]) - to[0];
    const long double dy = static_cast<long double>(from[1]) - to[1];
    const long double dz = static_cast<long double>(from[2]) - to[2];
    return SquareRoot(static_cast<float>(dz * dz + dy * dy + dx * dx));
}

// 0x004100A0 -- `ret`, cdecl, two stack pointers, answer in st(0). The same
// distance in the other summation order.
inline long double SpanCalled(const float* from, const float* to) {
    return ::nfs::CodeAt<long double(const float*, const float*)>(0x004100a0u)(
        from, to);
}

// `fld ds:0x890DC4 ; fcomp st(1) ; test ah,0x41 ; jne` -- take the constant only
// when it is strictly the larger, so an unordered answer keeps the measured one.
inline long double AtLeastFloor(long double measured) {
    const float floorValue = NFS_OBJ(earlySharedFloat0p01);
    if (floorValue > measured) {
        return floorValue;
    }
    return measured;
}
}  // namespace setcontrolpos_detail

// 0x0076F140: preserved physical contract is in road_nav_entries.cpp.
void WRoadNav::SetControlPos(void* record, unsigned char side) {
    using namespace setcontrolpos_detail;
    unsigned char* const entry = static_cast<unsigned char*>(record);
    if ((entry[0x0b] & 0x01u) == 0) {
        return;
    }

    // this[0x8C] is a byte flag: `mov al,BYTE PTR [ebp+0x8c] ; test al,al ;
    // setne al`.
    const unsigned char flag =
        segmentEnd != 0 ? 1u : 0u;
    const unsigned char chosen = static_cast<unsigned char>(flag ^ side);
    const unsigned other = (chosen == 0) ? 1u : 0u;

    unsigned char* const table = reinterpret_cast<unsigned char*>(::nfs::world::PublishedRoadNetwork().nodes);
    const float* const first = reinterpret_cast<const float*>(
        table + (*reinterpret_cast<const unsigned short*>(entry + chosen * 2u) *
                 0x20u));
    const float* const second = reinterpret_cast<const float*>(
        table +
        (*reinterpret_cast<const unsigned short*>(entry + other * 2u) * 0x20u));

    float direction[3];
    if (chosen == 0) {
        // 0x00404390 -- `ret 0x4`, thiscall on the record.
        ai::WRoadSegment::StartControl(
            reinterpret_cast<const ai::WRoadSegment*>(record), direction);
    } else {
        // 0x007647E0 -- the same shape.
        ::nfs::Named<void NFS_THISCALL(const void*, float*)>(
            &::nfs::math::UnpackScaledDirection)(record, direction);
    }

    const long double reference = SpanInline(first, second);
    // The comparison goes through the address; the value taken is the same bits
    // spelled as an immediate, which is what MSVC emitted.
    const float length = (NFS_OBJ(earlySharedFloat0p01) > reference)
                             ? 0.01f
                             : static_cast<float>(reference);

    const long double inverse =
        static_cast<long double>(NFS_OBJ(sharedUnitAndBaseInterface, .unity)) / length;
    const float inverseNarrow = static_cast<float>(inverse);

    {
        const long double reach =
            AtLeastFloor(SpanInline(reinterpret_cast<float*>(&this->field_d4), reinterpret_cast<float*>(&this->field_c8)));
        const long double factor = reach * inverse;

        const float* const source = (side != 0) ? reinterpret_cast<float*>(&this->field_d4)
                                                : reinterpret_cast<float*>(&this->field_c8);
        float* const target = (side != 0) ? reinterpret_cast<float*>(&this->unk_ec[0])
                                          : reinterpret_cast<float*>(&this->unk_e0[0]);
        target[0] =
            static_cast<float>(static_cast<long double>(direction[0]) * factor +
                               source[0]);
        target[1] =
            static_cast<float>(static_cast<long double>(direction[1]) * factor +
                               source[1]);
        target[2] =
            static_cast<float>(static_cast<long double>(direction[2]) * factor +
                               source[2]);
    }

    if (trailEnabled == 0) {
        return;
    }

    const long double reachSecond =
        AtLeastFloor(SpanCalled(reinterpret_cast<float*>(&this->unk_104[0]), reinterpret_cast<float*>(&this->unk_f8[0])));
    // Narrowed into a stack slot before use, and read back from there below.
    const float scaleSecond =
        static_cast<float>(static_cast<long double>(inverseNarrow) *
                           reachSecond);

    const long double reachThird =
        AtLeastFloor(SpanCalled(reinterpret_cast<float*>(&this->unk_134[0]), reinterpret_cast<float*>(&this->unk_128[0])));
    const long double factorThird = reachThird * inverseNarrow;

    {
        const float* const source = (side != 0) ? reinterpret_cast<float*>(&this->unk_104[0])
                                                : reinterpret_cast<float*>(&this->unk_f8[0]);
        float* const target = (side != 0) ? reinterpret_cast<float*>(&this->unk_11c[0])
                                          : reinterpret_cast<float*>(&this->unk_110[0]);
        target[0] = static_cast<float>(
            static_cast<long double>(direction[0]) * scaleSecond + source[0]);
        target[1] = static_cast<float>(
            static_cast<long double>(direction[1]) * scaleSecond + source[1]);
        target[2] = static_cast<float>(
            static_cast<long double>(direction[2]) * scaleSecond + source[2]);
    }

    {
        const float* const source = (side != 0) ? reinterpret_cast<float*>(&this->unk_134[0])
                                                : reinterpret_cast<float*>(&this->unk_128[0]);
        float* const target = (side != 0) ? reinterpret_cast<float*>(&this->unk_14c[0])
                                          : reinterpret_cast<float*>(&this->unk_140[0]);
        target[0] = static_cast<float>(
            static_cast<long double>(direction[0]) * factorThird + source[0]);
        target[1] = static_cast<float>(
            static_cast<long double>(direction[1]) * factorThird + source[1]);
        target[2] = static_cast<float>(
            static_cast<long double>(direction[2]) * factorThird + source[2]);
    }
}

namespace rebuildsplines_detail {
template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<unsigned char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        reinterpret_cast<const unsigned char*>(self) + offset);
}

// 0x00765C30. If record[0xb] bit 0 is set, stores four rows into
// self+0x170; if in addition self[0x55] is non-zero, stores two more
// four-row blocks into self+0x1e0 and self+0x250. Every row pointer below
// was read straight off the disassembler's addressing, not inferred.
}  // namespace rebuildsplines_detail

// 0x00765C30: preserved physical contract is in road_nav_entries.cpp.
void WRoadNav::RebuildSplines(void* record) {
    using namespace rebuildsplines_detail;
    if ((At<unsigned char>(record, 0xbu) & 1u) != 0u) {
        splines[0].SetGeometry(reinterpret_cast<const unsigned*>(&field_d4),
            reinterpret_cast<const unsigned*>(unk_ec),
            reinterpret_cast<const unsigned*>(&field_c8),
            reinterpret_cast<const unsigned*>(unk_e0));
        if (trailEnabled != 0u) {
            // The last `push` is the first argument: 0x104, 0x11C, 0xF8,
            // 0x110 in that order, and 0x134, 0x14C, 0x128, 0x140 below.
            splines[1].SetGeometry(reinterpret_cast<const unsigned*>(unk_104),
                reinterpret_cast<const unsigned*>(unk_11c),
                reinterpret_cast<const unsigned*>(unk_f8),
                reinterpret_cast<const unsigned*>(unk_110));
            splines[2].SetGeometry(reinterpret_cast<const unsigned*>(unk_134),
                reinterpret_cast<const unsigned*>(unk_14c),
                reinterpret_cast<const unsigned*>(unk_128),
                reinterpret_cast<const unsigned*>(unk_140));
        }
    }
}

namespace evaluatesplines_detail {

inline unsigned char* Field(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}


// The parameter is re-read from the object before every call, not hoisted: the
// original spells out `mov ecx,DWORD PTR [esi+0x90]` ahead of each one, and the
// calls in between are free to have touched it. It moves as a word because that
// is how the original moves it -- the value is a float, but nothing on this
// side ever puts it on the register stack, so nothing rounds it.


// 0x005D0C70 -- thiscall, `ret 0x8`.
inline void SamplePosition(math::USpline* curve, unsigned parameter, unsigned* out) {
    curve->Evaluate(parameter, reinterpret_cast<float*>(out));
}

// 0x005D2D30 -- ECX=spline, two stack words, ret 0x8.
inline void SampleTangent(math::USpline* curve, unsigned parameter, unsigned* out) {
    curve->Tangent(parameter, reinterpret_cast<float*>(out));
}

// 0x005D2E60 -- thiscall, `ret 0x4`, answer in st(0).
inline long double SampleScalar(math::USpline* curve, unsigned parameter) {
    return curve->CurvatureXZ(parameter);
}

// 0x00773FD0: five stack words, ret 0x14, incoming ECX unused.
// The raw parameter word is forwarded without an x87 load or conversion.
inline void ProjectPair(const float* right, const float* left,
                        void* record, unsigned parameter, float* out) {
    RoadSegmentQueries::InterpolateEndpoints(
        right, left, record, parameter, out);
}
}  // namespace evaluatesplines_detail

// 0x007753E0: preserved physical contract is in road_nav_entries.cpp.
void WRoadNav::EvaluateSplines(void* record) {
    using namespace evaluatesplines_detail;
    if ((*Field(record, 0x0b) & 0x01u) != 0) {
        // Three sixteen-byte slots; twelve bytes of each are read back.
        unsigned first[4];
        unsigned second[4];
        unsigned third[4];

        math::USpline* const curve = &splines[0];

        SamplePosition(curve, ReadWord(this->segmentProgress), first);
        ::nfs::StoreWord(this->position, 0, first[0]);
        ::nfs::StoreWord(&this->position[1], 0, first[1]);
        ::nfs::StoreWord(&this->position[2], 0, first[2]);

        SampleTangent(curve, ReadWord(this->segmentProgress), first);
        ::nfs::StoreWord(&this->field_bc, 0, first[0]);
        ::nfs::StoreWord(&this->field_c0, 0, first[1]);
        ::nfs::StoreWord(&this->field_c4, 0, first[2]);

        FloatWord(this->field_94) =
            static_cast<float>(SampleScalar(curve, ReadWord(this->segmentProgress)));

        if (*reinterpret_cast<unsigned char*>(&this->trailEnabled) == 0) {
            return;
        }

        SamplePosition(&splines[1], ReadWord(this->segmentProgress), second);
        SamplePosition(&splines[2], ReadWord(this->segmentProgress), third);

        ::nfs::StoreWord(firstLaneEdge, 0, second[0]);
        ::nfs::StoreWord(firstLaneEdge, 4, second[1]);
        ::nfs::StoreWord(firstLaneEdge, 8, second[2]);
        ::nfs::StoreWord(secondLaneEdge, 0, third[0]);
        ::nfs::StoreWord(secondLaneEdge, 4, third[1]);
        ::nfs::StoreWord(secondLaneEdge, 8, third[2]);
        return;
    }

    ::nfs::StoreWord(&this->field_94, 0, 0u);

    const float* const left = reinterpret_cast<float*>(&this->field_c8);
    const float* const right = reinterpret_cast<float*>(&this->field_d4);

    this->field_bc = left[0] - right[0];
    this->field_c0 = left[1] - right[1];
    this->field_c4 = left[2] - right[2];

    ProjectPair(right, left, record, ReadWord(this->segmentProgress),
                reinterpret_cast<float*>(this->position));

    if (*reinterpret_cast<unsigned char*>(&this->trailEnabled) == 0) {
        return;
    }

    ProjectPair(reinterpret_cast<float*>(&this->unk_104[0]), reinterpret_cast<float*>(&this->unk_f8[0]), record,
                ReadWord(this->segmentProgress), firstLaneEdge);
    ProjectPair(reinterpret_cast<float*>(&this->unk_134[0]), reinterpret_cast<float*>(&this->unk_128[0]), record,
                ReadWord(this->segmentProgress), secondLaneEdge);
}

namespace initlaneoffset_detail {

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

inline unsigned char* Field(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

inline unsigned short Word(const void* base, unsigned offset) {
    return *reinterpret_cast<const unsigned short*>(
        static_cast<const unsigned char*>(base) + offset);
}

inline short Signed(const void* base, unsigned offset) {
    return *reinterpret_cast<const short*>(
        static_cast<const unsigned char*>(base) + offset);
}

// 0x0040FE20: cdecl (in, out), bare ret, EAX=out and no ST0 result.
// The rounded squared length is gated before division.
inline void Normalise(const float* in, float* out) {
    ::nfs::Named<float*(const float*, float*)>(
        &::nfs::math::NormaliseIntoGated)(in, out);
}

// 0x0076E890 -- thiscall, `ret 0x4`, answers an int.
inline int LaneCount(unsigned char* gate, unsigned choice) {
    return RoadLaneProfile::TrafficLaneCount(
        reinterpret_cast<const RoadLaneProfile*>(gate), static_cast<unsigned char>(choice));
}

// 0x0076E980 -- thiscall, `ret 0x8`, answers a slot index.
inline int LaneSlot(unsigned char* gate, int index, unsigned choice) {
    return RoadLaneProfile::ReverseTrafficLane(
        reinterpret_cast<const RoadLaneProfile*>(gate), index, choice);
}

// 0x0076F4A0 -- thiscall on the object, `ret 0xC`.


// `mov eax,DWORD PTR [gate+slot*4+4] ; sar eax,0x12 ; fild ; fmul ds:0x9B3A68`.
inline long double GateWidth(const unsigned char* gate, int slot, float scale) {
    const int raw = *reinterpret_cast<const int*>(gate + slot * 4 + 4) >> 18;
    return static_cast<long double>(raw) * scale;
}

// The node index -> gate resolution, with both of the original's escapes to the
// fixed record at 0x009B3830.
inline unsigned char* ResolveGate(unsigned char* nodes, unsigned index) {
    unsigned char* const entry = nodes + index * 0x20u;
    if (entry == nullptr) {
        return reinterpret_cast<unsigned char*>(NFS_AT(defaultRoadLaneProfile));
    }
    const short which = Signed(entry, 0x0e);
    if (which < 0) {
        return reinterpret_cast<unsigned char*>(NFS_AT(defaultRoadLaneProfile));
    }
    return reinterpret_cast<unsigned char*>(::nfs::world::PublishedRoadNetwork().profiles) + which * 0x40;
}
}  // namespace initlaneoffset_detail

// 0x00777770: preserved physical contract is in road_nav_entries.cpp.
void WRoadNav::InitLaneOffset(const float* point) {
    using namespace initlaneoffset_detail;
    unsigned char* const link = reinterpret_cast<unsigned char*>(::nfs::world::PublishedRoadNetwork().segments) +
                                this->segmentIndex * 0x16;

    float axis[3];
    Normalise(reinterpret_cast<const float*>(reinterpret_cast<unsigned char*>(&this->field_bc)), axis);

    // `fstp DWORD PTR [esp+0x40]`, `[esp+0x44]` and `[esp+0x48]` at 0x007777D2,
    // 0x007777E0 and 0x007777F0: all three differences go to stack slots and
    // are read back out of them.  Naming the type does not round at -O3 --
    // only the slot does.
    volatile float sidewaysSlot =
        static_cast<float>(static_cast<long double>(point[0]) -
                           this->position[0]);
    volatile float verticalSlot =
        static_cast<float>(static_cast<long double>(point[1]) -
                           this->position[1]);
    volatile float forwardSlot =
        static_cast<float>(static_cast<long double>(point[2]) -
                           this->position[2]);
    const float sideways = sidewaysSlot;
    const float forward = forwardSlot;
    (void)verticalSlot;  // spilled by the original and never read back

    // `fstp DWORD PTR [esp+0x14]` at 0x00777848, and the loop below reads that
    // slot back on every turn.
    volatile float offsetSlot = static_cast<float>(
        static_cast<long double>(axis[2]) * sideways -
        static_cast<long double>(forward) * axis[0]);
    const float offset = offsetSlot;

    SetBoundPos(link, ReadWord(offset), 0);
    SetBoundPos(link, ReadWord(offset), 1);

    // Written as words by the original -- the value travels through edi, not
    // through the register stack -- and written as bytes here for the same
    // reason: the loop below stores the same three addresses with `fst`, and a
    // plain float store next to one of a different type is what make types is
    // for.
    ::nfs::StoreWord(&this->laneStart, 0, offset);
    const bool seats = (this->navigationMode == 1);
    ::nfs::StoreWord(&this->laneOffset, 0, offset);
    ::nfs::StoreWord(&this->laneTarget, 0, offset);

    if (seats) {
        const int facing = *reinterpret_cast<const signed char*>(
            reinterpret_cast<unsigned char*>(&this->segmentEnd));
        const unsigned char same = (facing == 1) ? 1u : 0u;
        const int away = facing ^ 1;
        const unsigned bits = Word(link, 0x0a);

        const unsigned char nearBit = static_cast<unsigned char>(
            ((facing != 0) ? (bits >> 9) : (bits >> 10)) & 0x01u);
        const unsigned char farBit = static_cast<unsigned char>(
            ((away != 0) ? (bits >> 9) : (bits >> 10)) & 0x01u);

        // Read once and used for both resolutions, as the original reads it.
        unsigned char* const nodes = reinterpret_cast<unsigned char*>(::nfs::world::PublishedRoadNetwork().nodes);
        unsigned char* const nearGate =
            ResolveGate(nodes, Word(link, facing * 2u));
        unsigned char* const farGate =
            ResolveGate(nodes, Word(link, away * 2u));

        const unsigned farChoice = static_cast<unsigned char>(farBit ^ same);
        const int countFar = LaneCount(farGate, farChoice);
        const unsigned nearChoice = static_cast<unsigned char>(nearBit ^ same);
        const int countNear = LaneCount(nearGate, nearChoice);

        const int lanes = (countNear < countFar) ? countNear : countFar;

        if (lanes > 0) {
            const float scale = NFS_OBJ(roadLaneProfileScale);

            unsigned char found = 0;
            float best = 0.0f;
            float nearWidth = 0.0f;
            float farWidth = 0.0f;

            for (int index = 0; index < lanes; ++index) {
                const int slotNear = LaneSlot(nearGate, index, nearChoice);
                const long double nearValue =
                    GateWidth(nearGate, slotNear, scale);
                const int slotFar = LaneSlot(farGate, index, farChoice);
                const long double farValue =
                    GateWidth(farGate, slotFar, scale);

                const long double centre =
                    (nearValue - farValue) * this->segmentProgress + farValue;
                // `fld offset ; fsub st,st(1) ; fabs ; fstp DWORD PTR`: the
                // subtraction and the absolute value are taken wide and only
                // the answer is narrowed.
                volatile float distanceSlot = static_cast<float>(
                    __builtin_fabsl(static_cast<long double>(offset) - centre));
                const float distance = distanceSlot;

                if (found == 0 || distance < best) {
                    const float narrowed = static_cast<float>(centre);
                    this->laneOffset = narrowed;
                    this->laneTarget = narrowed;
                    this->field_2c3 = static_cast<unsigned char>(slotNear);
                    this->laneStart = narrowed;
                    this->field_2c1 = static_cast<unsigned char>(slotNear);
                    best = distance;
                    // `fstp DWORD PTR [esp+0x2c]` and `[esp+0x28]` at
                    // 0x00777A31 and 0x00777A3A: the two surviving widths are
                    // rounded into their slots and handed on from them.
                    volatile float farSlot = static_cast<float>(farValue);
                    farWidth = farSlot;
                    found = 1;
                    volatile float nearSlot = static_cast<float>(nearValue);
                    nearWidth = nearSlot;
                }
            }

            SetBoundPos(link, ReadWord(nearWidth), 0);
            SetBoundPos(link, ReadWord(farWidth), 1);
        }
    }

    // 0x0076F140 -- thiscall, `ret 0x8`.
    SetControlPos(link, 1u);
    SetControlPos(link, 0u);
    // 0x00765C30 and 0x007753E0 -- thiscall, `ret 0x4`.
    RebuildSplines(link);
    EvaluateSplines(link);
}

}  // namespace nfs::world
