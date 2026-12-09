#include "game/audio/mixer/native_mix_envelope.h"
#include "game/audio/curves/gain_curve.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include <algorithm>
#include <bit>
namespace nfs::audio {
void NativeMixEnvelope::Advance(float milliseconds,int gate) {
    if(clock==0 && gate==0) {
        level=0;progress=32767;interrupted=0;initialDb=-10000;
        return;
    }
    math::WithPrecision([&]<class Real>() {
        using math::Calculation;
        const auto r=[](Calculation value){return math::RoundCalculation<Real>(value);};
        const auto f=[](Calculation value){return math::StoreCalculation32(value);};
        const auto integer=[](Calculation value){return math::IntegerConversion::ToInt32(value);};
        clock=f(r(Calculation(clock)+milliseconds));
        // 4E3780 replaces zero duration fields with one tick before use.
        const auto ticks=[](unsigned word){return int(std::max(word&4095u,1u));};
        const Calculation attack=math::IntegerFloatProduct<Real>(ticks(record[3]),16.66667f);
        const float release=f(math::IntegerFloatProduct<Real>(ticks(record[5]),16.66667f));
        const int pan=std::int16_t(record[1]);
        const auto sample=[&](unsigned word,Calculation position) {
            return SampleGainCurve((word>>12)&15,integer(position),0);
        };
        const auto progressFrom=[&](int value){progress=pan<0?value:32767-value;};
        const unsigned kind=(record[0]>>24)&15;
        if(kind==0) {
            // SetNeedle4EA230: one attack/release pair; gate only arms the
            // common4F17F0 initial-state path, it does not hold this envelope.
            if(attack>clock)
                progressFrom(sample(record[3],r(r(Calculation(clock)*32767)/attack)));
            else {
                const Calculation gone=r(Calculation(clock)-attack);
                if(gone<release)
                    progressFrom(sample(record[5],r(32767-r(r(gone*32767)/release))));
                else {clock=0;progress=32767;}
            }
            level=integer(r(r(Calculation(32767-progress)*.00003051851f)*pan));
            return;
        }
        if(kind==1) {
            // Envelope4EA0D0: one-shot, independently of subsequent gate changes.
            const float hold=f(math::IntegerFloatProduct<Real>(ticks(record[4]),16.66667f));
            if(attack>clock)
                progressFrom(sample(record[3],r(r(Calculation(clock)*32767)/attack)));
            else if(!(r(Calculation(clock)-attack)>hold))progress=0;
            else {
                const Calculation past=r(Calculation(clock)-r(attack+hold));
                if(past<release)
                    progressFrom(sample(record[5],r(32767-r(r(past*32767)/release))));
                else {clock=0;progress=32767;}
            }
            level=integer(r(r(Calculation(32767-progress)*.00003051851f)*pan));
            return;
        }
        // AdvanceEnvelope4E9E70: held gate, interrupted attack and release latch.
        if(attack>clock) {
            if(gate==0) {
                interrupted=1;initialDb=level;clock=f(attack);return;
            }
            progressFrom(sample(record[3],r(r(Calculation(clock)*32767)/attack)));
        } else if(gate==0) {
            if(releaseStart==0)releaseStart=clock;
            if(r(Calculation(clock)-releaseStart)>release) {
                interrupted=initialDb=0;clock=releaseStart=0;progress=32767;return;
            }
            progressFrom(sample(record[5],r(32767-r(r(r(Calculation(clock)-releaseStart)*32767)/release))));
        } else if(gate==1 && !(releaseStart==0)) {
            interrupted=1;clock=releaseStart=0;initialDb=level;progress=32767;return;
        } else {
            interrupted=initialDb=0;releaseStart=0;clock=f(attack);progress=0;
        }
        Calculation value=32767-progress;
        if(interrupted) {
            value=r(value*.00003051851f);
            level=gate==0?integer(r(value*initialDb)):
                integer(r(value*(pan-initialDb)))+initialDb;
        } else level=integer(r(r(value*.000030517578125f)*pan));
    });
}

void NativeMixEnvelope::ApplyModifiers(std::span<const int> modifiers){
    for(int modifier:modifiers)level=std::bit_cast<int>(unsigned(modifier)*unsigned(level))>>15;
}
}
