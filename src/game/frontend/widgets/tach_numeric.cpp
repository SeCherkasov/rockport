#include "game/frontend/widgets/tach_numeric.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/f32_nan_selection.h"
#include <bit>
#include <cmath>

namespace nfs::frontend {
namespace {
using N=math::Calculation;
template<class Real> N Memory(N a,float b,char operation) {
    N value;
    switch(operation) {
    case '/': value=a/N(b); break;
    case '*': value=a*N(b); break;
    case '+': value=a+N(b); break;
    default: value=a-N(b); break;
    }
    value=math::RoundCalculation<Real>(value);
#if defined(__x86_64__)
    if(std::isnan(a)&&std::isnan(b)) value=std::bit_cast<float>(math::SelectLoadedFloatNaN(
        std::bit_cast<unsigned>(static_cast<float>(a)),std::bit_cast<unsigned>(b),std::bit_cast<unsigned>(static_cast<float>(value))));
#endif
    return value;
}
float Step(float rpm,const TachScales& scales) {
    for(unsigned i=0;i<3;++i) if(rpm<*scales.steps[i]) return *scales.steps[i];
    return *scales.steps[3];
}
int Gear(int gear) { return gear>=2&&gear<=9 ? '1'+gear-2 : gear==0?'R':'N'; }
void Update(TachometerState& t,bool drag) {
    math::WithPrecision([&]<class Real>() {
        float across=0,down=0,carried=0,extent=0;
        if(t.runtime.UserMode()==1) {
            if(!drag) t.publication.Origin(t.needle,&carried,&extent);
            const float ratio=math::StoreCalculation32(Memory<Real>(Memory<Real>(N(t.reading),t.scaleRpm,'/'),t.width,'*'));
            void* const measured=t.needle;
            t.publication.Extent(measured,&across,&down);
            t.publication.SetExtent(measured,std::bit_cast<unsigned>(ratio),std::bit_cast<unsigned>(down));
            void* const placed=t.needle;
            if(drag) carried=t.lift;
            t.publication.Origin(placed,&across,&extent);
            t.publication.Place(placed,carried,extent);
            t.publication.Select(t.needle,t.reading>=t.redline?0x61d30442:0x1744b3);
        } else {
            const float angle=math::StoreCalculation32(TachometerNeedleAngle(t.reading,t.scaleRpm,drag,t.scales));
            PublishDialTurn(t.needle,angle,t.publication,t.turn);
        }
    });
    FEColorChannels opaque,translucent;
    void* const label=t.label;
    if(label) {
        if(drag) { opaque.AssignPacked(0xffffffff); translucent.AssignPacked(0x88ffffff); }
        const int character=Gear(t.gear);
        t.publication.Character(drag?t.label:label,t.scales.gearFormat,character);
        if(drag || t.runtime.UserMode()!=1) {
            if(!drag) { opaque.AssignPacked(0xff000000); translucent.AssignPacked(0x88000000); }
            const unsigned packed=(t.dim?translucent:opaque).PackClamped();
            t.publication.PackedColor(t.label,packed);
        }
    }
    if(!drag) {
        const unsigned key=t.launchState>=2?0x2ddc8f0:0x1744b3;
        if(!t.publication.Matches(t.launch,key)) t.publication.Select(t.launch,key);
    }
    const bool wide=t.wide!=0,standing=t.standing!=0;
    if(wide==standing) return;
    t.standing=wide;
    t.publication.ReadColor(t.needle,&opaque);
    const unsigned packed=opaque.PackClamped();
    t.publication.PackedColor(t.needle,~packed|0xff000000);
}
}
math::Calculation TachometerNeedleAngle(float reading,float limit,bool drag,const TachScales& scales) {
    return math::WithPrecision([&]<class Real>() -> N {
        N value=Memory<Real>(N(reading),Step(limit,scales),'/');
        if(value<0) value=0; else if(value>1) value=1;
        if(drag) return Memory<Real>(Memory<Real>(value,scales.dragSweep,'*'),scales.dragBias,'-');
        value=Memory<Real>(Memory<Real>(value,scales.sweep,'*'),scales.base,'+');
        if(value>360) value=math::RoundCalculation<Real>(value-360);
        if(value<0) value=math::RoundCalculation<Real>(360-value);
        return value;
    });
}
void NativeTachometer::Update() { frontend::Update(*this,false); }
void NativeDragTachometer::Update() { frontend::Update(*this,true); }
void NativeTurboGauge::Update() {
    if(!dirty) return;
    dirty=0;
    const bool drag=runtime.DragRace();
    const float degrees=math::WithPrecision([&]<class Real>() {
        const N scaled=Memory<Real>(Memory<Real>(N(boost),scales.boostOffset,'-'),scales.boostScale,'*');
        const N angle=drag?Memory<Real>(Memory<Real>(scaled,scales.boostDragSweep,'*'),scales.boostDragBias,'+'):
            Memory<Real>(Memory<Real>(scaled,scales.boostSweep,'*'),scales.boostBias,'-');
        return math::StoreCalculation32(-angle);
    });
    PublishDialTurn(needle,degrees,publication,turn);
}
} // namespace nfs::frontend
