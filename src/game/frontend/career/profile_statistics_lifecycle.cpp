#include "game/memory/scalar_deleting_entry.h"
#include "game/frontend/screens/career_end_screens.h"
#include "game/frontend/career/profile_statistics_screen.h"
#include "game/frontend/career/profile_statistics_publication.h"
#include "core/hook.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::frontend {
struct ProfileStatisticsScreen::Construction {
    ProfileStatisticsScreen* screen;
    void* setup;
    bool armed = false;
};
void ProfileStatisticsScreen::ConstructBody(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    auto* const screen = state.screen;
    screen->base.Initialize(state.setup);
    static_cast<volatile ProfileStatisticsScreen*>(screen)->base.table =
        NFS_AT(rdata_0089B208, 0xc);
    const unsigned mode = CareerEndScreens::CurrentStep();
    state.armed = true;
    if (mode == 4) {
        auto* const fields = static_cast<volatile ProfileStatisticsScreen*>(screen);
        ProfileStatisticsPublication{&fields->base.packageName}.PublishCareer(true);
    }
    else if (mode == 3) screen->PublishProfileName();
    state.armed = false;
}
void ProfileStatisticsScreen::ReleaseBase(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    if (state.armed) {
        state.armed = false;
        state.screen->base.Destroy();
    }
}
ProfileStatisticsScreen* ProfileStatisticsScreen::Initialize(void* setup) {
    Construction state{this, setup};
    platform::RunWithRuntimeCleanup(ConstructBody, ReleaseBase, &state);
    return this;
}
struct ProfileStatisticsScreen::Allocation {
    void* const volatile* setup;
    void* block = nullptr;
    ProfileStatisticsScreen* result = nullptr;
    bool armed = false;
};
void ProfileStatisticsScreen::AllocateBody(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    state.block = memory::runtime::Allocate(0x2c);
    state.armed = true;
    if (state.block != nullptr) {
        void* const setup = *state.setup;
        state.result = static_cast<ProfileStatisticsScreen*>(state.block)->Initialize(setup);
    }
    state.armed = false;
}
void ProfileStatisticsScreen::ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    if (state.armed) {
        state.armed = false;
        // Native placement-delete funclet 871AC0 passes this descriptor.
        ::nfs::memory::runtime::Release(state.block);
    }
}
ProfileStatisticsScreen* ProfileStatisticsScreen::Create(void* const volatile& setup) {
    Allocation state{&setup};
    platform::RunWithRuntimeCleanup(AllocateBody, ReleaseAllocation, &state);
    return state.result;
}

namespace {
static_assert(offsetof(ProfileStatisticsScreen, base) == 0);

__attribute__((naked, noipa, no_icf))
unsigned NFS_THISCALL DestroyProfileStatisticsScreen(ProfileStatisticsScreen*) {
    asm volatile("movl %[table], (%%ecx)\n\tjmp %P[base]"
        : : [table] "i"(NFS_AT(rdata_0089B208, 0xc)),
            [base] "i"(&BaseScreen::DestroyStorage) : "memory");
}

__attribute__((naked, noipa, no_icf))
ProfileStatisticsScreen* NFS_THISCALL DeleteProfileStatisticsScreen(ProfileStatisticsScreen*, unsigned) {
    NFS_DELETE_AFTER_OWNED_DESTRUCTION(&DestroyProfileStatisticsScreen, &memory::runtime::Release);
}

}  // namespace
} // namespace nfs::frontend

NFS_BIND_CODE(0x00511fd0, nfs::frontend::DestroyProfileStatisticsScreen);
NFS_DIAGNOSTIC_CODE(0x00511fd0, nfs::frontend::DestroyProfileStatisticsScreen);
NFS_BIND_CODE(0x005200d0, nfs::frontend::DeleteProfileStatisticsScreen);
NFS_DIAGNOSTIC_CODE(0x005200d0, nfs::frontend::DeleteProfileStatisticsScreen);
