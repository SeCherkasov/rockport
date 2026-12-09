#if defined(__x86_64__)
#include "game/audio/vehicle/shift_sound_controller.h"
#include "game/math/geometry/legacy_geometry.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/math/precision_arithmetic.h"
#include <bit>
#include <cmath>
#include <cstring>
namespace nfs::math
{
    void Evaluate_5ce2b0(const void*,unsigned,float*);
}
namespace nfs::audio
{
    namespace
    {
        using Wide=math::Calculation;
        Wide Round(Wide v)
        {
            return math::WithPrecision([&]<class Real>()
            {
                return math::RoundCalculation<Real>(v);
            });
        }
        Wide IntegerProduct(int v,float f)
        {
            return math::WithPrecision([&]<class Real>()
            {
                return math::IntegerFloatProduct<Real>(v,f);
            });
        }
        float Store32(Wide v)
        {
            return math::StoreCalculation32(v);
        }
        unsigned Bits(Wide v)
        {
            return std::bit_cast<unsigned>(Store32(v));
        }
        float Float(unsigned v)
        {
            return std::bit_cast<float>(v);
        }
        template<class T>T Read(const void*p,unsigned o)
        {
            T v;
            std::memcpy(&v,static_cast<const char*>(p)+o,sizeof v);
            return v;
        }
        int ToInt(Wide v)
        {
            return math::IntegerConversion::ToInt32(v);
        }
        Wide UnsignedValue(unsigned v)
        {
            const int i=std::bit_cast<int>(v);
            return i<0?Round(Wide(i)+Wide(0x1p32f)):Wide(i);
        }
        Wide UnsignedProduct(unsigned value, float factor)
        {
            const int signedValue = std::bit_cast<int>(value);
            // Positive FILD inputs retain all 31 bits until multiplication.
            // The unsigned repair for negative inputs already rounds at FADD.
            return signedValue >= 0 ? IntegerProduct(signedValue, factor)
                                    : Round(UnsignedValue(value) * Wide(factor));
        }
        float Cap(float v,float low,float high)
        {
            const float larger=v>low?v:low;
            return high<larger?high:larger;
        }
        Wide Level(ShiftSoundVoice* v)
        {
            return v->services->EngineLevel(*v->engine);
        }
        Wide Rpm(ShiftSoundVoice*v)
        {
            return v->services->VoiceRpm(*v);
        }
        Wide VoiceLevel(ShiftSoundVoice*v)
        {
            return v->services->VoiceLevel(*v);
        }
        void ResetRamp(ShiftSoundRamp&r)
        {
            r.Reset();
        }
        void Flat(ShiftSoundRamp&r,float v,float length,int shape=0)
        {
            r.duration=length;
            r.to=v;
            r.from=v;
            r.value=v;
            r.shape=shape;
            r.complete=0;
            r.elapsed=0;
        }
    }
    ShiftSoundController* ShiftSoundController::Construct()
    {
        base.services->Initialize(base);
        channel=0;
        ResetRamp(levelRamp);
        ResetRamp(rpmRamp);
        ResetRamp(engageRamp);
        graph.points=graphPoints;
        graph.count=7;
        lastThrottleTick=0;
        ResetRamp(postLevelRamp);
        ResetRamp(postPitchRamp);
        ResetRamp(rpmFallRamp);
        pattern=nullptr;
        return this;
    }
    void ShiftSoundController::Destroy()
    {
        base.services->Destroy(base);
    }
    int ShiftSoundController::IsActive()const
    {
        return state!=0;
    }
    void ShiftSoundController::PublishRanges()
    {
        base.output[0]=state==1?0x7fff:0;
        base.output[1]=enteredState==2?0x7fff:0;
        base.output[2]=(state>=4&&state<=7)?0x7fff:0;
    }
    void ShiftSoundController::AttachSource(unsigned* source)
    {
        base.services->Attach(base,source);
        channel=base.car->channel;
        pattern=base.car->pattern;
        channelParity=channel%2;
    }
    void ShiftSoundController::Reset()
    {
        ClearPostEffects();
        state=enteredState=0;
        timeoutActive=neutral=throttleRaised=0;
        unk_5c=1;
        deadline=0;
        stamp=0;
        channelParity=0;
        unk_30=unk_2f=0;
        lastThrottleTick=0;
    }
    void ShiftSoundController::ClearPostEffects()
    {
        postActive=postPitch=postLevel=0;
        postPitchTarget=unk_48=unk_4c=postLevelTarget=0;
    }
    void ShiftSoundController::FinishShift()
    {
        ClearPostEffects();
        state=enteredState=0;
    }
    ShiftSoundEngine* ShiftSoundController::EngineState()const
    {
        return voice->engine;
    }
    const void* ShiftSoundController::PatternLayout()const
    {
        return pattern->layout;
    }
    void ShiftSoundController::StartRamp(ShiftSoundRamp&r,unsigned from,unsigned to,unsigned length,unsigned shape)
    {
        r.Initialize(from,to,std::bit_cast<int>(length),shape);
    }
    void ShiftSoundController::FillGraph(void* source,float*out,int count,float first,float second)
    {
        if(count<=0)return;
        const float span=Store32(count-1);
        float sample[4];
        for(int i=0;i<count;++i)
        {
            const float position=Store32(Round(Wide(i)/span));
            math::Evaluate_5ce2b0(source,Bits(position),sample);
            out[i*2]=Store32(Round(Wide(sample[0])*first));
            out[i*2+1]=Store32(Round(Wide(sample[1])*second));
        }
    }
    void ShiftSoundController::Retune(float key)
    {
        const Wide value=Round(math::InterpolateKeyedTable(&graph,key)+Wide(referenceRpm));
        const unsigned target=Bits(Cap(Store32(value),1000,10000));
        StartRamp(rpmRamp,target,target,0,0);
    }
    void ShiftSoundController::BeginUpShift()
    {
        FinishShift();
        if(EngineState()->rpm<3000)return;
        state=enteredState=1;
        const float fresh=voice->latestRpm;
        initialRpm=fresh;
        const unsigned previous=std::bit_cast<unsigned>(voice->previousRpm);
        voice->previousRpm=fresh;
        voice->latestRpm=Float(previous);
        voice->averageRpm=Store32(Round(Round(Wide(fresh)*Float(0x3d4ccccd))+Round(Wide(voice->averageRpm)*Float(0x3f733333))));
        stamp=environment->clockWord;
        FillGraph(const_cast<float*>(pattern->disengageCurves),graphPoints,7,pattern->disengagePairs[1],pattern->disengagePairs[0]);
        elapsedMilliseconds=0;
        curveIndex=0;
        referenceRpm=static_cast<unsigned short>(ToInt(initialRpm));
        Flat(rpmRamp,initialRpm,Float(0x3c23d70a));
        Flat(engageRamp,0,Float(0x3a83126f));
        const float level=Store32(Level(voice));
        Flat(levelRamp,level,Float(0x3dcccccd));
        levelRamp.to=0;
        Wide summed=pattern->disengagePairs[1];
        if(pattern->disengageCount!=1)summed=Round(Wide(pattern->disengagePairs[3])+Wide(pattern->disengagePairs[1]));
        const float carried=Store32(summed);
        const int extra=pattern->lastPair[1];
        const Wide scaled=IntegerProduct(ToInt(Round(Wide(extra)+carried)),Float(0x3a83126f));
        Flat(rpmFallRamp,initialRpm,Store32(scaled),5);
        if(!(scaled>0))rpmFallRamp.duration=Float(0x3c23d70a);
        rpmFallRamp.to=Store32(Round(Wide(initialRpm)-1200));
        timeoutActive=1;
        unk_5c=1;
        upStarted=1;
        deadline=Store32(Round(Wide(Float(environment->clockWord))+Read<float>(PatternLayout(),0x34)));
    }
    void ShiftSoundController::BeginDownShift()
    {
        if(EngineState()->gear==1)return;
        ClearPostEffects();
        state=enteredState=4;
        const float arrived=voice->latestRpm;
        const unsigned displaced=std::bit_cast<unsigned>(voice->previousRpm);
        initialRpm=arrived;
        voice->previousRpm=arrived;
        voice->latestRpm=Float(displaced);
        voice->averageRpm=Store32(Round(Round(Wide(voice->averageRpm)*Float(0x3f733333))+Round(Wide(arrived)*Float(0x3d4ccccd))));
        stamp=environment->clockWord;
        const float answer=Store32(Level(voice));
        Flat(levelRamp,answer,Float(0x3d4ccccd));
        levelRamp.to=0;
        const Wide difference=Round(Wide(initialRpm)-UnsignedValue(Read<unsigned>(PatternLayout(),0x44)));
        const float narrowed=Store32(difference);
        const float target=difference>1000?(10000<narrowed?10000:narrowed):1000;
        const Wide rate=IntegerProduct(Read<int>(PatternLayout(),0x3c),Float(0x3a83126f));
        Flat(rpmRamp,initialRpm,Store32(rate));
        if(rate<=0)rpmRamp.duration=Float(0x3c23d70a);
        rpmRamp.to=target;
        Flat(engageRamp,0,Float(0x3a83126f));
        deadline=Store32(Round(Wide(Float(environment->clockWord))+Read<float>(PatternLayout(),0x10)));
        if(EngineState()->rpm>3000)timeoutActive=1;
        unk_5c=0;
    }
    void ShiftSoundController::AdvanceLevel(unsigned step)
    {
        const unsigned mode=unsigned(state)-1;
        if(mode>6)return;
        if(mode==1||mode==2||mode==6)
        {
            const float rounded=Store32(Level(voice));
            levelRamp.to=rounded;
            levelRamp.Advance(step);
            if(levelRamp.complete)levelRamp.value=rounded;
        }
        else levelRamp.Advance(step);
    }
    void ShiftSoundController::AdvanceRpm(unsigned step)
    {
        if(!rpmFallRamp.complete)
        {
            const float pitch=EngineState()->rpm;
            rpmFallRamp.to=pitch;
            rpmFallRamp.Advance(step);
            if(rpmFallRamp.complete)rpmFallRamp.value=pitch;
        }
        const unsigned mode=unsigned(state)-1;
        if(mode>6)return;
        if(mode==2||mode==6)
        {
            const float pitch=EngineState()->rpm;
            rpmRamp.to=pitch;
            rpmRamp.Advance(step);
            if(rpmRamp.complete)rpmRamp.value=pitch;
        }
        else rpmRamp.Advance(step);
    }
    void ShiftSoundController::AdvancePostEffects(unsigned step)
    {
        if(!postActive)return;
        postLevelRamp.Advance(step);
        postPitchRamp.Advance(step);
        if(postLevelRamp.complete)
        {
            FinishShift();
            return;
        }
        postLevel=ToInt(postLevelRamp.value);
        postLevelTarget=Read<unsigned>(PatternLayout(),0x50);
        postPitch=ToInt(postPitchRamp.value);
        postPitchTarget=Read<unsigned>(PatternLayout(),0x40);
    }
    void ShiftSoundController::SeedPostEffects()
    {
        const int mode=EngineState()->gear;
        if(mode>=7)return;
        float factor=1;
        if(mode==3)factor=Float(0x3f59999a);
        if(mode==4)factor=Float(0x3f333333);
        if(mode==5)factor=Float(0x3f0ccccd);
        if(mode==6)factor=Float(0x3e99999a);
        postActive=1;
        const Wide total=UnsignedProduct(Read<unsigned>(PatternLayout(),0x18),factor);
        const Wide step=IntegerProduct(Read<int>(PatternLayout(),0x28),Float(0x3a83126f));
        Flat(postLevelRamp,Store32(total),Store32(step));
        if(step<=0)postLevelRamp.duration=Float(0x3c23d70a);
        postLevelRamp.to=0;
        const Wide second=UnsignedValue(Read<unsigned>(PatternLayout(),0x1c));
        const Wide secondStep=IntegerProduct(Read<int>(PatternLayout(),0x54),Float(0x3a83126f));
        Flat(postPitchRamp,Store32(second),Store32(secondStep));
        if(secondStep<=0)postPitchRamp.duration=Float(0x3c23d70a);
        postPitchRamp.to=0;
    }
    void ShiftSoundController::Engage(unsigned step)
    {
        state=enteredState=2;
        FillGraph(const_cast<float*>(pattern->engageCurve),graphPoints,7,pattern->engagePair[1],pattern->engagePair[0]);
        elapsedMilliseconds=0;
        referenceRpm=static_cast<unsigned short>(ToInt(EngineState()->rpm));
        Retune(0);
        const int gap=std::bit_cast<int>(unsigned(base.car->gearGap)-2u);
        const unsigned index=gap>0?unsigned(gap>3?3:gap):0;
        const unsigned length=environment->gapLengths[index];
        const unsigned level=Bits(Level(voice));
        const unsigned scaled=Bits(Round(Level(voice)*environment->gapLevels[index]));
        StartRamp(levelRamp,scaled,level,length,0);
        StartRamp(engageRamp,Read<unsigned>(PatternLayout(),0x14),0,Read<unsigned>(PatternLayout(),0x24),0);
        SeedPostEffects();
        AdvancePostEffects(step);
        engaged=1;
    }
    void ShiftSoundController::Disengage(unsigned step,float scaled,float elapsed)
    {
        if(!(elapsed>curveDuration))
        {
            Retune(elapsed);
            return;
        }
        const unsigned stage=++curveIndex;
        if(stage>=pattern->disengageCount)
        {
            Engage(step);
            return;
        }
        const short*pair=pattern->disengagePairs+2*curveIndex;
        FillGraph(const_cast<float*>(pattern->disengageCurves)+stage*16,graphPoints,7,pair[1],pair[0]);
        elapsedMilliseconds=scaled;
        referenceRpm=static_cast<unsigned short>(ToInt(rpmRamp.value));
        Retune(scaled);
    }
    void ShiftSoundController::BeginRpmRise()
    {
        if(!rpmRamp.complete)return;
        state=enteredState=5;
        int length=Read<int>(PatternLayout(),0x20);
        if(EngineState()->gear<3)length=ToInt(IntegerProduct(length,Float(0x3f333333)));
        const float gate=Rpm(voice)<1500?0:1;
        const Wide rpm=Round(UnsignedValue(Read<unsigned>(PatternLayout(),0x4c))*gate);
        const unsigned target=Bits(Cap(Store32(Round(rpm+EngineState()->rpm)),1000,10000));
        const unsigned from=Bits(Rpm(voice));
        StartRamp(rpmRamp,from,target,unsigned(length),5);
        const unsigned volume=Bits(Round(Wide(environment->downVolume)*gate));
        const unsigned fade=environment->downFade;
        const unsigned level=Bits(VoiceLevel(voice));
        StartRamp(levelRamp,level,volume,fade,0);
    }
    void ShiftSoundController::BeginRpmFall()
    {
        if(!rpmRamp.complete)return;
        state=enteredState=6;
        int length=Read<int>(PatternLayout(),0x30);
        if(EngineState()->gear<3&&channel<=1)length=ToInt(IntegerProduct(length,Float(0x3f333333)));
        const float gate=Rpm(voice)<1500?0:1;
        const Wide now=Rpm(voice);
        const unsigned target=Bits(Round(now-Round(UnsignedValue(*pattern->downFallRpm)*gate)));
        const unsigned from=Bits(Rpm(voice));
        StartRamp(rpmRamp,from,target,unsigned(length),0);
        const unsigned volume=Bits(Round(Wide(environment->downVolume)*gate));
        StartRamp(levelRamp,volume,0,environment->downFade,0);
    }
    void ShiftSoundController::Settle()
    {
        if(!rpmRamp.complete)return;
        state=enteredState=7;
        const float idle=EngineState()->rpm;
        const Wide spread=Round(Round(Rpm(voice)-idle)*Read<float>(PatternLayout(),0x2c));
        const unsigned to=std::bit_cast<unsigned>(EngineState()->rpm);
        const int length=ToInt(Cap(Store32(std::fabs(spread)),0,800));
        const unsigned from=Bits(Rpm(voice));
        StartRamp(rpmRamp,from,to,unsigned(length),5);
        const unsigned level=Bits(Level(voice));
        StartRamp(levelRamp,0,level,0x3c,0);
    }
    void ShiftSoundController::WatchThrottle(ShiftSoundEngine* engine)
    {
        const int now=environment->worldTicks;
        const int elapsed=std::bit_cast<int>(unsigned(now)-unsigned(lastThrottleTick));
        const Wide since=IntegerProduct(elapsed,0.00025f);
        if(!(environment->throttleGuard&1))
        {
            environment->throttleGuard|=1;
            environment->previousThrottle=engine->throttle;
        }
        bool raised=false;
        if(engine->throttle>=1&&!throttleRaised&&since>1&&environment->previousThrottle==0&&voice->services->ThrottleSpeed(*engine)>5)
        {
            throttleRaised=1;
            raised=true;
        }
        if(!raised&&throttleRaised)
        {
            lastThrottleTick=now;
            if(engine->throttle==0)throttleRaised=0;
        }
        environment->previousThrottle=engine->throttle;
    }
    void ShiftSoundController::UpdateState(unsigned word)
    {
        if(Float(environment->clockWord)>deadline&&timeoutActive)
        {
            expired=1;
            timeoutActive=0;
        }
        neutral=EngineState()->gear==0;
        auto*engine=base.car->throttleEngine;
        if(engine->disableThrottleWatch==0)WatchThrottle(engine);
        const int oldState=state;
        enteredState=0;
        if(oldState==0)return;
        AdvanceRpm(word);
        AdvanceLevel(word);
        engageRamp.Advance(word);
        AdvancePostEffects(word);
        const Wide wide=Round(Wide(Float(word))*1000);
        const float scaled=Store32(wide);
        const float elapsed=Store32(Round(wide+elapsedMilliseconds));
        elapsedMilliseconds=elapsed;
        switch(state)
        {
            case 1:Disengage(word,scaled,elapsed);
            return;
            case 2:if(elapsed>curveDuration)
            {
                state=enteredState=3;
                return;
            }
            referenceRpm=static_cast<unsigned short>(ToInt(EngineState()->rpm));
            Retune(elapsed);
            return;
            case 3:if(!(postLevelRamp.complete&&postPitchRamp.complete)&&postActive)return;
            FinishShift();
            return;
            case 4:BeginRpmRise();
            return;
            case 5:BeginRpmFall();
            return;
            case 6:Settle();
            return;
            case 7:if(rpmRamp.complete)FinishShift();
            return;
            default:return;
        }
    }
    void ShiftSoundController::Update(unsigned step)
    {
        unk_30=unk_2f=expired=upStarted=engaged=0;
        if(EngineState()->gear>EngineState()->previousGear)BeginUpShift();
        else if(EngineState()->gear<EngineState()->previousGear)BeginDownShift();
        UpdateState(step);
    }
}
#endif
