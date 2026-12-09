#pragma once

namespace nfs::frontend {
struct HeatLevelPublication {
    virtual ~HeatLevelPublication() = default;
    virtual void* Find(const char* package, unsigned key, unsigned kind) = 0;
    virtual void Texture(void* image, unsigned key) = 0;
    virtual void Script(void* image, unsigned key) = 0;
};
struct HeatLevelData {
    const volatile float* one;
    const volatile float* five;
    const volatile float* tenth;
    const volatile float* epsilon;
    const char* levelFormat;
    const char* ledFormat;
};
// Live numeric widget state; image references retain their external owner.
struct HeatLevelMeterState {
    union { volatile float minimum; volatile unsigned minimumWord; };
    union { volatile float maximum; volatile unsigned maximumWord; };
    union { volatile float value; volatile unsigned valueWord; };
    union { volatile float target; volatile unsigned targetWord; };
    union { volatile float previousTarget; volatile unsigned previousTargetWord; };
    void* volatile levelImage;
    void* volatile overlayImage;
    void* volatile leds[10];
    void* volatile indicatorObject;
    HeatLevelPublication* publication;
    const HeatLevelData* data;

    void Initialize();
    void SetValue(float);
    void SetTarget(float);
    void SetValueArgument(float&);
    void SetTargetArgument(float&);
    void Bind(const char*, float minimum, float maximum, float value, float target);
    void BindArguments(const char* const&, const float&, const float&, const float&, const float&);
    void Refresh();
};
#if defined(__x86_64__)
using HeatLevelMeter = HeatLevelMeterState;
#else
HeatLevelPublication& LegacyHeatLevelPublication();
const HeatLevelData& LegacyHeatLevelData();
#endif
} // namespace nfs::frontend
