#pragma once
#include "game/audio/state/listener_selection.h"

namespace nfs::array {
struct CarSoundCar {
    float position[3];
    volatile unsigned kind;
    volatile unsigned char audible;
    void* object;
};
struct CarSoundConnection {
    volatile unsigned char active;
    CarSoundCar* volatile car;
};
struct CarSoundState;
struct CarSoundManager;
struct CarSoundStateTable {
    void (*attach)(CarSoundState*, CarSoundCar*);
    void (*update)(CarSoundState*, unsigned);
    void (*drop)(CarSoundState*);
};
struct CarSoundState {
    const CarSoundStateTable* volatile table;
    CarSoundState* volatile next;
    CarSoundCar* volatile car;
    volatile unsigned char active;
    void* object;
};
struct CarSoundManagerTable {
    CarSoundState* (*create)(CarSoundManager*, CarSoundCar*);
};
struct CarSoundManager {
    const CarSoundManagerTable* volatile table;
    volatile unsigned elapsedBits;
    volatile unsigned lastStepBits;
    CarSoundState* volatile head;
    volatile unsigned char enabled;
    volatile unsigned kind;
    volatile float range;
    void* object;
};
struct CarSoundUpdateSource {
    CarSoundConnection* const volatile* volatile* connections;
    const volatile unsigned* connectionCount;
    audio::ListenerSelectionSource listeners;
    void* const volatile* world;
    unsigned char (*worldActive)(void*);
    unsigned (*userMode)();
    unsigned char (*paused)();
};

// 0x004E6330 / 0x004EBC60, including the numerical 0x004D9600 tail.
// Connection storage and linked nodes stay alive across owner callbacks;
// callbacks may replace live tables, heads, successors and the array end.
void UpdateCarSoundStates(CarSoundManager&, unsigned rawStep,
                          const CarSoundUpdateSource&);
} // namespace nfs::array
