#pragma once
#include "game/audio/curves/interpolation_line.h"
#include "game/math/calculation.h"
namespace nfs::audio
{
    using ShiftSoundRamp=InterpolationLine;
    struct ShiftSoundEngine
    {
        float rpm;
        float throttle;
        int gear;
        int previousGear;
        int disableThrottleWatch;
    };
    struct ShiftSoundVoice;
    struct ShiftSoundSourceServices
    {
        virtual math::Calculation EngineLevel(ShiftSoundEngine&)=0;
        virtual math::Calculation VoiceRpm(ShiftSoundVoice&)=0;
        virtual math::Calculation VoiceLevel(ShiftSoundVoice&)=0;
        virtual math::Calculation ThrottleSpeed(ShiftSoundEngine&)=0;
        virtual ~ShiftSoundSourceServices()=default;
    };
    struct ShiftSoundVoice
    {
        ShiftSoundEngine* engine;
        float previousRpm;
        float latestRpm;
        float averageRpm;
        ShiftSoundSourceServices* services;
    };
    // Attribute records are borrowed, resolved resources. Curves contain sixteen
    // binary32 control words; each pair contains its original two signed shorts.
    struct ShiftSoundPattern
    {
        const void* layout;
        const float* disengageCurves;
        const short* disengagePairs;
        unsigned disengageCount;
        const float* engageCurve;
        const short* engagePair;
        const unsigned* downFallRpm;
        const short* lastPair;
    };
    struct ShiftSoundCar
    {
        ShiftSoundEngine* throttleEngine;
        int gearGap;
        int channel;
        ShiftSoundPattern* pattern;
    };
    struct ShiftSoundBase;
    struct ShiftSoundBaseServices
    {
        virtual void Initialize(ShiftSoundBase&)=0;
        virtual void Attach(ShiftSoundBase&,unsigned*)=0;
        virtual void Destroy(ShiftSoundBase&)=0;
        virtual ~ShiftSoundBaseServices()=default;
    };
    struct ShiftSoundBase
    {
        int* output;
        ShiftSoundCar* car;
        ShiftSoundBaseServices* services;
    };
    struct ShiftSoundEnvironment
    {
        const volatile unsigned& clockWord;
        const volatile int& worldTicks;
        volatile unsigned char& throttleGuard;
        volatile float& previousThrottle;
        const volatile float* gapLevels;
        // Four live policy values.
        const volatile unsigned* gapLengths;
        const volatile float& downVolume;
        const volatile unsigned& downFade;
    };
    struct __attribute__((may_alias)) ShiftSoundController
    {
        ShiftSoundBase base;
        unsigned char unk_20[4];
        int channel;
        ShiftSoundVoice* voice;
        unsigned char expired;
        unsigned char upStarted;
        unsigned char engaged;
        unsigned char unk_2f;
        unsigned char unk_30;
        unsigned char neutral;
        unsigned char throttleRaised;
        unsigned char unk_33;
        ShiftSoundPattern* pattern;
        int state;
        int enteredState;
        int postPitch;
        unsigned postPitchTarget;
        unsigned unk_48;
        unsigned unk_4c;
        int postLevel;
        unsigned postLevelTarget;
        unsigned char timeoutActive;
        unsigned char unk_59[3];
        int unk_5c;
        float deadline;
        unsigned stamp;
        float initialRpm;
        ShiftSoundRamp levelRamp;
        ShiftSoundRamp rpmRamp;
        ShiftSoundRamp engageRamp;
        struct Graph
        {
            void* points;
            unsigned count;
        }
        graph;
        // The final graph pair shares the duration and the word at 0xFC.
        union
        {
            float graphPoints[14];
            struct
            {
                float unk_c8[12];
                float curveDuration;
                unsigned unk_fc;
            };
        };
        float elapsedMilliseconds;
        unsigned char curveIndex;
        unsigned char unk_105;
        unsigned short referenceRpm;
        int lastThrottleTick;
        int channelParity;
        ShiftSoundRamp postLevelRamp;
        ShiftSoundRamp postPitchRamp;
        int postActive;
        ShiftSoundRamp rpmFallRamp;
        ShiftSoundEnvironment* environment;
        ShiftSoundController* Construct();
        void Destroy();
        int IsActive() const;
        void PublishRanges();
        void AttachSource(unsigned* source);
        void Reset();
        void ClearPostEffects();
        void FinishShift();
        void BeginUpShift();
        void BeginDownShift();
        void AdvanceRpm(unsigned step);
        void AdvanceLevel(unsigned step);
        void AdvancePostEffects(unsigned step);
        void SeedPostEffects();
        void Update(unsigned step);
        void UpdateState(unsigned step);
        static void FillGraph(void* source, float* out, int count, float first, float second);
    private:
        void StartRamp(ShiftSoundRamp& ramp, unsigned from, unsigned to, unsigned length,
                       unsigned shape);
        void Retune(float key);
        void WatchThrottle(ShiftSoundEngine* engine);
        void Engage(unsigned step);
        void Disengage(unsigned step, float scaled, float elapsed);
        void BeginRpmRise();
        void BeginRpmFall();
        void Settle();
        ShiftSoundEngine* EngineState() const;
        const void* PatternLayout() const;
    };
}
