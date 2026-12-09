#pragma once

namespace nfs::frontend {
struct IndicatorPublication {
    virtual ~IndicatorPublication() = default;
    virtual bool Matches(void*, unsigned script) = 0;
    virtual void Select(void*, unsigned script) = 0;
    virtual void Offset(void*, unsigned word) = 0;
    virtual void Extent(void*, float* across, float* down) = 0;
};
struct IndicatorRuntime {
    virtual ~IndicatorRuntime() = default;
    virtual unsigned UserMode() = 0;
    virtual int Ticks() = 0;
    virtual unsigned char WrongWayAlternate() = 0;
};
struct NitrousScales {
    const char* dragPackage;
    const volatile float& dragWidth;
    const volatile float& linearWidth;
};
struct NativeNitrousGauge {
    const char* volatile package;
    union { volatile float fraction; volatile unsigned fractionWord; };
    void* volatile script;
    void* volatile receiver;
    IndicatorPublication& publication;
    IndicatorRuntime& runtime;
    const NitrousScales& scales;
    void Update(); // 568330
    void SetNos(const volatile unsigned& word); // 5683A0
};
struct NativeWrongWayIndicator {
    void* volatile script;
    volatile unsigned char active;
    volatile int activeStamp, inactiveStamp;
    IndicatorPublication& publication;
    IndicatorRuntime& runtime;
    const volatile float& clockScale;
    const volatile float& delay;
    void Update(); // 568800
    void SetWrongWay(unsigned char); // 568920
};
struct HudCostCounter {
    const volatile unsigned char& enabled;
    volatile int& maximum;
    volatile int& remaining;
};
struct HudReputationCounter { volatile int& value; volatile int& remaining; };
void SetHudCostToState(HudCostCounter, int value); // 566980
void SetHudReputationCareer(HudReputationCounter, int value); // 566A40
float FirstHudExtent(void* const volatile& element, IndicatorPublication&); // 566AA0
unsigned ScaleHudField(unsigned first, unsigned second); // 566DD0
char HudGearCharacter(int); // 5687A0
#if defined(__x86_64__)
using NitrousGauge = NativeNitrousGauge;
#endif
} // namespace nfs::frontend
