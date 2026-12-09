#include "game/frontend/screens/arrayscrollermenu.h"
#include "game/frontend/screens/pc_controller_screen.h"
#include "game/memory/runtime_memory.h"
#include "core/hook.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::frontend {
namespace {
template <class T> volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(base) + offset);
}
constexpr unsigned kStorageBytes = 0x2b4u;
}  // namespace

// The base owns its incomplete construction until5938A0 returns; this credit
// starts only after the derived tables/race byte, exactly at545EFE.
struct PCControllerScreen::Construction {
    PCControllerScreen* screen;
    void* setup;
    volatile bool armed = false;
};

void PCControllerScreen::ReleaseController(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    if (state.armed) {
        state.armed = false;
        ::nfs::frontend::ArrayScrollerMenu::Destroy(state.screen);
    }
}

void PCControllerScreen::PublishControllerIdentity(void* setup) {
    auto* const fields = static_cast<volatile PCControllerScreen*>(this);
    fields->base.table = NFS_AT(rdata_0089D204, 0x30);
    fields->scroller.table = NFS_AT(rdata_0089D204, 0x24);
    fields->inRace = At<unsigned>(setup, 8) != 0;
}

void PCControllerScreen::InitializeCaptureState() {
    auto* const fields = static_cast<volatile PCControllerScreen*>(this);
    fields->capturing = 0;
    fields->deviceKind = 1;
    fields->scroller.activateOnPress = 1;
    fields->scroller.activationMessage = 0x936a6a7f;
}

void PCControllerScreen::ConstructController(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    auto* const screen = state.screen;
    ArrayScrollerMenu::Initialize(screen, state.setup, 2, 8, 1);
    screen->PublishControllerIdentity(state.setup);
    state.armed = true;
    screen->InitializeCaptureState();
    screen->BuildBindingWidgets();
    screen->SnapshotAndBuildRows();
    screen->RefreshDeviceFooter();
    state.armed = false;
}

PCControllerScreen* NFS_THISCALL PCControllerScreen::InitializeStorage(
    PCControllerScreen* screen, void* setup) {
    Construction state{screen, setup};
    platform::RunWithRuntimeCleanup(ConstructController, ReleaseController, &state);
    return screen;
}

// The outer placement credit owns only allocation, never a second instance
// of the embedded scroller/base cleanup owned by InitializeStorage.
struct PCControllerScreen::Creation {
    void* const volatile* setup;
    PCControllerScreen* block = nullptr;
    PCControllerScreen* result = nullptr;
    volatile bool armed = false;
};

void PCControllerScreen::ConstructAllocation(void* payload) {
    auto& state = *static_cast<Creation*>(payload);
    state.block = static_cast<PCControllerScreen*>(memory::runtime::Allocate(kStorageBytes));
    state.armed = true;
    if (state.block != nullptr) {
        void* const setup = *state.setup;
        state.result = InitializeStorage(state.block, setup);
    }
    state.armed = false;
}

void PCControllerScreen::ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Creation*>(payload);
    if (state.armed) {
        state.armed = false;
        // Own action871D20 uses652B40; accepted runtime release ignores its
        // debug-name/zero words and releases this block.
        memory::runtime::Release(state.block);
    }
}

PCControllerScreen* PCControllerScreen::CreateArguments(void* const volatile* setup) {
    Creation state{setup};
    platform::RunWithRuntimeCleanup(ConstructAllocation, ReleaseAllocation, &state);
    return state.result;
}

PCControllerScreen* PCControllerScreen::Create(void*) {
    // Native571D32 reads original setup S4 only after a non-null allocation.
    // Borrow that cell; private helper frames are not native-frame mirrors.
    asm volatile(
        "lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : "i"(&PCControllerScreen::CreateArguments) : "memory");
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00545eb0, nfs::frontend::PCControllerScreen::InitializeStorage);
NFS_DIAGNOSTIC_CODE(0x00545eb0, nfs::frontend::PCControllerScreen::InitializeStorage);
NFS_BIND_CODE(0x00571d00, nfs::frontend::PCControllerScreen::Create);
NFS_DIAGNOSTIC_CODE(0x00571d00, nfs::frontend::PCControllerScreen::Create);
