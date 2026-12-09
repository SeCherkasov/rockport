#include "game/attrib/vehicle/junkman_slot_operations.h"
#include "game/frontend/garage/car_render_record_index.h"
#include "game/frontend/garage/customization_part_offers.h"
#include "game/frontend/garage/customization_cart_detail.h"
#include "game/frontend/garage/customization_state_detail.h"

namespace nfs::frontend {
void* NFS_THISCALL ElementForIndex_56f250(void*, unsigned, unsigned);

namespace {
using namespace customization_state;

int OrdinalBase(unsigned kind) {
    switch (kind) {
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
            return -1;
    }
}

SelectablePartRecord* MakeUpgradeRow(unsigned kind, unsigned level) {
    auto* const row = customization_cart::AllocateRecord();
    if (row != nullptr) {
        auto* const fields = static_cast<volatile SelectablePartRecord*>(row);
        fields->record = nullptr;
        fields->code = 0;
        fields->score = 0;
        fields->table = NFS_AT(rdata_008B7518);
        fields->kind = level;
        fields->category = kind;
        fields->disabled = 1;
        fields->flags = 1;
        fields->bitField = 0;
    }
    return row;
}

bool IsInstalledUpgrade(CarCustomizeManager* owner, SelectablePartRecord* row) {
    if (row == nullptr) {
        return false;
    }
    auto* const fields = static_cast<volatile SelectablePartRecord*>(row);
    if (fields->disabled != 0) {
        const unsigned char bitField = fields->bitField;
        void* const car = View(owner)->field_4;
        const unsigned kind = fields->category;
        void* const database = CurrentDatabase();
        const unsigned char index = At<unsigned char>(car, 0x10);
        void* const record = RecordAt_56f100(database, index);
        if (bitField != 0) {
            return (At<unsigned>(record, 0x134) & (1u << (kind & 31u))) != 0;
        }
        // The selected level is read after the database callback.
        const unsigned level = fields->kind;
        return level == At<unsigned>(record, 0x118u + kind * 4u);
    }

    void* const database = CurrentDatabase();
    void* const car = View(owner)->field_4;
    const unsigned code = fields->code;
    const unsigned char index = At<unsigned char>(car, 0x10);
    void* const record = RecordAt_56f100(database, index);
    void* const freshCar = View(owner)->field_4;
    const unsigned carKind = FindCarRenderRecordIndex(freshCar);
    void* const installed = ElementForIndex_56f250(record, carKind, code);
    return installed == fields->record;
}

unsigned RowStatus(CarCustomizeManager* owner, SelectablePartRecord* row,
                   unsigned ordinal) {
    unsigned status = 1;
    if (CustomizationPartOffers::SelectionStatus(row, ordinal) != 0) {
        status = 2;
    } else if (static_cast<unsigned char>(
                   CustomizationPartOffers::ProgressStatus(row, ordinal)) != 0) {
        status = 3;
    }
    if (IsInstalledUpgrade(owner, row)) {
        status |= 0x10;
    } else if (owner->FindMatchingPart(row) != nullptr) {
        status |= 0x20;
    }
    return status;
}

void AppendUpgradeRow(SelectablePartList* list, SelectablePartRecord* row) {
    auto* const head = reinterpret_cast<volatile SelectablePartLink*>(&list->head);
    auto* const link = reinterpret_cast<SelectablePartLink*>(
        reinterpret_cast<unsigned>(row) + 4u);
    SelectablePartLink* const tail = head->previous;
    static_cast<volatile SelectablePartLink*>(tail)->next = link;
    head->previous = link;
    static_cast<volatile SelectablePartLink*>(link)->previous = tail;
    static_cast<volatile SelectablePartLink*>(link)->next = &list->head;
}
} // namespace

void CarCustomizeManager::BuildUpgradeRows(unsigned kind, SelectablePartList* list) {
    const unsigned arguments[2]{kind, reinterpret_cast<unsigned>(list)};
    BuildUpgradeRowsIncoming(arguments);
}

void CarCustomizeManager::BuildUpgradeRowsIncoming(const volatile unsigned* arguments) {
    unsigned kind = arguments[0];
    const int rows = attrib::JunkmanSlotOperations::ReadMaxLevel(Vehicle(this), __builtin_bit_cast(int, kind));
    void* const scale = Global<void*>(NFS_AT(data_00905EA0));
    const unsigned totalBits = static_cast<unsigned>(rows) * At<unsigned>(scale, 8);
    const int total = __builtin_bit_cast(int, totalBits);
    unsigned round = 0;
    while (__builtin_bit_cast(int, round) < total) {
        SelectablePartRecord* const row = MakeUpgradeRow(kind, round + 1u);
        const unsigned base = static_cast<unsigned>(OrdinalBase(kind));
        // Original kind is read again after allocation, including the first pass.
        const unsigned currentKind = arguments[0];
        const int levels = attrib::JunkmanSlotOperations::ReadMaxLevel(Vehicle(this),
            __builtin_bit_cast(int, currentKind));
        const unsigned ordinal = base + round - static_cast<unsigned>(levels) + 1u;
        const unsigned status = RowStatus(this, row, ordinal);
        auto* const fields = static_cast<volatile SelectablePartRecord*>(Opaque(row));
        fields->flags = status;
        const unsigned score = Value_7aef70(Instance(), row);
        // The second actual formal is read after ranking, before publishing score.
        auto* const list = reinterpret_cast<SelectablePartList*>(arguments[1]);
        fields->score = score;
        AppendUpgradeRow(list, row);
        ++round;
        if (__builtin_bit_cast(int, round) < total) {
            kind = arguments[0];
        }
    }
}
} // namespace nfs::frontend
