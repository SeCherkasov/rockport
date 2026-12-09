#pragma once
#include "game/frontend/text/milestone_description.h"
#include "game/frontend/types/fe_color_channels.h"
#include <span>
#include <cstddef>
namespace nfs::frontend {
struct BoardPublication {
    virtual ~BoardPublication() = default;
    virtual bool Matches(void*, unsigned) = 0;
    virtual bool Held(void*, unsigned) = 0;
    virtual void Select(void*, unsigned) = 0;
    virtual void Hide(void*) = 0;
    virtual void Texture(void*, unsigned) = 0;
    virtual void Text(void*, const char* format, const char* text) = 0;
    virtual void Integer(void*, const char* format, int) = 0;
    virtual void Number(void*, const char* format, double, const char* units) = 0;
    virtual void Color(void*, FEColorChannels*) = 0;
    virtual void PackedColor(void*, unsigned) = 0;
};
struct BoardRuntime {
    virtual ~BoardRuntime() = default;
    virtual int Ticks() = 0;
    virtual bool RaceType(unsigned& kind) = 0;
    virtual unsigned RaceMode() = 0;
    virtual unsigned char SpeedUnits() = 0;
    virtual const volatile float& TrackLength() = 0;
    virtual const char* Lookup(unsigned key, bool fallback) = 0;
};
struct BoardNoticeSink {
    virtual ~BoardNoticeSink() = default;
    virtual unsigned char Busy() = 0;
    virtual void Publish(const char*, unsigned style, unsigned icon, unsigned extra) = 0;
};
struct BoardSubject {
    virtual ~BoardSubject() = default;
    virtual unsigned char Status(unsigned field) = 0;
    virtual BoardNoticeSink* Notice() = 0;
};
struct BoardText {
    const char* text;
    const char* integer;
    const char* speed;
    const char* player;
    const char* behind;
    const char* ahead;
    const char* splitLeading;
    const char* splitTrailing;
    const char* lap;
    const char* lapIcon;
};
struct BoardScales {
    const volatile float* kmhToMps;
    const volatile float* mphPerMps;
    const volatile float* distance;
    const volatile float* hundredth;
    const volatile float* ticks;
    const volatile float* half;
    const volatile float* clockScale;
    const volatile float* delay;
    const volatile float* alpha;
};
struct LeaderRacerRow {
    char name[16];
    volatile float progress;
    volatile float marks[20];
    volatile unsigned lapTimeBits, numberBits;
    volatile float totalPoints;
    volatile int lapsCompleted;
    volatile unsigned char hasHeadset, isBusted, isKoed;
};
static_assert(sizeof(LeaderRacerRow) == 0x78);
static_assert(offsetof(LeaderRacerRow, progress) == 0x10);
static_assert(offsetof(LeaderRacerRow, marks) == 0x14);
static_assert(offsetof(LeaderRacerRow, lapTimeBits) == 0x64);
struct NativeLeaderBoard {
    volatile int racers, laps, player;
    volatile unsigned char splitPending;
    std::span<LeaderRacerRow> rows;
    volatile int countdown;
    volatile unsigned char alternate;
    void* volatile group;
    void* volatile captions[4];
    void* volatile numbers[4];
    void* volatile headsets[4];
    void* volatile backing[4];
    BoardPublication& publication;
    BoardRuntime& runtime;
    const BoardText& text;
    const BoardScales& scales;
    void Update(BoardSubject* const volatile&);
    unsigned char ShowSplitTime(BoardSubject* const volatile&);
    unsigned char ShowLapTime(BoardSubject* const volatile&);
    void SetRacerProgress(const volatile int&, const volatile float&, const volatile unsigned&);
    void SetRacerTotalPoints(const volatile int&, const volatile float&);
    void SetRacerLapsCompleted(const volatile int&, const volatile int&, const volatile unsigned&, BoardSubject* const volatile&);
private:
    void SelectUnless(void* const volatile&, unsigned);
    const char* Name(unsigned, bool);
    void Advance();
    void Caption(unsigned);
    volatile float& Mark(unsigned row, int index);
};
struct MilestoneRow {
    volatile unsigned iconHash, type;
    union { volatile float goal; volatile unsigned goalWord; };
    union { volatile float currentValue; volatile unsigned currentWord; };
    volatile unsigned headerHash;
    volatile unsigned char complete;
};
static_assert(sizeof(MilestoneRow) == 0x18);
struct NativeMilestoneBoard {
    volatile unsigned char inPursuit, challengeSeries;
    volatile int count, selected, started;
    std::span<MilestoneRow> rows;
    void* volatile info;
    void* volatile total;
    void* volatile completedLabel;
    void* volatile icons[4];
    void* volatile backing[4];
    void* volatile header;
    void* volatile detail;
    void* volatile description;
    BoardPublication& publication;
    BoardRuntime& runtime;
    MilestoneWording& wording;
    const BoardText& text;
    const BoardScales& scales;
    void Update();
    void SetCurrentValue(const volatile int&, volatile float&);
    void SetGoal(const volatile unsigned&, const volatile float&);
    int Count(bool completed) const;
    int FirstIncomplete() const;
    int NextIncomplete() const;
private:
    void Unless(void* const volatile&, unsigned);
    void When(void* const volatile&, unsigned asked, unsigned script);
};
#if defined(__x86_64__)
using LeaderBoard = NativeLeaderBoard;
using MilestoneBoard = NativeMilestoneBoard;
#endif
} // namespace nfs::frontend
