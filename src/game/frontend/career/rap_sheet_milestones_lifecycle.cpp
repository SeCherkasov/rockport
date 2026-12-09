#include "game/frontend/screens/arrayscrollermenu.h"
#include "game/frontend/packages/package_manager.h"
#include "game/frontend/legacy/uitrackmapstreamer.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/career/rap_sheet_milestones_detail.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include <bit>

namespace nfs::frontend {
using namespace milestones_detail;
struct RapSheetMilestonesScreen::Lifetime {
    RapSheetMilestonesScreen* screen;
    volatile unsigned* scratch = nullptr;
    void* setup = nullptr;
    int credit = -1;
    static void ReleasePlacement(void* payload) {
        auto& state = *static_cast<Lifetime*>(payload);
        state.credit = 0;
        ::nfs::memory::runtime::Release(Pointer(*state.scratch));
    }
};
void RapSheetMilestonesScreen::Unwind(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    if (state.credit > 0) {
        platform::RunWithRuntimeCleanup(Lifetime::ReleasePlacement, Unwind, payload);
    }
    if (state.credit == 0) {
        state.credit = -1;
        ::nfs::frontend::ArrayScrollerMenu::Destroy(state.screen);
    }
}
void* RapSheetMilestonesScreen::FindIcon(const char* package, const volatile unsigned& key) {
    if (package == nullptr) return nullptr;
    void* const wrapper = Engine();
    if (TextLength(package) == 0) return nullptr;
    void* found;
    if (Global<int>(NFS_AT(bss_0091D218)) > 0) {
        found = FEPackageManager::Current()->FindPackage(package);
    } else {
        void* const object = At<void*>(wrapper, 0);
        found = FindByName_5b5b70(Field(object, 0xd8), package);
        if (found == nullptr) found = FindByName_5b7580(At<void*>(wrapper, 0), package);
    }
    if (found == nullptr) return nullptr;
    return FindByMatcher(found, Pointer(key));
}
void RapSheetMilestonesScreen::BuildIconRows(volatile unsigned& scratch) {
    auto& fields = *static_cast<volatile RapSheetMilestonesScreen*>(this);
    unsigned index = 0;
    unsigned columns = static_cast<unsigned>(fields.milestones.columnStride);
    unsigned rows = static_cast<unsigned>(fields.milestones.visibleCount);
    if (std::bit_cast<int>(columns * rows) > 0) {
        do {
            const char* const package = fields.base.packageName;
            index += 1u;
            scratch = str::HashFormatted(Text(NFS_AT(rdata_0089D7FC)), index);
            void* const widget = FindIcon(package, scratch);
            if (widget != nullptr && At<unsigned>(widget, 0x18) == 1) {
                Lifetime state{this, &scratch};
                scratch = reinterpret_cast<unsigned>(memory::runtime::Allocate(0x14));
                state.credit = 2;
                struct NodeConstruction {
                    Lifetime* state;
                    void* widget;
                    void* result = nullptr;
                    static void Construct(void* payload) {
                        auto& node = *static_cast<NodeConstruction*>(payload);
                        void* const block = Pointer(*node.state->scratch);
                        if (block != nullptr) node.result = Construct_588120(block, node.widget);
                        node.state->credit = 0;
                    }
                    static void Release(void* payload) {
                        auto& node = *static_cast<NodeConstruction*>(payload);
                        if (node.state->credit == 2) Lifetime::ReleasePlacement(node.state);
                    }
                } node{&state, widget};
                platform::RunWithRuntimeCleanup(NodeConstruction::Construct, NodeConstruction::Release, &node);
                Link_5881f0(&milestones, node.result);
            }
            rows = static_cast<unsigned>(fields.milestones.visibleCount);
            columns = static_cast<unsigned>(fields.milestones.columnStride);
        } while (std::bit_cast<int>(index) < std::bit_cast<int>(rows * columns));
    }
    const char* const package = fields.base.packageName;
    scratch = str::HashFormatted(Text(NFS_AT(rdata_0089B148)));
    fields.mapWidget = FindIcon(package, scratch);
}
void RapSheetMilestonesScreen::ConstructBody(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const screen = state.screen;
    void* setup = state.setup;
    asm volatile("" : "+S"(setup) : : "memory");
    ArrayScrollerMenu::Initialize(screen, setup, 3, 3, 1);
    auto& fields = *static_cast<volatile RapSheetMilestonesScreen*>(screen);
    fields.base.table = NFS_AT(rdata_0089EED0, 0xc);
    fields.milestones.table = NFS_AT(rdata_0089EED0);
    asm volatile("" : "+S"(setup) : : "memory");
    fields.inRace = At<unsigned>(setup, 8) != 0;
    fields.map = nullptr;
    state.credit = 0;
    Global<unsigned>(NFS_AT(bss_0091CA44)) = 0;
    *state.scratch = reinterpret_cast<unsigned>(memory::runtime::Allocate(0xd0));
    state.credit = 1;
    void* block = Pointer(*state.scratch);
    if (block != nullptr) {
        block = ::nfs::frontend::UITrackMapStreamer::Construct(
            reinterpret_cast<::nfs::frontend::UITrackMapStreamer*>(block));
    }
    fields.map = static_cast<UITrackMapStreamer*>(block);
    state.credit = 0;
    screen->BuildIconRows(*state.scratch);
    const unsigned language = fields.inRace != 0 ? 0x578b767bu : 0x216f1b81u;
    ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(fields.base.packageName), 0xbde82fccu, language);
    screen->BuildRows();
    state.credit = -1;
}
RapSheetMilestonesScreen* RapSheetMilestonesScreen::Initialize(volatile unsigned& setupCell) {
    Lifetime state{this, &setupCell, Pointer(setupCell)};
    platform::RunWithRuntimeCleanup(ConstructBody, Unwind, &state);
    return this;
}
void RapSheetMilestonesScreen::DestroyBody(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto& fields = *static_cast<volatile RapSheetMilestonesScreen*>(state.screen);
    fields.base.table = NFS_AT(rdata_0089EED0, 0xc);
    fields.milestones.table = NFS_AT(rdata_0089EED0);
    void* const map = fields.map;
    state.credit = 0;
    if (map != nullptr) Slot<DropFn>(map, 0)(map, 1);
    state.credit = -1;
    ::nfs::frontend::ArrayScrollerMenu::Destroy(state.screen);
}
void RapSheetMilestonesScreen::Destroy() {
    Lifetime state{this};
    platform::RunWithRuntimeCleanup(DestroyBody, Unwind, &state);
}
RapSheetMilestonesScreen* RapSheetMilestonesScreen::Delete(const volatile unsigned& flags) {
    Destroy();
    if ((reinterpret_cast<const volatile unsigned char&>(flags) & 1u) != 0)
        memory::runtime::Release(this);
    return this;
}
struct RapSheetMilestonesScreen::Allocation {
    void* const& setup;
    RapSheetMilestonesScreen* block = nullptr;
    RapSheetMilestonesScreen* result = nullptr;
    bool credited = false;
};
void RapSheetMilestonesScreen::ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    if (!state.credited) return;
    state.credited = false;
    ::nfs::memory::runtime::Release(state.block);
}
void RapSheetMilestonesScreen::AllocateBody(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    state.block = static_cast<RapSheetMilestonesScreen*>(memory::runtime::Allocate(0xec));
    state.credited = true;
    if (state.block != nullptr) {
        unsigned setup = reinterpret_cast<unsigned>(static_cast<void* const volatile&>(state.setup));
        state.result = state.block->Initialize(setup);
    }
    state.credited = false;
}
RapSheetMilestonesScreen* RapSheetMilestonesScreen::Create(void* const& setup) {
    Allocation state{setup};
    platform::RunWithRuntimeCleanup(AllocateBody, ReleaseAllocation, &state);
    return state.result;
}
}  // namespace nfs::frontend
