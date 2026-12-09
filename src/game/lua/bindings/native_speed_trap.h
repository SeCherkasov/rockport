#pragma once
#include "game/race/racers/racer_info.h"
#include "game/attrib/vaults/gameplay_records.h"
namespace nfs::lua {
using SpeedTrapState = attrib::SpeedTrapRecord;
struct SpeedTrapRace { unsigned phase; const void* parameters; };
struct SpeedTrapArguments {
    void* volatile subject;
    void* volatile definition;
    void* volatile racer;
    volatile unsigned speed;
    // The original reuses its racer argument word as displayed F32 scratch.
    volatile unsigned display;
};
struct SpeedTrapSource {
    void* context;
    unsigned (*racerHandle)(void*, void* racer);
    unsigned (*collection)(void*, void* definition);
    void (*triggerEvent)(void*, unsigned collection, unsigned racer, unsigned speed);
    void (*trackSpeed)(void*, unsigned rawSpeed);
    SpeedTrapState* (*firstTrap)(void*);
    SpeedTrapState* (*nextTrap)(void*, SpeedTrapState*);
    void (*refreshBin)(void*, unsigned bin);
    void (*refreshIcons)(void*);
    SpeedTrapRace* (*currentRace)(void*);
    const int* (*openBounty)(void*, SpeedTrapState*); // null means no collection
    void (*releaseBounty)(void*);
    volatile unsigned* photoReward;
    volatile unsigned char* photoActive;
    volatile float* photoSpeed;
    void (*queuePhoto)(void*);
    void (*challengeCompleted)(void*);
    int (*raceType)(void*, const void* parameters);
    unsigned (*trapCount)(void*, const void* parameters);
    unsigned (*trapKey)(void*, const void* parameters, unsigned index);
    race::RacerInfo* (*racerInfo)(void*, SpeedTrapRace*, void* racer);
    void* (*messageSink)(void*, void* racer);
    unsigned char (*metric)(void*);
    const char* (*localize)(void*, unsigned key);
    // The runtime owns localized text, varargs formatting and message lifetime.
    void (*format)(void*, char* output, double displayed, const char* unit);
    void (*post)(void*, void* sink, const char* text);
};
void NotifyScriptSpeedTrap(SpeedTrapArguments&, const SpeedTrapSource&);
}
