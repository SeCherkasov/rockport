#include "game/frontend/garage/state_storage.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/widgets/feobject.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/garage/customize_hud_parts_screen.h"
#include "game/frontend/garage/custom_hud_texture_packs.h"

#include "game/math/scalar/integer_conversion.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::frontend {
namespace {
template <class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
using Redline = long double(void*);
struct Lifetime {
    CustomizeHudPartsScreen* screen;
    void* setup;
    volatile bool armed = false;
};
void ReleaseBase(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    if (state.armed) {
        state.armed = false;
        state.screen->parts.Destroy();
    }
}
void Construct(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const self = state.screen;
    auto* const fields = static_cast<volatile CustomizeHudPartsScreen*>(self);
    self->parts.Initialize(state.setup);
    const unsigned category = fields->parts.category;
    state.armed = true;
    fields->parts.menu.base.table = NFS_AT(rdata_008B7E84, 0x20);
    fields->retainHudPacks = 0;
    if (category == 0x307u) {
        if (Global<unsigned char>(NFS_AT(bss_009B9EB0)) == 0) {
            CustomHudTexturePacks::Instance().ResetLoadedTextures();
        }
        const int redline = math::IntegerConversion::ToInt32(CodeAt<Redline>(0x0066c560u)(
            reinterpret_cast<void*>(NFS_AT(carCustomizationStorage, 8))));
        fields->tachometerCeiling = redline;
        if (redline > 9500) fields->tachometerCeiling = 10000;
        else if (redline > 8500) fields->tachometerCeiling = 9000;
        else fields->tachometerCeiling = redline <= 7500 ? 7000 : 8000;
        const char* const package = fields->parts.menu.base.packageName;
        void* const node = FEPackage::FindCurrentObjectByHash(package, 0xdee8632bu);
        FEObject::HideTree(reinterpret_cast<FEObject*>(node));
    }
    self->FillOptions();
    state.armed = false;
}
void Destruct(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const self = state.screen;
    auto* const fields = static_cast<volatile CustomizeHudPartsScreen*>(self);
    fields->parts.menu.base.table = NFS_AT(rdata_008B7E84, 0x20);
    const unsigned char loaded = Global<unsigned char>(NFS_AT(bss_009B9EB0));
    state.armed = true;
    if (loaded != 0 && fields->retainHudPacks != 0) {
        CodeAt<void()>(0x007a6c60u)();
    }
    state.armed = false;
    self->parts.Destroy();
}
struct Allocation {
    void* const& setup;
    CustomizeHudPartsScreen* volatile block = nullptr;
    volatile bool armed = false;
};
void ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    if (state.armed) {
        state.armed = false;
        ::nfs::memory::runtime::Release(state.block);
    }
}
void AllocateAndConstruct(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    state.block = static_cast<CustomizeHudPartsScreen*>(::nfs::memory::runtime::Allocate(0x1ccu));
    state.armed = true;
    if (state.block != nullptr) {
        void* const setup = static_cast<void* const volatile&>(state.setup);
        state.block->Initialize(setup);
    }
    state.armed = false;
}
}  // namespace
CustomizeHudPartsScreen* CustomizeHudPartsScreen::Initialize(void* setup) {
    Lifetime state{this, setup};
    platform::RunWithRuntimeCleanup(Construct, ReleaseBase, &state);
    return this;
}
void CustomizeHudPartsScreen::Destroy() {
    Lifetime state{this, nullptr};
    platform::RunWithRuntimeCleanup(Destruct, ReleaseBase, &state);
}
CustomizeHudPartsScreen* CustomizeHudPartsScreen::Create(void* setup) {
    return CreateArgument(setup);
}
CustomizeHudPartsScreen* CustomizeHudPartsScreen::CreateArgument(void* const& setup) {
    Allocation state{setup};
    platform::RunWithRuntimeCleanup(AllocateAndConstruct, ReleaseAllocation, &state);
    return state.block;
}
}  // namespace nfs::frontend
