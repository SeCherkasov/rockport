#include "game/frontend/screens/country_selection_screen.h"

#include "core/hook.h"
#include "game/memory/release_transport.h"
#include "game/memory/scalar_deleting_entry.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {
namespace {
struct Construction {
    CountrySelectionScreen* screen;
    void* setup;
    volatile int stage = -1;
};
void ReleasePart(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    const int stage = state.stage;
    state.stage = stage - 1;
    if (stage == 1) state.screen->countries.Destroy();
    else state.screen->base.Destroy();
}
void UnwindConstruction(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    while (state.stage >= 0)
        platform::RunWithRuntimeCleanup(ReleasePart, UnwindConstruction, payload);
}
void Construct(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    auto* const screen = state.screen;
    auto* const fields = static_cast<volatile CountrySelectionScreen*>(screen);
    screen->base.Initialize(state.setup);
    const char* const package = fields->base.packageName;
    state.stage = 0;  // 54A353, after the package load and before the table.
    fields->base.table = NFS_AT(rdata_0089E7EC, 0x10);
    const char* const slider = reinterpret_cast<const char*>(NFS_AT(rdata_0089E490));
    screen->countries.Initialize(package, slider, slider, 1, 1, 0, 0);
    state.stage = 1;
    OptionRows(screen).BuildNamedRows();
    screen->BuildCountries();
    screen->countries.RefreshLayout(1);
    fields->countries.unk_ac = 1;
    state.stage = -1;
}
struct Destruction {
    CountrySelectionScreen* screen;
    volatile bool baseArmed = false;
};
void ReleaseBase(void* payload) {
    auto& state = *static_cast<Destruction*>(payload);
    if (state.baseArmed) {
        state.baseArmed = false;
        state.screen->base.Destroy();
    }
}
void DestroyBody(void* payload) {
    auto& state = *static_cast<Destruction*>(payload);
    static_cast<volatile CountrySelectionScreen*>(state.screen)->base.table =
        NFS_AT(rdata_0089E7EC, 0x10);
    state.baseArmed = true;
    state.screen->countries.Destroy();
    ReleaseBase(payload);
}

__attribute__((noipa, force_align_arg_pointer))
void NFS_THISCALL DestroyCountrySelection(CountrySelectionScreen* screen) {
    screen->Destroy();
}

__attribute__((naked, noipa))
CountrySelectionScreen* NFS_THISCALL DeleteCountrySelection(CountrySelectionScreen*, unsigned) {
    NFS_DELETE_AFTER_OWNED_DESTRUCTION(
        &DestroyCountrySelection, &memory::runtime::ReleaseUnspecified);
}
}
CountrySelectionScreen* CountrySelectionScreen::Initialize(void* setup) {
    Construction state{this, setup};
    platform::RunWithRuntimeCleanup(Construct, UnwindConstruction, &state);
    return this;
}
void CountrySelectionScreen::Destroy() {
    Destruction state{this};
    platform::RunWithRuntimeCleanup(DestroyBody, ReleaseBase, &state);
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0054a3a0, nfs::frontend::DeleteCountrySelection);
NFS_DIAGNOSTIC_CODE(0x0054a3a0, nfs::frontend::DeleteCountrySelection);
