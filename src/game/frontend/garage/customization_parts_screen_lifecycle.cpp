#include "game/frontend/garage/customization_parts_screen.h"

#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
namespace {
using Word __attribute__((may_alias)) = unsigned;
using Short __attribute__((may_alias)) = short;
using Find = void*(const char*);
template <class T> volatile T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(base) + offset);
}
template <class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
struct Lifetime {
    CustomizationPartsScreen* screen;
    const void* setup;
    volatile int stage = -1;
};
void ReleaseRemaining(void* payload);
void ReleaseCredit(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    const int stage = state.stage;
    state.stage = stage - 1;
    if (stage == 1) {
        state.screen->details.Destroy();
    } else if (stage == 0) {
        state.screen->menu.Destroy();
    }
}
void ReleaseRemaining(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    if (state.stage >= 0) {
        platform::RunWithRuntimeCleanup(ReleaseCredit, ReleaseRemaining, payload);
    }
}
void Construct(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const self = state.screen;
    auto* const fields = static_cast<volatile CustomizationPartsScreen*>(self);
    self->menu.Initialize(const_cast<void*>(state.setup));
    fields->menu.base.table = NFS_AT(rdata_008B7E84);
    fields->adoptedRow = nullptr;
    void* const package = At<void*>(state.setup, 0);
    state.stage = 0;
    self->details.Initialize(package);
    fields->closeTick = 0;
    fields->menu.scroller.suspended = 1;
    fields->menu.active = 0;
    const unsigned category = At<Word>(state.setup, 8) & 0xffffu;
    fields->category = category;
    const int subcategory = At<Short>(state.setup, 0xa);
    state.stage = 1;
    fields->subcategory = subcategory;
    void* const named = CodeAt<Find>(0x00591e90u)(
        reinterpret_cast<const char*>(NFS_AT(rdata_0089B2C8)));
    if (category >= 0x601u && category <= 0x606u) {
        const unsigned value = Global<Word>(NFS_AT(data_00905ED8));
        At<Word>(named, 0x88) = value;
    } else {
        const unsigned value = fields->category;
        At<Word>(named, 0x88) = value;
    }
    state.stage = -1;
}
void Destruct(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const self = state.screen;
    static_cast<volatile CustomizationPartsScreen*>(self)->menu.base.table = NFS_AT(rdata_008B7E84);
    state.stage = 1;
    void* const named = CodeAt<Find>(0x00591e90u)(
        reinterpret_cast<const char*>(NFS_AT(rdata_0089B2C8)));
    At<Word>(named, 0x88) = 0xffffffffu;
    state.stage = -1;
    self->details.Destroy();
    self->menu.Destroy();
}
}  // namespace

CustomizationPartsScreen* CustomizationPartsScreen::Initialize(const void* setup) {
    Lifetime state{this, setup};
    platform::RunWithRuntimeCleanup(Construct, ReleaseRemaining, &state);
    return this;
}
void CustomizationPartsScreen::Destroy() {
    Lifetime state{this, nullptr};
    platform::RunWithRuntimeCleanup(Destruct, ReleaseRemaining, &state);
}
}  // namespace nfs::frontend
