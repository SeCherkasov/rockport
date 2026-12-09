#pragma once

namespace nfs::sim {
struct SimulationWorldEntries;
struct __attribute__((may_alias)) WorldInitialization {
    unsigned kind;
    unsigned mode;
};
struct __attribute__((may_alias)) WorldStreamingArguments {
    const float* position;
    unsigned block;
};

// Owns publication and teardown of the shared system and dispatcher. The
// objects keep their original allocation policies and destruction order.
class SimulationWorld {
public:
    static unsigned UserMode();
    static unsigned Exists();
    static unsigned CurrentState();
    static void Initialize(unsigned kind, unsigned mode);
    static void Shutdown();
    static void Suspend();
    static void SetStreamingPosition(const float* position, bool block);

private:
    friend struct SimulationWorldEntries;
    struct Initialization;
    static void InitializeArguments(WorldInitialization& arguments);
    static void Construct(void* operation);
    static void ReleaseUnpublished(void* operation);
    static void StreamArguments(const WorldStreamingArguments& arguments);
};
static_assert(sizeof(WorldInitialization) == 8);
static_assert(sizeof(WorldStreamingArguments) == 8);
}  // namespace nfs::sim
