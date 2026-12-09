#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/screens/arrayscrollermenu.h"
#include "game/frontend/packages/package_manager.h"
#include "game/frontend/legacy/uitrackmapstreamer.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/career/safehouse_race_sheet.h"

#include <bit>
#include "core/fill.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::frontend {
void NFS_THISCALL Destroy_510a40(void*);
void* NFS_THISCALL Construct_588120(void*, void*);
void* NFS_THISCALL Link_5881f0(void*, void*);
void* NFS_THISCALL FindByName_5b5b70(void*, const char*);
void* NFS_THISCALL FindByName_5b7580(void*, const char*);
namespace {
template<class T> volatile T& At(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}

void* FindIcon(const char* scene, void* volatile& scratch) {
    if (scene == nullptr) return nullptr;
    // Native EBX holds the engine across the first lookup and its fallback.
    void* const engine = Global<void*>(NFS_AT(publishedFrontendController));
    if (TextLength(scene) == 0) return nullptr;
    void* found;
    if (Global<int>(NFS_AT(bss_0091D218)) > 0) {
        found = FEPackageManager::Current()->FindPackage(scene);
    } else {
        void* const root = At<void*>(engine, 0);
        found = FindByName_5b5b70(static_cast<unsigned char*>(root) + 0xd8, scene);
        if (found == nullptr) found = FindByName_5b7580(At<void*>(engine, 0), scene);
    }
    if (found == nullptr) return nullptr;
    return static_cast<FEPackage*>(found)->FindObjectByHash(
        reinterpret_cast<unsigned>(static_cast<const char*>(scratch)));
}
}
}


namespace nfs::frontend {
struct SafehouseRaceSheet::Lifetime {
    SafehouseRaceSheet* screen;
    void* setup;
    void* volatile* scratch = nullptr;
    volatile int credit = -1;
};
void SafehouseRaceSheet::ReleaseStage(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    const int credit = state.credit;
    state.credit = credit - 1;
    if (credit == 1) Destroy_510a40(&state.screen->map);
    else ::nfs::frontend::ArrayScrollerMenu::Destroy(state.screen);
}
void SafehouseRaceSheet::Unwind(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    if (state.credit >= 0)
        platform::RunWithRuntimeCleanup(ReleaseStage, Unwind, payload);
}
void SafehouseRaceSheet::ConstructBody(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const screen = state.screen;
    void* setup = state.setup;
    // Native ESI captures the setup before the base constructor.
    asm volatile("" : "+S"(setup) : : "memory");
    ArrayScrollerMenu::Initialize(screen, setup, 3, 3, 1);
    state.credit = 0;
    auto* const fields = static_cast<volatile SafehouseRaceSheet*>(screen);
    fields->base.table = NFS_AT(rdata_0089D768, 0x44);
    fields->races.table = NFS_AT(rdata_0089D768, 0x38);
    ::nfs::frontend::UITrackMapStreamer::Construct(
        reinterpret_cast<::nfs::frontend::UITrackMapStreamer*>(&screen->map));
    asm volatile("" : "+S"(setup) : : "memory");
    const unsigned char inRace = At<void*>(setup, 8) != nullptr;
    state.credit = 1;
    fields->inRace = inRace;
    fields->currentBinOnly = 1;
    fields->mappedIndex = 0;
    if (inRace == 0) {
        using Instance = void*();
        At<unsigned char>(CodeAt<Instance>(0x007a1fa0u)(), 0x58) = 0;
    }
    Global<unsigned>(NFS_AT(bss_0091CA40)) = 0;
    screen->BuildIconRows(*state.scratch);
    const char* const scene = fields->base.packageName;
    using Format = const char*(const char*, ...);
    const char* const mapName = CodeAt<Format>(0x00573140u)(
        reinterpret_cast<const char*>(NFS_AT(rdata_0089B148)));
    *state.scratch = const_cast<char*>(mapName);
    fields->mapWidget = FindIcon(scene, *state.scratch);
    if (fields->inRace != 0)
        ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(fields->base.packageName), 0xbde82fccu, 0x2f32a021u);
    else
        ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(fields->base.packageName), 0xbde82fccu, 0x84e4a54cu);
    screen->Refill();
    state.credit = -1;
}
SafehouseRaceSheet* SafehouseRaceSheet::Initialize(void* volatile& setupCell) {
    Lifetime state{this, setupCell, &setupCell};
    platform::RunWithRuntimeCleanup(ConstructBody, Unwind, &state);
    return this;
}

struct SafehouseRaceSheet::IconConstruction {
    void* element;
    void* block;
    void* result = nullptr;
    bool credited = true;
};
void SafehouseRaceSheet::ReleaseIcon(void* payload) {
    auto& state = *static_cast<IconConstruction*>(payload);
    if (state.credited) {
        state.credited = false;
        ::nfs::memory::runtime::Release(state.block);
    }
}
void SafehouseRaceSheet::ConstructIcon(void* payload) {
    auto& state = *static_cast<IconConstruction*>(payload);
    if (state.block != nullptr) state.result = Construct_588120(state.block, state.element);
    state.credited = false;
}
void SafehouseRaceSheet::BuildIconRows(void* volatile& scratch) {
    auto* const fields = static_cast<volatile SafehouseRaceSheet*>(this);
    const auto capacity = [fields] {
        return std::bit_cast<int>(static_cast<unsigned>(fields->races.columnStride) *
                                  static_cast<unsigned>(fields->races.visibleCount));
    };
    int index = 0;
    if (capacity() <= 0) return;
    do {
        const char* const scene = fields->base.packageName;
        ++index;
        using Format = const char*(const char*, ...);
        const char* const name = CodeAt<Format>(0x00573140u)(
            reinterpret_cast<const char*>(NFS_AT(rdata_0089D7FC)), index);
        scratch = const_cast<char*>(name);
        void* const element = FindIcon(scene, scratch);
        if (element != nullptr && At<int>(element, 0x18) == 1) {
            void* const block = memory::runtime::Allocate(0x14);
            scratch = block;
            IconConstruction state{element, block};
            platform::RunWithRuntimeCleanup(ConstructIcon, ReleaseIcon, &state);
            Link_5881f0(&races, state.result);
        }
    } while (index < capacity());
}
void SafehouseRaceSheet::DestroyBody(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const fields = static_cast<volatile SafehouseRaceSheet*>(state.screen);
    fields->base.table = NFS_AT(rdata_0089D768, 0x44);
    fields->races.table = NFS_AT(rdata_0089D768, 0x38);
    state.credit = 0;
    Destroy_510a40(&state.screen->map);
    state.credit = -1;
    ::nfs::frontend::ArrayScrollerMenu::Destroy(state.screen);
}
void SafehouseRaceSheet::Destroy() {
    Lifetime state{this, nullptr};
    platform::RunWithRuntimeCleanup(DestroyBody, Unwind, &state);
}
SafehouseRaceSheet* SafehouseRaceSheet::Delete(const volatile unsigned& flags) {
    Destroy();
    if ((flags & 1u) != 0) memory::runtime::Release(this);
    return this;
}
struct SafehouseRaceSheet::Allocation {
    void* const& setup;
    SafehouseRaceSheet* block = nullptr;
    SafehouseRaceSheet* result = nullptr;
    bool credited = false;
};
void SafehouseRaceSheet::ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    if (state.credited) {
        state.credited = false;
        ::nfs::memory::runtime::Release(state.block);
    }
}
void SafehouseRaceSheet::AllocateBody(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    state.block = static_cast<SafehouseRaceSheet*>(memory::runtime::Allocate(sizeof(SafehouseRaceSheet)));
    state.credited = true;
    if (state.block != nullptr) {
        void* setup = static_cast<void* const volatile&>(state.setup);
        state.result = state.block->Initialize(setup);
    }
    state.credited = false;
}
SafehouseRaceSheet* SafehouseRaceSheet::Create(void* const& setup) {
    Allocation state{setup};
    platform::RunWithRuntimeCleanup(AllocateBody, ReleaseAllocation, &state);
    return state.result;
}
}  // namespace nfs::frontend
