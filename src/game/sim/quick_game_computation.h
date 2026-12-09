#pragma once

namespace nfs::sim {

// Runtime observations of QuickGame::OnManageTime (0x006F4D10). Providers
// are called in retail order; they may change the observed game state.
struct QuickGameTimeServices {
    void* context;
    float (*speedOverride)(void*);
    void* (*firstPlayer)(void*);
    float (*timeTarget)(void*);
    bool (*twoPlayers)(void*);
    bool (*cinematicActive)(void*);
    bool (*playerGameBreaker)(void*, void* player);
};
float ManageQuickGameTime(unsigned char volatile& recoveringTime, const float& step, float& current,
                          const QuickGameTimeServices& services);

struct QuickGameStateServices {
    void* context;
    bool (*isDone)(void*);
    void (*begin)(void*);
    bool (*canProceed)(void*);
};
// 0x006F5140: callbacks retain ownership of loading and state entry effects.
int AdvanceQuickGameState(unsigned volatile& stage, int state, const QuickGameStateServices& services);
bool PauseQuickGameInput(const unsigned volatile* simulationState, bool (*cinematicActive)(void*),
                         void* context);

// Placement arithmetic consumed by CreateCars (0x006F47A0). Raw copies keep
// the representations of the source vectors; arithmetic stores are F32.
void CopyQuickGameSpawn(const float* position, const float* heading, float* place, float* spawn);
void LiftQuickGameSpawn(float* place, float ground);
void OffsetQuickGameRival(float* place, const float* spawn);
void CopyQuickGameStreamingPosition(const float* position, unsigned* where);
bool QuickGamePositiveRate(const unsigned volatile* rateCell);
bool BuildQuickGameRate(const unsigned volatile* rateCell, unsigned volatile* tripleWords);

} // namespace nfs::sim
