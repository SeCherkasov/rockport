#if defined(__x86_64__)
#include "game/world/roads/wroadnav.h"
#include "game/math/precision_arithmetic.h"
#include "game/world/roads/road_continuation.h"
#include "game/world/roads/road_sampling.h"
#include <cmath>
#include <algorithm>
#include <bit>
#include <cstdint>
#include <cstring>
namespace nfs::world {
namespace {
template <class T> T Read(const void* address, std::ptrdiff_t offset) {
    T value;
    std::memcpy(&value, static_cast<const unsigned char*>(address) + offset, sizeof value);
    return value;
}
const unsigned char* Segment(WRoadNav& nav) {
    const auto& source = nav.movementBindings->sampling.road.records;
    return source.segments(source.context) + std::ptrdiff_t(nav.segmentIndex) * 22;
}
int HalfWidth(unsigned word) { return std::bit_cast<int>(word << 14) >> 18; }
int Across(unsigned word) { return std::bit_cast<int>(word) >> 18; }
unsigned LaneWord(const unsigned char* block, int lane) { return Read<unsigned>(block, 4 + lane * 4); }
} // namespace
// 778250: retain the raw offset/time publications and the original geometry order.
void WRoadNav::ChangeLanes(unsigned offsetWord, unsigned timeWord) {
    const float offset = std::bit_cast<float>(offsetWord), time = std::bit_cast<float>(timeWord);
    if (time > 0) {
        const float target = laneTarget;
        laneOffset = target;
        laneStart = target;
        laneTarget = offset;
        laneChangeDuration = time;
        laneChangeElapsed = std::bit_cast<float>(0u);
        return;
    }
    if (offset == laneOffset)
        return;
    laneOffset = offset;
    laneTarget = offset;
    laneStart = offset;
    laneChangeDuration = std::bit_cast<float>(0u);
    void* segment = const_cast<unsigned char*>(Segment(*this));
    if ((Read<unsigned char>(segment, 0xa) & 1) != 0 && laneType != 6) {
        SetBoundPos(segment, offsetWord, 0);
        SetControlPos(segment, 0);
    } else {
        SetBoundPos(segment, offsetWord, 0);
        SetBoundPos(segment, offsetWord, 1);
        SetControlPos(segment, 1);
        SetControlPos(segment, 0);
    }
    RebuildSplines(segment);
    EvaluateSplines(segment);
}
// 77BA80: the lane snap is rounded to its original argument DWORD before publication.
void WRoadNav::SnapToSelectableLane() {
    const float offset = math::StoreCalculation32(SnapForSegment(
        std::bit_cast<unsigned>(laneOffset), segmentIndex, static_cast<signed char>(segmentEnd)));
    ChangeLanes(std::bit_cast<unsigned>(offset), 0);
}
// 778360: packed lane selection, strict boundary tests, then actual body placement.
bool WRoadNav::StepLane(WRoadNav* nav, int direction) {
    if (nav->field_50 == 0)
        return false;
    return math::WithPrecision([&]<class Real>() {
        using math::Calculation;
        const auto round = [](Calculation value) { return math::RoundCalculation<Real>(value); };
        const auto& binding = *nav->movementBindings;
        const auto& source = binding.sampling.road;
        void* context = source.records.context;
        const unsigned char* record = Segment(*nav);
        const signed char column = static_cast<signed char>(nav->segmentEnd);
        const unsigned index = Read<unsigned short>(record, column * 2);
        const auto entry =
            reinterpret_cast<std::uintptr_t>(source.records.nodes(context)) + (std::uintptr_t(index) << 5);
        const unsigned char* block = nullptr;
        if (entry != 0) {
            const short sub = Read<short>(reinterpret_cast<const void*>(entry), 14);
            if (sub >= 0)
                block = source.profiles(context) + std::ptrdiff_t(sub) * 64;
        }
        if (block == nullptr)
            block = reinterpret_cast<const unsigned char*>(source.fallback);
        const unsigned flags = Read<unsigned short>(record, 0xa),
                       taken = ((column != 0 ? flags >> 9 : flags >> 10) & 1u) ^ (column == 0 ? 1u : 0u);
        const bool mirrored = taken != 0;
        const int count = block[0], split = mirrored ? count - block[1] : block[1];
        int passed = 0;
        for (int i = 0; i < count - 1; ++i) {
            const int slot = mirrored ? count - 1 - i : i;
            const unsigned word = LaneWord(block, slot);
            const Calculation half = round(Calculation(HalfWidth(word)) * source.laneScale(context));
            Calculation across = round(Calculation(Across(word)) * source.laneScale(context));
            if (i < split)
                across = -across;
            if (nav->laneOffset > round(round(half * .5f) + across))
                ++passed;
        }
        int at = passed;
        for (;;) {
            direction > 0 ? ++at : --at;
            if (at < 0 || at >= count)
                return false;
            const int slot = mirrored ? count - 1 - at : at;
            const unsigned word = LaneWord(block, slot);
            if ((binding.laneMask(context, nav->laneType) & (1u << (word & 15))) != 0)
                break;
        }
        const unsigned word = LaneWord(block, mirrored ? count - 1 - at : at);
        Calculation centre = round(Calculation(Across(word)) * source.laneScale(context));
        if (at < split)
            centre = -centre;
        const float middle = math::StoreCalculation32(centre);
        const Calculation half = round(Calculation(HalfWidth(word)) * source.laneScale(context));
        Calculation gap = round(Calculation(middle) - nav->laneOffset);
        if (gap < 0)
            gap = -gap;
        if (gap < round(half * .5f))
            return false;
        nav->ChangeLanes(std::bit_cast<unsigned>(middle), 0);
        return true;
    });
}
namespace {
const unsigned char* DragProfile(WRoadNav& nav,const unsigned char* segment,int side) {
    const auto& road=nav.movementBindings->sampling.road;
    const auto node=Read<unsigned short>(segment,side*2);
    const auto* record=road.records.nodes(road.records.context)+node*32;
    const auto index=Read<short>(record,14);
    return index<0?reinterpret_cast<const unsigned char*>(road.fallback):
        road.profiles(road.records.context)+index*64;
}
unsigned DragWord(const unsigned char* lanes,int lane,bool reversed) {
    return LaneWord(lanes,reversed?int(lanes[0])-lane-1:lane);
}
template<class Real> math::Calculation DragOffset(WRoadNav& nav,const unsigned char* lanes,int lane,bool reversed) {
    const int split=reversed?int(lanes[0])-lanes[1]:lanes[1];
    const auto& road=nav.movementBindings->sampling.road;
    const auto value=math::RoundCalculation<Real>(math::Calculation(Across(DragWord(lanes,lane,reversed)))*road.laneScale(road.records.context));
    return lane<split?-value:value;
}
template<class Real> void DragForward(const unsigned char* segment,int end,float out[2]) {
    const auto a=Read<signed char>(segment,end?0x10:0x13),b=Read<signed char>(segment,end?0x12:0x15);
    out[0]=math::StoreCalculation32(Real(a)*Real(end?-1.f/127:1.f/127));
    out[1]=math::StoreCalculation32(Real(b)*Real(end?-1.f/127:1.f/127));
}
template<class Real> void NormalizeDrag(float out[2]) {
    const Real length=std::sqrt(Real(out[0])*out[0]+Real(out[1])*out[1]);
    if(length>0)for(unsigned a=0;a<2;++a)out[a]=math::StoreCalculation32(Real(out[a])/length);
}
}
// 77BF60: at a decision junction the adjacent authored drag branch may own
// the requested lane. Compare packed endpoint tangents before reseating it.
bool WRoadNav::ChangeDragDecision(int direction) {
    if(!field_50||!movementBindings||!direction)return false;
    return math::WithPrecision([&]<class Real>() {
        const auto* segment=Segment(*this);
        if(!(Read<unsigned char>(segment,10)&1u))return false;
        const auto& road=movementBindings->sampling.road;
        const auto& records=road.records;
        const int far=static_cast<signed char>(segmentEnd)^1;
        const auto* node=records.nodes(records.context)+Read<unsigned short>(segment,far*2)*32;
        float forward[2];DragForward<Real>(segment,far^1,forward);
        if(far==1)for(auto& x:forward)x=math::StoreCalculation32(-Real(x));
        NormalizeDrag<Real>(forward);
        float bestDot=.7f;const unsigned char* best=nullptr;int bestSide=0;
        const float sign=direction<0?1.f:-1.f;
        for(unsigned n=0;n<node[16];++n) {
            const auto index=Read<unsigned short>(node,18+n*2);
            if(index==unsigned(segmentIndex))continue;
            const auto* candidate=records.segments(records.context)+index*22;
            const auto flags=Read<unsigned short>(candidate,10);
            if(!(flags&1u)||!(flags&0x8000u))continue;
            const int side=Read<short>(node,12)==Read<unsigned short>(candidate,0)?1:0;
            float heading[2];DragForward<Real>(candidate,side,heading);
            if(side==0)for(auto& x:heading)x=math::StoreCalculation32(-Real(x));
            NormalizeDrag<Real>(heading);
            const Real cross=(Real(heading[1])*forward[0]-Real(heading[0])*forward[1])*sign;
            if(!(cross>=0))continue;
            const Real dot=Real(heading[1])*forward[1]+Real(heading[0])*forward[0];
            if(bestDot<dot){bestDot=math::StoreCalculation32(dot);best=candidate;bestSide=side;}
        }
        if(!best)return false;
        const auto flags=Read<unsigned short>(best,10);
        const bool reversed=(bestSide==1)!=bool((flags>>(bestSide==0?10:9))&1u);
        const auto* lanes=DragProfile(*this,best,bestSide);
        const int count=lanes[0],end=direction<0?-1:count;
        int lane=direction<0?count-1:0;
        const unsigned allowed=movementBindings->continuation->laneRunMask(records.context,laneType);
        while(lane!=end&&!(allowed&(1u<<(DragWord(lanes,lane,reversed)&15))))lane+=direction;
        if(lane==end)lane=reversed?count-lanes[1]:lanes[1];
        const float offset=math::StoreCalculation32(DragOffset<Real>(*this,lanes,lane,reversed));
        laneOffset=laneTarget=laneStart=offset;segmentEnd=static_cast<unsigned char>(bestSide);
        segmentIndex=Read<short>(best,8);
        void* writable=const_cast<unsigned char*>(best);
        SetControlPos(writable,0);SetBoundPos(writable,std::bit_cast<unsigned>(offset),0);RebuildSplines(writable);
        float moved[3];std::copy_n(position,3,moved);
        WalkRoadSpline(movementBindings->sampling,position,moved,&segmentProgress,.1f,unsigned(segmentIndex));
        EvaluateSplines(writable);return true;
    });
}
// 786330: select the nearest eligible lane, then cross only the permitted
// lane kinds. The native driver supplies position seating without i686 ports.
void WRoadNav::ChangeDragLanes(int direction) {
    if(!field_50||!movementBindings)return;
    math::WithPrecision([&]<class Real>() {
        const auto* segment=Segment(*this);const int side=static_cast<signed char>(segmentEnd);
        const auto* lanes=DragProfile(*this,segment,side);const int count=lanes[0];
        const auto flags=Read<unsigned short>(segment,10);
        const bool reversed=bool((flags>>(side==0?10:9))&1u)!=(side==0);
        const int split=reversed?count-lanes[1]:lanes[1];
        const auto& records=movementBindings->sampling.road.records;
        const unsigned mask=movementBindings->laneMask(records.context,laneType);
        int lane=split;
        while(lane<count&&!(mask&(1u<<(DragWord(lanes,lane,reversed)&15))))++lane;
        if(lane==count)return;
        auto best=std::abs(DragOffset<Real>(*this,lanes,lane,reversed)-laneOffset);
        for(int i=0;i<count;++i)if(mask&(1u<<(DragWord(lanes,i,reversed)&15))) {
            const float distance=math::StoreCalculation32(DragOffset<Real>(*this,lanes,i,reversed)-laneOffset);
            const auto bounded=std::clamp(math::Calculation(distance),-best,best);
            if(distance==bounded){lane=i;best=std::abs(math::Calculation(distance));}
        }
        if(direction) {
            const unsigned allowed=movementBindings->continuation->laneRunMask(records.context,laneType);
            bool taken=false;
            for(int next=lane+direction;next>=0&&next<count;next+=direction) {
                const unsigned bit=1u<<(DragWord(lanes,next,reversed)&15);
                if(!(allowed&bit))break;
                if(mask&bit){lane=next;taken=true;break;}
            }
            if(!taken&&ChangeDragDecision(direction))return;
        }
        const float offset=math::StoreCalculation32(DragOffset<Real>(*this,lanes,lane,reversed));
        ChangeLanes(std::bit_cast<unsigned>(offset),0);
    });
}
} // namespace nfs::world
#else
#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/world/roads/wroadnav.h"
#include "game/world/roads/road_profile_storage.h"
#include "game/world/roads/road_network_publication.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/world/original_data/objects.h"
#include "core/original_data/shared/objects.h"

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

float Constant(unsigned address) {
    return *::nfs::OpaqueAt<const float>(address);
}

unsigned char* RecordAt(int index) {
    return reinterpret_cast<unsigned char*>(::nfs::world::PublishedRoadNetwork().segments) + index * 0x16;
}

const unsigned char* BlockAt(int index) {
    return reinterpret_cast<const unsigned char*>(::nfs::world::PublishedRoadNetwork().profiles) + index * 0x40;
}

// The entry the record names. What the original tests against zero at
// 0x007783A7 is the sum of the table pointer and the scaled index, not the
// index alone -- `add ecx,esi` stands between the shift and the `je` -- so the
// sum is kept as a number here rather than as a pointer, and the fixed block at
// 0x009B3830 answers when it comes out zero.
unsigned EntryAddress(unsigned index) {
    return reinterpret_cast<unsigned>(reinterpret_cast<unsigned char*>(::nfs::world::PublishedRoadNetwork().nodes)) +
           (index << 5);
}

// The two packed fields. Both shifts are written on an unsigned so that the
// left one has a meaning; the right one is the arithmetic shift the original
// does.
int HalfWidth(unsigned word) {
    return static_cast<int>(word << 14) >> 18;
}

int Across(unsigned word) {
    return static_cast<int>(word) >> 18;
}

float Scale() { return Global<const float>(NFS_AT(roadLaneProfileScale)); }

unsigned LaneWord(const unsigned char* block, int slot) {
    return *reinterpret_cast<const unsigned*>(block + 4 + slot * 4);
}

}  // namespace

// Original 0x00778360: ECX navigator + signed direction word, bool in AL,
// RET 4, native four-byte stack. Keep both packed-lane walks and all wide
// calculations together; the center retains its original volatile F32 slot.
__attribute__((force_align_arg_pointer))
bool NFS_THISCALL WRoadNav::StepLane(WRoadNav* self, int direction) {
    auto* const nav = self;
    if (nav->field_50 == 0) {
        return false;
    }

    unsigned char* record = RecordAt(nav->segmentIndex);
    const signed char column = At<signed char>(self, 0x8c);
    const unsigned index =
        *reinterpret_cast<const unsigned short*>(record + column * 2);

    const unsigned char* block = nullptr;
    const unsigned entry = EntryAddress(index);
    if (entry != 0) {
        const short sub = *reinterpret_cast<const short*>(entry + 0xe);
        if (sub >= 0) {
            block = BlockAt(sub);
        }
    }
    if (block == nullptr) {
        block = ::nfs::OpaqueAt<const unsigned char>(NFS_AT(defaultRoadLaneProfile));
    }

    // Bit 10 of the record flags when the column is the head one, bit 9
    // otherwise, and the head column inverts the answer.
    const unsigned flags = *reinterpret_cast<const unsigned short*>(record + 0xa);
    const unsigned taken = ((column != 0 ? flags >> 9 : flags >> 10) & 1u) ^
                           (column == 0 ? 1u : 0u);
    const bool mirrored = taken != 0;

    const int count = block[0];
    const int split = mirrored ? count - block[1] : block[1];

    // How many lanes the driver has already passed across the road. The
    // original counts them with a loop unrolled by four and a remainder; the
    // count is the same either way, and it makes no calls.
    int passed = 0;
    for (int i = 0; i < count - 1; ++i) {
        const int slot = mirrored ? count - 1 - i : i;
        const unsigned word = LaneWord(block, slot);
        const long double half =
            static_cast<long double>(HalfWidth(word)) * Scale();
        long double across = static_cast<long double>(Across(word)) * Scale();
        if (i < split) {
            across = -across;
        }
        if (nav->laneOffset > half * Constant(NFS_AT_INT(sharedGeneralHalf)) + across) {
            ++passed;
        }
    }

    // Walk on from there, one lane at a time, until one whose kind the driver
    // is allowed to use turns up.
    int at = passed;
    for (;;) {
        if (direction > 0) {
            ++at;
        } else {
            --at;
        }
        if (at < 0 || at >= count) {
            return false;
        }
        const int slot = mirrored ? count - 1 - at : at;
        const unsigned word = LaneWord(block, slot);
        const unsigned* kinds = ::nfs::OpaqueAt<const unsigned>(NFS_AT(roadLaneTypeMasks));
        if ((kinds[nav->laneType] & (1u << (word & 0xf))) != 0) {
            break;
        }
    }

    const int slot = mirrored ? count - 1 - at : at;
    const unsigned word = LaneWord(block, slot);

    // The middle of the lane found is stored narrow -- `fstp DWORD PTR
    // [esp+0x30]` at 0x00778796, into the incoming argument slot -- and read
    // back twice: once for the distance and once for the dword handed to
    // 0x00778250.
    long double centre = static_cast<long double>(Across(word)) * Scale();
    if (at < split) {
        centre = -centre;
    }
    volatile float centreSlot = static_cast<float>(centre);
    const float middle = centreSlot;

    const long double half = static_cast<long double>(HalfWidth(word)) * Scale();

    long double gap = middle - nav->laneOffset;
    if (gap < Constant(NFS_AT_INT(sharedFloatZero))) {
        gap = -gap;
    }
    if (gap < half * Constant(NFS_AT_INT(sharedGeneralHalf))) {
        return false;
    }

    unsigned bits;
    __builtin_memcpy(&bits, &middle, sizeof bits);
    nav->ChangeLanes(bits, 0u);
    return true;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00778360, nfs::world::WRoadNav::StepLane);
NFS_DIAGNOSTIC_CODE(0x00778360, nfs::world::WRoadNav::StepLane);

#endif
