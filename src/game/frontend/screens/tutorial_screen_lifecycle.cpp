#include "game/memory/runtime_memory.h"
#include "game/frontend/screens/feanytutorialscreen.h"
#include "game/frontend/manager/manager.h"
#include "core/hook.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::frontend {
void NFS_THISCALL Clear_526050(void*);
namespace {
struct Lifetime {
    FEAnyTutorialScreen* screen;
    volatile unsigned& setupCell;
    volatile int stage = -1;
};
void ReleaseRemaining(void*);
void ReleaseOne(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    const int stage = state.stage;
    state.stage = stage - 1;
    if (stage == 2) {
        // Funclet8706F3 reads the reused physical constructor argument.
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
    FEAnyTutorialScreen* volatile block = nullptr;
    FEAnyTutorialScreen* result = nullptr;
    volatile bool armed = false;
};
void ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    if (state.armed) {
        state.armed = false;
        ::nfs::memory::runtime::Release(state.block);
    }
}
__attribute__((noinline)) FEAnyTutorialScreen* CreateTutorial(
    const volatile unsigned& setupCell) {
    return FEAnyTutorialScreen::Create(setupCell);
}
__attribute__((noinline)) FEAnyTutorialScreen* NFS_THISCALL DeleteTutorial(
    void* screen, const volatile unsigned& flagsCell) {
    return static_cast<FEAnyTutorialScreen*>(screen)->Delete(flagsCell);
}
}
FEAnyTutorialScreen* FEAnyTutorialScreen::Initialize(volatile unsigned& setupCell) {
    Lifetime state{this, setupCell};
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& state = *static_cast<Lifetime*>(payload);
        auto* const screen = state.screen;
        auto* const fields = static_cast<volatile FEAnyTutorialScreen*>(screen);
        screen->base.Initialize(reinterpret_cast<void*>(state.setupCell));
        fields->base.table = NFS_AT(rdata_0089E3C4, 0xc);
        fields->unk_38 = 0;
        fields->subtitles.field_0 = 0;
        fields->subtitles.field_4 = nullptr;
        fields->subtitles.field_8 = nullptr;
        fields->subtitles.field_c = nullptr;
        fields->subtitles.field_10 = nullptr;
        *reinterpret_cast<void* volatile*>(NFS_AT(bss_0091CB1C)) = &screen->subtitles;
        // Native54EFBE credits base only after publication and the first stores.
        state.stage = 0;
        fields->subtitles.field_14 = 0;
        fields->subtitles.field_18 = 0;
        *reinterpret_cast<volatile unsigned char*>(
            reinterpret_cast<unsigned char*>(&screen->subtitles) + 0x1d) = 0;
        state.stage = 1;
        auto& untouched = *reinterpret_cast<volatile unsigned char*>(&state.setupCell);
        untouched = 1;
        screen->PrepareTutorial(untouched);
        void* const block = CodeAt<void*(unsigned)>(0x00627400u)(0xc);
        state.setupCell = reinterpret_cast<unsigned>(block);
        state.stage = 2;
        if (block != nullptr)
            CodeAt<void NFS_THISCALL(void*, unsigned)>(0x00621e80u)(block, 0x014035fbu);
        state.stage = -1;
    }, ReleaseRemaining, &state);
    return this;
}
void FEAnyTutorialScreen::Destroy() {
    volatile unsigned unused = 0;
    Lifetime state{this, unused};
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& state = *static_cast<Lifetime*>(payload);
        auto* const screen = state.screen;
        auto* const fields = static_cast<volatile FEAnyTutorialScreen*>(screen);
        fields->base.table = NFS_AT(rdata_0089E3C4, 0xc);
        state.stage = 1;
        FEManager::RefreshMusicButton();
        void* const block = fields->subtitles.field_4;
        state.stage = 0;
        if (block != nullptr) {
            CodeAt<void(void*)>(0x004655f0u)(block);
            fields->subtitles.field_4 = nullptr;
        }
        *reinterpret_cast<void* volatile*>(NFS_AT(bss_0091CB1C)) = nullptr;
        state.stage = -1;
        screen->base.Destroy();
    }, ReleaseRemaining, &state);
}
FEAnyTutorialScreen* FEAnyTutorialScreen::Create(const volatile unsigned& setupCell) {
    Allocation state{setupCell};
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& state = *static_cast<Allocation*>(payload);
        state.block = static_cast<FEAnyTutorialScreen*>(
            ::nfs::memory::runtime::Allocate(0x5c));
        FEAnyTutorialScreen* const block = state.block;
        state.armed = true;
        if (block != nullptr) {
            // The outgoing ctor cell is separate from the factory input cell.
            volatile unsigned setup = state.setupCell;
            state.result = block->Initialize(setup);
        }
        state.armed = false;
    }, ReleaseAllocation, &state);
    return state.result;
}
FEAnyTutorialScreen* FEAnyTutorialScreen::Delete(const volatile unsigned& flagsCell) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flagsCell) & 1u) != 0)
        CodeAt<void(void*)>(0x00652b00u)(this);
    return this;
}
__attribute__((naked)) void* CreateFEAnyTutorialScreen(void*) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\tcall %c0\n\t"
                 "addl $4, %%esp\n\tret\n\t" : : "i"(&CreateTutorial) : "memory");
}
__attribute__((naked)) void* NFS_THISCALL DeleteFEAnyTutorialScreen(void*, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\tcall %c0\n\tret $4\n\t"
                 : : "i"(&DeleteTutorial) : "memory");
}
}  // namespace nfs::frontend
NFS_BIND_CODE(0x0054f290, nfs::frontend::CreateFEAnyTutorialScreen);
NFS_DIAGNOSTIC_CODE(0x0054f290, nfs::frontend::CreateFEAnyTutorialScreen);
NFS_BIND_CODE(0x0054f270, nfs::frontend::DeleteFEAnyTutorialScreen);
NFS_DIAGNOSTIC_CODE(0x0054f270, nfs::frontend::DeleteFEAnyTutorialScreen);
