#pragma once

namespace nfs::init {

// Observed replies of native 64B020; these are not a complete game-state enum.
enum class SimulationMode : unsigned {
    Default = 0,
    SceneSelected = 1,
    SessionBlocked = 2,
};

// Admission queries and resource submissions owned by the residual GameFlow
// service. This API borrows existing scene/loader storage; it owns no lifetime.
class GameFlowControl final {
public:
    static SimulationMode CalculateSimulationMode();
    // The blocked path clears AL and retains the provider's upper 24 bits.
    static unsigned ReadyReply();
    static bool IsReady() { return static_cast<unsigned char>(ReadyReply()) != 0; }

    static int RequestSolid(const char* name);
    // The accepted texture dispatcher is void; these native relays retain its
    // raw EAX, without introducing a C++ cast of its function signature.
    static unsigned RequestTextures(const unsigned* keys, unsigned count);
    // This entry publishes the original incoming key cell to the dispatcher.
    static unsigned RequestTexture(unsigned key);
    // Retains the original unchecked, space-filled private scratch operation.
    static void DiscardElapsed(const char* label, const unsigned* finish,
                               const unsigned* start);
};

}  // namespace nfs::init
