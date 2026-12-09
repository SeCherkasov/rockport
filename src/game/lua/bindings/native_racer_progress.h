#pragma once
#include "game/race/racers/racer_info.h"
namespace nfs::lua {
struct ProgressRace {
    const void* parameters;
    time::Timer masterTimer;
    float bonusTime;
    // Native grids retain the original sixteen-column row layout.
    volatile unsigned* lapGrid;
    volatile unsigned* checkpointGrid;
    int racerCount;
};
struct RacerProgressSource {
    void* context;
    ProgressRace* (*current)(void*);
    int (*racerIndex)(void*, void* identity);
    race::RacerInfo* (*record)(void*, ProgressRace*, unsigned index);
    bool (*pending)(void*);
    float (*timeLimit)(void*, const void* parameters);
    void (*sortStandings)(void*, ProgressRace*);
    int (*raceType)(void*, const void* parameters);
    unsigned (*knockoutsPerLap)(void*, const void* parameters);
    unsigned (*starters)(void*, const void* parameters);
    void (*knockout)(void*, race::RacerInfo*);
    void (*eliminationEvent)(void*, race::RacerInfo*);
};
struct RacerProgressArguments { void* volatile racer; volatile unsigned phase; };
void StartScriptCheckpoint(race::RacerInfo&, int phase, const RacerProgressSource&);
void StartScriptLap(race::RacerInfo&, int lap, const RacerProgressSource&);
void ReachScriptCheckpoint(RacerProgressArguments&, const RacerProgressSource&);
void CompleteScriptLap(RacerProgressArguments&, const RacerProgressSource&);
}
