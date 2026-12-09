#include "game/frontend/widgets/indicator_numeric.h"
#include "game/math/precision_arithmetic.h"
#include <bit>

namespace nfs::str { int CompareNoCase(const char*,const char*); }
namespace nfs::frontend {
void NativeNitrousGauge::Update() {
    if(!receiver) return;
    math::WithPrecision([&]<class Real>() {
        using N=math::Calculation;
        N width=175;
        if(!str::CompareNoCase(package,scales.dragPackage)) width=scales.dragWidth;
        else if(runtime.UserMode()==1) width=scales.linearWidth;
        const N product=math::RoundCalculation<Real>(N(fraction)*-width);
        const float value=math::StoreCalculation32(math::RoundCalculation<Real>(product+width));
        publication.Offset(receiver,std::bit_cast<unsigned>(value));
    });
}
void NativeNitrousGauge::SetNos(const volatile unsigned& word) {
    unsigned key;
    if(std::bit_cast<float>(static_cast<unsigned>(word))<=0) key=0x1744b3;
    else if(std::bit_cast<float>(static_cast<unsigned>(word))<fraction) key=0x3826a28;
    else key=0x77031c70;
    if(!publication.Matches(script,key)) publication.Select(script,key);
    // The original copies the incoming stack word after the script callbacks.
    // Its comparison quiets an SNaN only in the x87 temporary, not this cell.
    fractionWord=word;
}
void NativeWrongWayIndicator::SetWrongWay(unsigned char value) {
    if(active==value) return;
    const int now=runtime.Ticks();
    if(value) {activeStamp=now;inactiveStamp=0;}
    else {inactiveStamp=now;activeStamp=0;}
    active=value;
}
void NativeWrongWayIndicator::Update() {
    math::WithPrecision([&]<class Real>() {
        const bool running=active!=0;
        const int held=running?activeStamp:inactiveStamp;
        if(!held || held==0x7fffffff) return;
        const int now=runtime.Ticks();
        const int stamp=running?activeStamp:held;
        const int elapsed=std::bit_cast<int>(static_cast<unsigned>(now)-static_cast<unsigned>(stamp));
        if(!(math::IntegerFloatProduct<Real>(elapsed,clockScale)>=math::Calculation(delay))) return;
        unsigned key;
        if(running) { activeStamp=0; key=runtime.WrongWayAlternate()?0x908e787e:0x47510b1e; }
        else { inactiveStamp=0; key=0x16a259; }
        if(!publication.Matches(script,key)) publication.Select(script,key);
    });
}
void SetHudCostToState(HudCostCounter counter,int value) {
    if(!counter.enabled) return;
    if(value>counter.maximum) {counter.maximum=value;counter.remaining=120;}
    else if(!value) counter.maximum=0;
}
void SetHudReputationCareer(HudReputationCounter counter,int value) {
    if(counter.value!=value) {counter.value=value;counter.remaining=120;}
}
float FirstHudExtent(void* const volatile& element,IndicatorPublication& publication) {
    float across,down;
    publication.Extent(element,&across,&down);
    volatile math::Calculation loaded=across;
    return math::StoreCalculation32(loaded);
}
unsigned ScaleHudField(unsigned first,unsigned second) {return (second+first*2u)*2u;}
char HudGearCharacter(int value) {return value>=2&&value<=9?static_cast<char>('1'+value-2):value==0?'R':'N';}
} // namespace nfs::frontend
