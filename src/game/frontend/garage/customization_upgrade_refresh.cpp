#include "game/attrib/vehicle/junkman_slot_operations.h"
#include "game/frontend/garage/car_render_record_index.h"
#include "game/frontend/garage/customization_part_offers.h"
#include "game/frontend/garage/customization_cart_detail.h"
#include "game/frontend/garage/customization_state_detail.h"

namespace nfs::frontend {
void* NFS_THISCALL ElementForIndex_56f250(void*, unsigned, unsigned);

namespace {
using namespace customization_state;

unsigned OrdinalBase(unsigned group) {
    switch (group) {
        case 0:
        case 2:
        case 5:
        case 6:
            return 3;
        case 1:
        case 3:
        case 4:
            return 4;
        default:
            return ~0u;
    }
}

void InitializeGroupProbe(SelectablePartRecord& row, unsigned group) {
    auto* const fields = static_cast<volatile SelectablePartRecord*>(&row);
    fields->record = nullptr;
    fields->code = 0;
    fields->category = group;
    fields->disabled = 1;
    fields->flags = 1;
    fields->score = 0;
    fields->bitField = 0;
    fields->table = NFS_AT(rdata_008B7518);
}

// Native state0 protects only the measured stack record during each check.
struct UpgradeProbe {
    CarCustomizeManager* owner;
    SelectablePartRecord* row;
    unsigned group;
    unsigned index;
    bool armed;
    unsigned char selection;

    static void Measure(void* data) {
        auto& probe = *static_cast<UpgradeProbe*>(data);
        const unsigned base = OrdinalBase(probe.group);
        const unsigned index = probe.index;
        const int levels = attrib::JunkmanSlotOperations::ReadMaxLevel(Vehicle(probe.owner),
            __builtin_bit_cast(int, probe.group));
        const unsigned ordinal = base + index - static_cast<unsigned>(levels) + 1u;
        probe.selection = static_cast<unsigned char>(
            CustomizationPartOffers::SelectionStatus(probe.row, ordinal));
        probe.armed = false;
    }

    static void Unwind(void* data) {
        auto& probe = *static_cast<UpgradeProbe*>(data);
        if (probe.armed) {
            probe.armed = false;
            SelectablePartRecord::RestoreBaseDispatchStorage(probe.row);
        }
    }
};

void DeleteRow(void* row) {
    using Delete = void NFS_THISCALL(void*, unsigned);
    void* const table = At<void*>(row, 0);
    At<Delete*>(table, 0)(row, 1);
}

void RemoveGroupSelection(CarCustomizeManager* owner, unsigned group) {
    SelectablePartRecord key;
    InitializeGroupProbe(key, group);
    static_cast<volatile SelectablePartRecord*>(&key)->kind = 0;
    SelectedPartNode* const found = owner->FindPartBySlot(&key);
    // Native normal destruction resets only the key's dispatch table here.
    static_cast<volatile SelectablePartRecord*>(&key)->table = NFS_AT(rdata_008B7518);
    if (found == nullptr) {
        return;
    }
    auto* const link = reinterpret_cast<volatile SelectablePartLink*>(&found->link);
    SelectablePartLink* const next = link->next;
    SelectablePartLink* const previous = link->previous;
    static_cast<volatile SelectablePartLink*>(previous)->next = next;
    static_cast<volatile SelectablePartLink*>(next)->previous = previous;
    DeleteRow(found);
    // The deleting callback precedes this fresh count read and decrement.
    auto* const fields = View(owner);
    fields->field_1bc = __builtin_bit_cast(int,
        static_cast<unsigned>(fields->field_1bc) - 1u);
}

SelectablePartRecord* MakeGroupSelection(unsigned group, unsigned level) {
    SelectablePartRecord* const row = customization_cart::AllocateRecord();
    if (row != nullptr) {
        auto* const fields = static_cast<volatile SelectablePartRecord*>(row);
        fields->record = nullptr;
        fields->code = 0;
        fields->score = 0;
        fields->table = NFS_AT(rdata_008B7518);
        fields->kind = level;
        fields->category = group;
        fields->disabled = 1;
        fields->flags = 1;
        fields->bitField = 0;
    }
    return row;
}

bool IsInstalledSelection(CarCustomizeManager* owner, SelectablePartRecord* row) {
    if (row == nullptr) {
        return false;
    }
    auto* const fields = static_cast<volatile SelectablePartRecord*>(row);
    if (fields->disabled != 0) {
        const unsigned char bitField = fields->bitField;
        void* const car = View(owner)->field_4;
        const unsigned group = fields->category;
        void* const database = CurrentDatabase();
        void* const record = RecordAt_56f100(database, At<unsigned char>(car, 0x10));
        if (bitField != 0) {
            return (At<unsigned>(record, 0x134) & (1u << (group & 31u))) != 0;
        }
        return fields->kind == At<unsigned>(record, 0x118u + group * 4u);
    }

    void* const database = CurrentDatabase();
    void* const car = View(owner)->field_4;
    const unsigned code = fields->code;
    void* const record = RecordAt_56f100(database, At<unsigned char>(car, 0x10));
    void* const freshCar = View(owner)->field_4;
    const unsigned carKind = FindCarRenderRecordIndex(freshCar);
    void* const installed = ElementForIndex_56f250(record, carKind, code);
    return installed == fields->record;
}

unsigned SelectionFlags(CarCustomizeManager* owner, SelectablePartRecord* row,
                        unsigned ordinal) {
    unsigned flags = 1;
    if (static_cast<unsigned char>(
            CustomizationPartOffers::SelectionStatus(row, ordinal)) != 0) {
        flags = 2;
    } else if (static_cast<unsigned char>(
                   CustomizationPartOffers::ProgressStatus(row, ordinal)) != 0) {
        flags = 3;
    }
    if (IsInstalledSelection(owner, row)) {
        flags |= 0x10;
    } else if (owner->FindMatchingPart(row) != nullptr) {
        flags |= 0x20;
    }
    return flags;
}
} // namespace

void CarCustomizeManager::RefreshUpgradeGroup(unsigned group) {
    const int count = attrib::JunkmanSlotOperations::ReadMaxLevel(Vehicle(this),
        __builtin_bit_cast(int, group));
    if (count <= 0) {
        return;
    }

    SelectablePartRecord measured;
    InitializeGroupProbe(measured, group);
    unsigned chosen = 0;
    for (unsigned index = 0; __builtin_bit_cast(int, index) < count; ++index) {
        static_cast<volatile SelectablePartRecord*>(&measured)->kind = index + 1u;
        UpgradeProbe probe{this, &measured, group, index, true, 0};
        platform::RunWithRuntimeCleanup(&UpgradeProbe::Measure, &UpgradeProbe::Unwind,
            &probe);
        if (probe.selection == 0) {
            chosen = index + 1u;
        }
    }
    if (chosen == 0) {
        return;
    }

    RemoveGroupSelection(this, group);
    SelectablePartRecord* const row = MakeGroupSelection(group, chosen);
    const unsigned base = OrdinalBase(group);
    const int levels = attrib::JunkmanSlotOperations::ReadMaxLevel(Vehicle(this),
        __builtin_bit_cast(int, group));
    const unsigned ordinal = base + chosen - static_cast<unsigned>(levels) + 1u;
    const unsigned flags = SelectionFlags(this, row, ordinal);
    // Allocation failure follows the native unchecked tail, including callbacks.
    auto* const fields = static_cast<volatile SelectablePartRecord*>(Opaque(row));
    fields->flags = flags;
    fields->score = Value_7aef70(Instance(), row);
    ReplacePendingPart(row);
    DeleteRow(row);
}

void CarCustomizeManager::RefreshUpgradeSelections() {
    for (unsigned group = 0; group < 7u; ++group) {
        RefreshUpgradeGroup(group);
    }
}
} // namespace nfs::frontend
