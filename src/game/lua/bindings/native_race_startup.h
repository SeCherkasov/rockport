#pragma once
#include "game/math/calculation.h"
namespace nfs::lua {
struct StartupValueControl;
struct StartupValueTable {
    math::Calculation (*read)(StartupValueControl*);
    void (*set)(StartupValueControl*, unsigned rawFloat);
};
struct StartupValueControl { StartupValueTable* volatile table; };
struct StartupRace {
    void* parameters;
    unsigned lapCount, nameHash;
    int racerCount;
};
struct StartupSource {
    void* context;
    StartupRace* (*current)(void*);
    unsigned (*attribute)(void*, const void* owner, unsigned key);
    int (*raceType)(void*, const void* parameters);
    const char* (*name)(void*, const void* parameters);
    unsigned (*hashName)(void*, const char*);
    bool (*demoTrack)(void*, const void* parameters);
    void (*resetBarriers)(void*);
    void (*prepare)(void*);
    void (*applyBarriers)(void*, StartupRace*);
    void (*startedEvent)(void*, volatile unsigned& scratch);
    void (*determineLength)(void*, StartupRace*);
    void (*initializeCatchUp)(void*, StartupRace*);
    unsigned (*racerKey)(void*, StartupRace*, unsigned index);
    void* (*controls)(void*, unsigned key);
    void (*setFlagIfPresent)(void*, void* controls, int value);
    StartupValueControl* (*valueControl)(void*, void* controls);
    bool (*screenIsUp)(void*);
    void (*fadeEvent)(void*, volatile unsigned& scratch);
};
// The VM owner supplies an unpacked context and its actual mutable word.
// Allocation, object lookup and lifecycle stay with that owner.
void StartScriptRace(const void* owner, volatile unsigned& scratch, const StartupSource&);
void ApplyStartupRacer(const void* owner, volatile unsigned& scratch, unsigned index,
                       const StartupSource&);
}
