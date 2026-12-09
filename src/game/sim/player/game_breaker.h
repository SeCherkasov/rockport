#pragma once

#include "game/math/calculation.h"

namespace nfs::sim {

struct GameBreakerState {
    unsigned char volatile& enabled;
    float volatile& level;
};

// These are live observations, including repeated vehicle/meter queries in
// Advance. Query 0/1/2 names the retail meter entries +BC/+20/+5C respectively;
// their wider meanings have not been established.
struct GameBreakerServices {
    void* context;
    bool (*twoPlayers)(void*);
    void* (*vehicle)(void*);
    bool (*cinematicActive)(void*);
    void* (*meter)(void*, void* vehicle);
    math::Calculation (*measure)(void*, void* meter);
    bool (*rejectMeter)(void*, void* meter, unsigned query);
    bool (*drainDisabled)(void*);
    float (*rechargeThreshold)(void*);
    float (*rechargeSeconds)(void*);
};

struct GameBreakerTransition {
    void* context;
    void (*setEnabled)(void*, unsigned char);
};

// LocalPlayer retail consumers: 0x006EDC90, 0x006EDD10 and 0x006EDD60.
bool CanUseGameBreaker(const GameBreakerServices& services);
bool ToggleGameBreakerState(GameBreakerState state, const GameBreakerServices& services,
                            const GameBreakerTransition& transition);
void AdvanceGameBreakerState(GameBreakerState state, const volatile float& fall, const volatile float& rise,
                             const GameBreakerServices& services, const GameBreakerTransition& transition);

struct GameBreakerEventSink {
    void* context;
    void (*publish)(void*, unsigned char enabled);
};

// Native gameplay owner. Runtime services supply the actual vehicle/meter
// interfaces and event queue. A failed publication leaves the flag unchanged.
struct GameBreakerOwner {
    unsigned char volatile enabled = 0;
    float volatile level = 0;

    void SetEnabled(unsigned char on, const GameBreakerEventSink& events);
    bool CanDo(const GameBreakerServices& services) const;
    bool Toggle(const GameBreakerServices& services, const GameBreakerEventSink& events);
    void Advance(const volatile float& fall, const volatile float& rise, const GameBreakerServices& services,
                 const GameBreakerEventSink& events);
};

} // namespace nfs::sim
