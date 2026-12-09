#if defined(__x86_64__)
#include "game/ai/pursuit/pursuit_speed_history.h"
#include "game/math/calculation.h"
#include "game/math/scalar/integer_conversion.h"
#include <bit>
namespace nfs::ai {
namespace {
float Value(const volatile unsigned& value){return std::bit_cast<float>(unsigned(value));}
unsigned Bits(float value){return std::bit_cast<unsigned>(value);}
template<class Real> unsigned Intervals(Real value){
    const float rounded=float(value);const int truncated=math::IntegerConversion::ToInt32(value);
    Real whole=Real(truncated);if(whole>rounded)whole-=1.f;
    return unsigned(math::IntegerConversion::ToInt32(whole));
}
}
// Original410D70/410E80: retain all binary32 sample/time publications and
// sixteen-entry wrap. The actual argument cells remain volatile/aliasable.
void PursuitSpeedHistory::RecordSample(unsigned step,math::Calculation inverse,const volatile unsigned& value) {
    math::WithPrecision([&]<class Real>{const unsigned next=(cursor+1)&15u;const Real before=Value(currentValue);
        const Real count=Real(math::Calculation(step));cursor=next;
        samples[next]=Bits(float(before+((count*.125f-Value(carriedTime))*Real(inverse))*(Real(Value(value))-before)));});
}
unsigned PursuitSpeedHistory::RecordDue(const volatile unsigned& value,const volatile unsigned& elapsed) {
    return math::WithPrecision([&]<class Real>{
        const unsigned due=Intervals((Real(Value(elapsed))+Value(carriedTime))*8.f);
        if(due){const Real inverse=Real(1.f)/Value(elapsed);for(unsigned step=1;step<=due;++step)RecordSample(step,inverse,value);}
        const Real spent=Real(math::Calculation(due))*.125f;const unsigned word=value;currentValue=word;
        carriedTime=Bits(float((Real(Value(elapsed))-spent)+Value(carriedTime)));return word;});
}
math::Calculation PursuitSpeedHistory::SampleRecent(const volatile unsigned& back) const {
    return math::WithPrecision([&]<class Real>()->math::Calculation{const Real latest=Value(samples[cursor&15u]);
        return latest+((Real(Value(carriedTime))-Value(back))/Value(carriedTime))*(Real(Value(currentValue))-latest);});
}
math::Calculation PursuitSpeedHistory::SampleInterval(unsigned intervals,unsigned newest,const volatile unsigned& back) const {
    return math::WithPrecision([&]<class Real>()->math::Calculation{const unsigned older=(newest-intervals)&15u,newer=(older+1)&15u;
        const Real first=Value(samples[older]);return first+(Real(Value(samples[newer]))-first)*((Real(math::Calculation(intervals))*.125f-Value(back))+Value(carriedTime))*8.f;});
}
math::Calculation PursuitSpeedHistory::SampleBack(const volatile unsigned& back) const {
    return math::WithPrecision([&]<class Real>()->math::Calculation{
        if(Value(back)<Value(carriedTime)){
            if(Value(carriedTime)<0.0001f)return Value(currentValue);
            return SampleRecent(back);
        }
        const unsigned intervals=Intervals((Real(Value(back))-Value(carriedTime))*8.f)+1;
        const unsigned newest=cursor;
        if(intervals>=16)return Value(samples[(newest+1)&15u]);
        return SampleInterval(intervals,newest,back);});
}
unsigned PursuitHistoryRecordEntry(PursuitSpeedHistory* h,unsigned value,unsigned elapsed){return h->RecordDue(value,elapsed);}
math::Calculation PursuitHistorySampleEntry(const PursuitSpeedHistory* h,unsigned back){return h->SampleBack(back);}
}
#endif
