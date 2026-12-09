#pragma once

#include <cstddef>

namespace nfs::game {

// The prefix used by transition service and frontend loading at 6596a0/6645c0.
// Callback forms describe the existing dispatch boundary, not every published
// step's native signature.
struct GameFlowManager {
    using StepCallback = void (*)(void*);
    using TailCallback = void (*)();

    static GameFlowManager& Current();
    void Service();
    void LoadFrontend();
    void UnloadFrontend();
    void RequestRegion();
    void BeginAsynchronousStage(const char* name);
    unsigned State() const;
    bool IsKindFourOrFive() const;

    StepCallback pendingStep;
    void* stepArgument;
    const char* stepName;
    TailCallback tailCallback;
    unsigned char unk_10[4];
    unsigned char asynchronous;
    unsigned char unk_15[3];
    const char* asynchronousName;
    unsigned asynchronousArgument;
    unsigned state;

private:
    void ScheduleTransition(StepCallback callback, const char* name);
};

static_assert(sizeof(GameFlowManager) == 0x24);
static_assert(offsetof(GameFlowManager, pendingStep) == 0x00);
static_assert(offsetof(GameFlowManager, stepArgument) == 0x04);
static_assert(offsetof(GameFlowManager, stepName) == 0x08);
static_assert(offsetof(GameFlowManager, tailCallback) == 0x0c);
static_assert(offsetof(GameFlowManager, asynchronous) == 0x14);
static_assert(offsetof(GameFlowManager, asynchronousName) == 0x18);
static_assert(offsetof(GameFlowManager, asynchronousArgument) == 0x1c);
static_assert(offsetof(GameFlowManager, state) == 0x20);

}  // namespace nfs::game

namespace nfs::copy {
extern game::GameFlowManager publishedGameFlow __asm__("publishedGameFlow");
namespace raw {
extern unsigned char publishedGameFlow[] __asm__("publishedGameFlow");
}
namespace at {
inline constexpr unsigned publishedGameFlow = 0x00925e70u;
}
}  // namespace nfs::copy
