#include "game/memory/runtime_memory.h"
#include "game/frontend/screens/movie_request_state.h"
#include "game/frontend/screens/ingameanytutorialscreen.h"
#include "game/frontend/manager/manager.h"
#include "core/hook.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void NFS_THISCALL Clear_526050(void*);
namespace {
struct Lifetime {
    InGameAnyTutorialScreen* screen;
    volatile unsigned& setupCell;
    volatile int stage = -1;
};
void ReleaseRemaining(void*);
void ReleaseOne(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    const int stage = state.stage;
    state.stage = stage - 1;
    if (stage == 2) {
        CodeAt<void(void*, unsigned)>(0x00627420u)(
            reinterpret_cast<void*>(state.setupCell), 0xc);
    } else if (stage == 1) Clear_526050(&state.screen->subtitles);
    else if (stage == 0) state.screen->base.Destroy();
}
void ReleaseRemaining(void* payload) {
    if (static_cast<Lifetime*>(payload)->stage >= 0)
        platform::RunWithRuntimeCleanup(ReleaseOne, ReleaseRemaining, payload);
}
struct Allocation {
    const volatile unsigned& setupCell;
    InGameAnyTutorialScreen* volatile block = nullptr;
    InGameAnyTutorialScreen* result = nullptr;
    volatile bool armed = false;
};
void ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    if (state.armed) {
        state.armed = false;
        ::nfs::memory::runtime::Release(state.block);
    }
}
__attribute__((noinline)) InGameAnyTutorialScreen* CreateTutorial(
    const volatile unsigned& setupCell) {
    return InGameAnyTutorialScreen::Create(setupCell);
}
__attribute__((noinline)) InGameAnyTutorialScreen* NFS_THISCALL DeleteTutorial(
    void* screen, const volatile unsigned& flagsCell) {
    return static_cast<InGameAnyTutorialScreen*>(screen)->Delete(flagsCell);
}
}
InGameAnyTutorialScreen* InGameAnyTutorialScreen::Initialize(volatile unsigned& setupCell) {
    Lifetime state{this, setupCell};
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& state = *static_cast<Lifetime*>(payload);
        auto* const screen = state.screen;
        auto* const fields = static_cast<volatile InGameAnyTutorialScreen*>(screen);
        screen->base.Initialize(reinterpret_cast<void*>(state.setupCell));
        state.stage = 0;
        fields->base.table = NFS_AT(rdata_008A0FBC, 0x18);
        screen->subtitles.Initialize();
        state.stage = 1;
        fields->savedControllerPrompts =
            FEManager::Current()->allowControllerPromptsDuringSimulation;
        FEManager::Current()->allowControllerPromptsDuringSimulation = 0;
        screen->WaitForLoading();
        screen->PrepareTutorial();
        void* const block = CodeAt<void*(unsigned)>(0x00627400u)(0xc);
        state.setupCell = reinterpret_cast<unsigned>(block);
        state.stage = 2;
        if (block != nullptr)
            CodeAt<void NFS_THISCALL(void*, unsigned)>(0x00621e80u)(block, 0x014035fbu);
        state.stage = -1;
    }, ReleaseRemaining, &state);
    return this;
}
void InGameAnyTutorialScreen::Destroy() {
    volatile unsigned unused = 0;
    Lifetime state{this, unused};
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& state = *static_cast<Lifetime*>(payload);
        auto* const screen = state.screen;
        auto* const fields = static_cast<volatile InGameAnyTutorialScreen*>(screen);
        fields->base.table = NFS_AT(rdata_008A0FBC, 0x18);
        MovieRequestState::SetActive(false);
        const unsigned char saved = fields->savedControllerPrompts;
        state.stage = 1;
        FEManager::Current()->allowControllerPromptsDuringSimulation = saved;
        state.stage = 0;
        Clear_526050(&screen->subtitles);
        state.stage = -1;
        screen->base.Destroy();
    }, ReleaseRemaining, &state);
}
InGameAnyTutorialScreen* InGameAnyTutorialScreen::Create(const volatile unsigned& setupCell) {
    Allocation state{setupCell};
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& state = *static_cast<Allocation*>(payload);
        state.block = static_cast<InGameAnyTutorialScreen*>(
            ::nfs::memory::runtime::Allocate(0x50));
        InGameAnyTutorialScreen* const block = state.block;
        state.armed = true;
        if (block != nullptr) {
            volatile unsigned setup = state.setupCell;
            state.result = block->Initialize(setup);
        }
        state.armed = false;
    }, ReleaseAllocation, &state);
    return state.result;
}
InGameAnyTutorialScreen* InGameAnyTutorialScreen::Delete(const volatile unsigned& flagsCell) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flagsCell) & 1u) != 0)
        CodeAt<void(void*)>(0x00652b00u)(this);
    return this;
}
__attribute__((naked)) void* CreateInGameAnyTutorialScreen(void*) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\tcall %c0\n\t"
                 "addl $4, %%esp\n\tret\n\t" : : "i"(&CreateTutorial) : "memory");
}
__attribute__((naked)) void* NFS_THISCALL DeleteInGameAnyTutorialScreen(void*, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\tcall %c0\n\tret $4\n\t"
                 : : "i"(&DeleteTutorial) : "memory");
}
}  // namespace nfs::frontend
NFS_BIND_CODE(0x0058f610, nfs::frontend::CreateInGameAnyTutorialScreen);
NFS_DIAGNOSTIC_CODE(0x0058f610, nfs::frontend::CreateInGameAnyTutorialScreen);
NFS_BIND_CODE(0x0058f5f0, nfs::frontend::DeleteInGameAnyTutorialScreen);
NFS_DIAGNOSTIC_CODE(0x0058f5f0, nfs::frontend::DeleteInGameAnyTutorialScreen);
