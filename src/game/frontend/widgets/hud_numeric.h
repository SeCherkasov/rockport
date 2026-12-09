#pragma once

namespace nfs::race { struct RaceTypeView; }
namespace nfs::frontend {

struct HudRuntime {
    virtual ~HudRuntime() = default;
    virtual const volatile unsigned char& SpeedUnits() = 0;
    virtual const char* FindText(unsigned key) = 0;
    virtual const race::RaceTypeView* CurrentRace(bool guardSession) = 0;
};

struct HudPublication {
    virtual ~HudPublication() = default;
    virtual void Integer(void* element, int value) = 0;
    virtual void Text(void* element, const char* value) = 0;
    virtual void Format(void* element, const char* format) = 0;
    virtual void Visibility(void* element, bool visible) = 0;
    virtual void Caption(void* element, unsigned key) = 0;
    virtual bool Matches(void* element, unsigned key) = 0;
    virtual void Select(void* element, unsigned key) = 0;
    virtual void Offset(void* element, unsigned value) = 0;
    virtual void Counter(const void* screen, void* element, int value) = 0;
    virtual void Fraction(const void* screen, void* element, int lap, int limit) = 0;
    virtual void Percent(const void* screen, void* element, int value) = 0;
    virtual void Multiplier(const void* screen, unsigned whole) = 0;
};

#if defined(__i386__)
HudRuntime& LegacyHudRuntime();
HudPublication& LegacyHudPublication();
#endif

#if defined(__x86_64__)
struct SpeedometerGroup {
    void* volatile unitsDigit;
    void* volatile tensDigit;
    void* volatile hundredsDigit;
    void* volatile unitsCaption;
    volatile unsigned speedBits;
    HudRuntime* runtime;
    HudPublication* publication;
    unsigned SetSpeed(unsigned bits);
    void Update();
};

struct RaceInformation {
    const void* volatile screen;
    volatile int racers, laps, position, lap;
    union { volatile float lapTime; volatile unsigned lapTimeBits; };
    volatile unsigned char suddenDeath;
    union { volatile float percent; volatile unsigned percentBits; };
    volatile int tollboothsCrossed, tollbooths;
    void* volatile elapsedLabel;
    void* volatile progressCaption;
    void* volatile firstCaption;
    void* volatile secondCaption;
    void* volatile crossedLabel;
    void* volatile tollboothsLabel;
    void* volatile positionLabel;
    void* volatile racersLabel;
    void* volatile progressLabel;
    HudRuntime* runtime;
    HudPublication* publication;
    void SetNumberOfRacers(unsigned value);
    void SetNumberOfLaps(unsigned value);
    void SetPlayerPosition(unsigned value);
    void SetPlayerLapNumber(const volatile int& value);
    void SetPlayerLapTime(unsigned bits);
    void SetSuddenDeathMode(unsigned char value);
    void SetPlayerPercentComplete(unsigned bits);
    void SetPlayerTollboothsCrossed(unsigned value);
    void SetNumberOfTollbooths(unsigned value);
    void Update();
};

struct HeatMeter {
    const void* volatile packageName;
    volatile unsigned char updateRequested;
    union { volatile float overrideMultiplier; volatile unsigned overrideBits; };
    union { volatile float multiplier; volatile unsigned multiplierBits; };
    void* volatile multiplierCaption;
    void* volatile progressCaption;
    void* volatile firstHalfBar;
    void* volatile secondHalfBar;
    HudPublication* publication;
    void UpdateMultiplierDisplay();
};
#endif
} // namespace nfs::frontend
