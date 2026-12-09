#include "game/frontend/widgets/dial_numeric.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/quaternions/quaternion_math.h"
#include "game/math/scalar/sine.h"
#include <bit>

namespace nfs { unsigned HashString(const char*); }
namespace nfs::str { unsigned HashUpperUnsigned(const char*); }
namespace nfs::frontend {
namespace {
unsigned LoadedFloatWord(unsigned word) {
    if ((word & 0x7f800000u)==0x7f800000u && (word & 0x7fffffu)) return word | 0x400000u;
    return word;
}
}
void PublishDialPair(DialPairTarget* target, const unsigned* pair, unsigned index) {
    if (!target) return;
    unsigned kept[2]{0,0};
    if (index<3) {
        kept[0]=target->storage->first[index*2]; kept[1]=target->storage->first[index*2+1];
    }
    const unsigned first=pair[0], second=pair[1];
    if (index<3) {
        target->storage->first[index*2]=LoadedFloatWord(kept[0]);
        target->storage->first[index*2+1]=LoadedFloatWord(kept[1]);
        target->storage->second[index*2]=LoadedFloatWord(first);
        target->storage->second[index*2+1]=LoadedFloatWord(second);
    }
    target->flags |= 0x400000u;
}

void PublishDialTurn(void* element, float degrees, DialPublication& publication, const DialScales& scales) {
    if (!element) return;
    math::WithPrecision([&]<class Real>() {
        using N = math::Calculation;
        const float radians = math::StoreCalculation32(math::RoundCalculation<Real>(N(degrees) * N(scales.radians)));
        const float shifted = math::StoreCalculation32(math::RoundCalculation<Real>(N(radians) + N(scales.halfPi)));
        const float across = math::StoreCalculation32(math::SineOfRadians(shifted));
        float rows[16]{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
        rows[5] = across; rows[0] = across;
        // FST retains the wide sine for the separately narrowed negative lane.
        const auto along = math::SineOfRadians(radians);
        rows[1] = math::StoreCalculation32(along); rows[4] = math::StoreCalculation32(-along);
        float turn[4]; math::QuaternionFromRows(turn, rows);
        publication.Quaternion(element, turn);
    });
}
bool NativeRadarDetector::Held() const { return held && !released; }
void NativeRadarDetector::Unless(void* const volatile& art, unsigned key) {
    if (!publication.Matches(art,key)) publication.Select(art,key);
}
void NativeRadarDetector::Place(const unsigned* pair) {
    publication.Pair(left,pair,0); publication.Pair(right,pair,0);
}
void NativeRadarDetector::Rest() {
    if (stamp && stamp != 0x7fffffff) stamp=0;
    unsigned pair[]{0,0x3f800000}; Place(pair);
    Unless(needle,0x16a259); Unless(needleBacking,0x1744b3);
}
void NativeRadarDetector::Update() {
    if (runtime.CameraMode()==2 && runtime.RegistryState()) {
        Unless(second,0x16a259); Unless(first,Held()?0x16a259:0x1744b3); Unless(camera,0x5079c8f8);
    } else {
        Unless(camera,0x16a259);
        if (Held()) {
            if (publication.Matches(second,0x1744b3)) publication.Select(second,0x16a259);
            else if (!publication.Matches(second,0x33113ac) && !publication.Matches(second,0x16a259)) publication.Select(second,0x33113ac);
            if (publication.Matches(first,0x1744b3)) publication.Select(first,0x16a259);
            else if (!publication.Matches(first,0x33113ac) && !publication.Matches(second,0x16a259)) publication.Select(first,0x33113ac);
        } else { Unless(second,0x5079c8f8); Unless(first,0x5079c8f8); }
    }
    if (!(wait>0) || Held()) { Rest(); return; }
    math::WithPrecision([&]<class Real>() {
        using N=math::Calculation;
        const N limit=wait>scales.waitFloor?N(wait):N(scales.waitFloor);
        if (!stamp || stamp==0x7fffffff) stamp=runtime.Ticks();
        const N raised=math::RoundCalculation<Real>(N(blink)+N(scales.tenth));
        blink=math::StoreCalculation32(raised);
        if (raised>1) blinkWord=0x3f800000;
        const int now=runtime.Ticks();
        const int elapsed=std::bit_cast<int>(static_cast<unsigned>(now)-static_cast<unsigned>(stamp));
        if (math::RoundCalculation<Real>(limit*N(scales.waitScale)) < math::IntegerFloatProduct<Real>(elapsed,scales.clockScale)) {
            stamp=now; blinkWord=0x3e99999a;
            const unsigned name=HashString(scales.soundName); runtime.Chime(name,0);
        }
        unsigned pair[]{blinkWord,0x3f800000}; Place(pair);
        const float degrees=math::StoreCalculation32(math::RoundCalculation<Real>(N(angle)*N(scales.degrees)));
        PublishDialTurn(needle,degrees,publication,scales);
    });
    const unsigned key=state==2?0xfa44e387:0x1744b3;
    Unless(needle,key); Unless(needleBacking,key); Unless(left,key); Unless(right,key);
}
void NativeShiftUpdater::Unless(void* const volatile& art,const char* name) {
    if (!publication.Matches(art,str::HashUpperUnsigned(name))) publication.Select(art,str::HashUpperUnsigned(name));
}
void NativeShiftUpdater::Update() {
    const int heldState=state;
    if (heldState<3 || suppressed) { publication.Mark(first); publication.Mark(second); }
    else if (heldState==3 || heldState==4) {
        Unless(first,heldState==3?text.blue:text.green); publication.Clear(first); publication.Mark(second);
    } else if (heldState==5) {
        if (heat>0.5f) { Unless(second,text.hot); publication.Mark(first); publication.Clear(second); }
        else { Unless(first,text.warm); publication.Clear(first); publication.Mark(second); }
    }
    if (shifts<=2 || pending<=0) return;
    const int heldGrade=grade;
    if (heldGrade<1 || suppressed) return;
    if (heldGrade<=4) {
        constexpr unsigned tints[]{0x2202b5b9,0x27d2dd45,0x0598b065,0xdf61b3e5};
        const unsigned tint=tints[heldGrade-1];
        publication.Field(firstTint,tint); publication.Field(secondTint,tint);
        const unsigned script=str::HashUpperUnsigned(text.grades[heldGrade-1]); publication.Select(caption,script);
    }
    publication.Mark(first); pending=0;
}
} // namespace nfs::frontend
