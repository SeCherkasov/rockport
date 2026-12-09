#pragma once
#include "game/render/lighting/outer_flare.h"
#include "game/car/render/car_headlight_projection_native.h"
namespace nfs::car {
    struct CarFlareView {
        const volatile int* ownerKind;
        const float* minimum;
        const float* maximum;
        volatile float blinkOffset,radius;
        const volatile int* kindSlot;
        const unsigned char* kindTable;
        volatile unsigned on,broken;
        volatile float reflectionHeight;
        render::FlareLink head;
        volatile int trailEnabled,historySlot;
        float historyMatrices[3][16];
        float historyPositions[3][4];
    };
    struct FlareFrameArena {
        unsigned char* volatile cursor;
        const unsigned char* limit;
        volatile unsigned overflowFlag,overflowBytes;
        void* Take(unsigned bytes);
    };
    struct PoliceFlareTuning {
        const volatile float& multiplier;
        const volatile float& scale;
        const volatile int& period;
        volatile int& flickerCounter;
        volatile int& lampCounter;
        const volatile float& swingPeriod;
        const volatile float& phasePeriod;
        const volatile float& redPhase;
        const volatile float& bluePhase;
        const volatile float& whiteAmplitude;
        const volatile float* levels;
    };
    // Resolve the authored police markers through the same numeric owner as 0x742950.
    // Colour levels carry between markers; the white strobe uses marker order.
    bool ResolvePoliceFlare(PoliceFlareTuning&,unsigned name,float seconds,int index,
                           float& red,float& blue,float& white,float& level);
    struct CarFlareServices {

        virtual void DynamicLight(unsigned index,float red,float green,float blue,float size,const float* point)=0;
        virtual void RestoreLight(unsigned index)=0;
        virtual ~CarFlareServices()=default;
    };
    struct CarFlareEnvironment {
        render::FlareEnvironment& flare;
        FlareFrameArena& arena;
        CarFlareServices& services;
        CarHeadlightEnvironment& headlights;
        PoliceFlareTuning& police;
        const volatile float& elapsedSeconds;
        const volatile int& cameraMode;
        const volatile float& modePixelScale;
        const volatile int& cinematic;
        const volatile int* forcedFlags;
        const volatile unsigned char& overrideLight;
        const float* lightPositionOffset;
        const volatile float& lightSize;
        const volatile unsigned& lightIndex;
    };
    struct CarFlareArguments {
        render::SceneView* volatile view;
        const float* volatile place;
        const void* volatile pose;
        volatile int flags,headlights,filter;
    };
    class CarFlareRenderer final {
        public:static void Render(CarFlareEnvironment&,CarFlareView&,CarFlareArguments&);
    };
}
