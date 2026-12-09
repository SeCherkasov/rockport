#include "game/frontend/garage/customization_mode.h"
#include "game/frontend/garage/selectable_part_record.h"
#include "game/attrib/vehicle/junkman_slot_operations.h"
#include "game/frontend/garage/carcustomizemanager.h"
#include "game/frontend/garage/customization_part_offers.h"
#include "game/frontend/garage/performance_upgrade_detail.h"

namespace nfs::frontend {

namespace {
using SwatchFn = void* NFS_THISCALL(void* menu, unsigned owner, int kind);
using IsInstalledFn = bool NFS_THISCALL(void* menu, void* row);
using RejectsFn = unsigned NFS_THISCALL(void* menu, void* row);
using JunkmanFlagFn = bool NFS_THISCALL(void* menu, unsigned index);
using ElementFn = void* NFS_THISCALL(void* record, unsigned rank, unsigned index);
using FindOptionFn = void* NFS_THISCALL(void* menu, const void* key);
} // namespace

struct PerformanceUpgradeScreen::CandidateRows {
    PerformanceUpgradeScreen* screen;
    int kind;
    UpgradeOptionLink head;
};

void PerformanceUpgradeScreen::Setup() {
    BindDetailWidgets();
    InitializeGauges();
    CandidateRows rows {
        this, SelectUpgradeKind(), {
            nullptr, nullptr
        }
    };
    At<UpgradeOptionLink*>(&rows.head, 0) = &rows.head;
    At<UpgradeOptionLink*>(&rows.head, 4) = &rows.head;
    platform::RunWithRuntimeCleanup(PopulateRows, ReleaseCandidates, &rows);
}

void PerformanceUpgradeScreen::PopulateRows(void* payload) {
    auto& rows = *static_cast<CandidateRows*>(payload);
    rows.screen->GatherCandidateRows(rows);
    rows.screen->AppendCandidateRows(rows);
    rows.screen->AppendJunkmanOption(rows.kind);
    rows.screen->SelectInstalledUpgrade(rows.kind);
    RefreshSlot(rows.screen);
}

void PerformanceUpgradeScreen::ReleaseCandidates(void* payload) {
    auto& rows = *static_cast<CandidateRows*>(payload);
    reinterpret_cast<::nfs::frontend::SelectablePartList*>(&rows.head)->Clear();
}

void PerformanceUpgradeScreen::GatherCandidateRows(CandidateRows& rows) {
    const int kind = rows.kind;
    auto& list = rows.head;
    bool stock = false;
    if (::nfs::frontend::customization_mode::IsBackRoom() != 0 && ((At<unsigned char>(Game(), 0x12c) & 1u) != 0 || Global<unsigned char>(NFS_AT(bss_009B9E8D)) != 0) && CarRank() != 0x29) {
        stock = true;
    }
    if (stock) {
        void* swatch = nullptr;
        if (::nfs::frontend::customization_mode::IsBackRoom() == 0) {
            swatch = ::nfs::CodeAt<SwatchFn>(0x007b5ef0u)(
                Menu(), View(this)->parts.category, 7);
        }
        auto* const row = NewOption(kind);
        AppendOption(this, row, 7, swatch, 0u);
        if (::nfs::CodeAt<IsInstalledFn>(0x007a4df0u)(Menu(), row)) {
            MarkOption(row, 0x10u);
        }
        else if (::nfs::CodeAt<RejectsFn>(0x007aeca0u)(Menu(), row) != 0) {
            MarkOption(row, 0x20u);
        }
    }
    else {
        static_cast<CarCustomizeManager*>(Menu())->BuildUpgradeRows(
            static_cast<unsigned>(kind), reinterpret_cast<SelectablePartList*>(&list));
    }
}

void PerformanceUpgradeScreen::AppendCandidateRows(CandidateRows& rows) {
    const int kind = rows.kind;
    auto& list = rows.head;
    int number = 1;
    for (UpgradeOptionLink* link = At<UpgradeOptionLink*>(&list, 0);
        link != &list;link = At<UpgradeOptionLink*>(&list, 0)) {
        UpgradeOptionLink* const next = At<UpgradeOptionLink*>(link, 0);
        UpgradeOptionLink* const previous = At<UpgradeOptionLink*>(link, 4);
        At<UpgradeOptionLink*>(previous, 0) = next;
        At<UpgradeOptionLink*>(next, 4) = previous;
        auto* const row = reinterpret_cast<PerformanceUpgradeOption*>(reinterpret_cast<unsigned char*>(link)-4);
        const int bonus = LevelBonus(kind);
        const int level = At<int>(row, 0x14);
        const int top = attrib::JunkmanSlotOperations::ReadMaxLevel(Car(), kind);
        void* const swatch = ::nfs::CodeAt<SwatchFn>(0x007b5ef0u)(
            Menu(), View(this)->parts.category, WrappedLevel(level, bonus, top));
        const unsigned extra = CustomizationPartOffers::SelectionStatus(
            reinterpret_cast<const SelectablePartRecord*>(row), 0);
        AppendOption(this, row, number, swatch, extra);
        number = __builtin_bit_cast(int, static_cast<unsigned>(number)+1u);
    }
}

void PerformanceUpgradeScreen::AppendJunkmanOption(int kind) {
    void* const game = Game();
    void* const profile = At<void*>(game, 0x10);
    bool offer;
    if (((At<unsigned>(profile, 0xac) >> 13) & 1u) != 0 && (At<unsigned char>(game, 0x12c) & 1u) == 0) {
        offer = true;
    }
    else {
        offer = At<unsigned char>(profile, 0x90dc) != 0 && CarRank() != 0x29;
    }
    if (offer && attrib::JunkmanSlotOperations::HasPart(
        static_cast<attrib::CollectionHandle*>(Car()), kind)) {
        auto* const row = NewOption(kind);
        AppendOption(this, row, 7, nullptr, 0u);
        if (row != nullptr) {
            bool fitted;
            if (At<unsigned char>(row, 0x1c) == 0) {
                const unsigned index = At<unsigned>(row, 0x10);
                void* const record = CarRecord();
                const unsigned rank = static_cast<unsigned>(CarRank());
                fitted = ::nfs::Named<ElementFn>(&::nfs::frontend::ElementForIndex_56f250)(
                    record, rank, index) == At<void*>(row, 0xc);
            }
            else if (At<unsigned char>(row, 0x28) != 0) {
                fitted = ::nfs::Named<JunkmanFlagFn>(&::nfs::sweep04::TestFlagBit_7a4cd0)(
                    Menu(), static_cast<unsigned>(At<int>(row, 0x18)));
            }
            else {
                const int slot = At<int>(row, 0x18);
                void* const record = CarRecord();
                fitted = At<int>(row, 0x14) == At<int>(record, 0x118u + static_cast<unsigned>(slot) * 4u);
            }
            if (fitted) {
                MarkOption(row, 0x10u);
            }
            else if (::nfs::CodeAt<RejectsFn>(0x007aeca0u)(Menu(), row) != 0) {
                MarkOption(row, 0x20u);
            }
        }
        else if (::nfs::CodeAt<RejectsFn>(0x007aeca0u)(Menu(), row) != 0) {
            MarkOption(row, 0x20u);
        }
    }
}

void PerformanceUpgradeScreen::SelectInstalledUpgrade(int kind) {
    if (::nfs::frontend::customization_mode::IsBackRoom() != 0 && ((At<unsigned char>(Game(), 0x12c) & 1u) != 0 || Global<unsigned char>(NFS_AT(bss_009B9E8D)) != 0)) {
        SelectRow(1);
    }
    else {
        void* const record = CarRecord();
        int position = At<int>(record, 0x118u + static_cast<unsigned>(kind) * 4u);
        PerformanceUpgradeOption local;
        InitOption(&local, kind, 0, 0);
        void* const found = ::nfs::Named<FindOptionFn>(&::nfs::frontend::FindByKey_7aeb90)(Menu(), &local);
        if (found != nullptr) {
            position = At<int>(At<void*>(found, 0xc), 0x14);
        }
        SelectRow(position);
    }
}

void PerformanceUpgradeScreen::SelectRow(int row) {
    if (View(this)->parts.menu.active != 0) {
        At<unsigned char>(&parts, 0x11c) = 0;
        View(this)->parts.menu.selectionPending = 1;
        View(this)->parts.menu.selectionRestored = 0;
        View(this)->parts.menu.selectionWord = 0;
    }
    Slot<void NFS_THISCALL(void*, int)>(&parts.menu.scroller, 0x40)(&parts.menu.scroller, row);
}
} // namespace nfs::frontend
