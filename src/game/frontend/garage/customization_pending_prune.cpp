#include "game/frontend/garage/customization_cart_detail.h"

namespace nfs::frontend {
namespace {
using customization_cart::At;
using customization_cart::PendingPartCarrier;

PendingPartCarrier* Carrier(SelectablePartLink* link) {
    return link != nullptr
        ? reinterpret_cast<PendingPartCarrier*>(reinterpret_cast<unsigned>(link) - 4u)
        : nullptr;
}

volatile PendingPartCarrier* Fields(PendingPartCarrier* carrier) {
    return carrier;
}

PendingPartCarrier* Next(PendingPartCarrier* carrier) {
    return Carrier(At<SelectablePartLink*>(carrier, 4));
}

PendingPartCarrier* End(SelectablePartLink* back) {
    // Native follows the held tail link to its next link, even on a bad ring.
    return Next(Carrier(back));
}

int PartSlot(PendingPartCarrier* carrier) {
    SelectablePartRecord* const selected = Fields(carrier)->selected;
    return __builtin_bit_cast(int, static_cast<volatile SelectablePartRecord*>(selected)->code);
}

void EraseCarrier(PendingPartCarrier* carrier) {
    auto* const link = reinterpret_cast<SelectablePartLink*>(
        reinterpret_cast<unsigned>(carrier) + 4u);
    SelectablePartLink* const next = static_cast<volatile SelectablePartLink*>(link)->next;
    SelectablePartLink* const previous = static_cast<volatile SelectablePartLink*>(link)->previous;
    static_cast<volatile SelectablePartLink*>(previous)->next = next;
    static_cast<volatile SelectablePartLink*>(next)->previous = previous;
    customization_cart::DeleteCarrier(carrier);
}

void PruneRelatedStyles(volatile CarCustomizeManager* owner,
                        SelectablePartLink*& cursor, SelectablePartLink*& back) {
    PendingPartCarrier* entry = Carrier(cursor);
    while (entry != End(back)) {
        const int slot = PartSlot(entry);
        if (slot < 0x4F || slot > 0x52) {
            entry = Next(entry);
            continue;
        }

        PendingPartCarrier* const doomed = entry;
        entry = Next(doomed);
        if (doomed == nullptr) {
            continue;
        }
        EraseCarrier(doomed);
        const unsigned count = __builtin_bit_cast(unsigned, owner->field_1bc);
        back = static_cast<SelectablePartLink*>(owner->field_1b8);
        owner->field_1bc = __builtin_bit_cast(int, count - 1u);
    }
    cursor = static_cast<SelectablePartLink*>(owner->field_1b4);
}
}  // namespace

void CarCustomizeManager::PruneUnretainedParts() {
    auto* const owner = static_cast<volatile CarCustomizeManager*>(this);
    SelectablePartLink* cursor = static_cast<SelectablePartLink*>(owner->field_1b4);
    PendingPartCarrier* entry = Carrier(cursor);
    SelectablePartLink* back = static_cast<SelectablePartLink*>(owner->field_1b8);

    for (;;) {
        if (entry == End(back)) {
            break;
        }
        if (Fields(entry)->marked != 0) {
            entry = Next(entry);
            continue;
        }
        if (PartSlot(entry) == 0x4D) {
            PruneRelatedStyles(owner, cursor, back);
        }

        PendingPartCarrier* const doomed = entry;
        entry = Next(doomed);
        if (doomed == nullptr) {
            continue;
        }
        EraseCarrier(doomed);
        const unsigned count = __builtin_bit_cast(unsigned, owner->field_1bc);
        cursor = static_cast<SelectablePartLink*>(owner->field_1b4);
        owner->field_1bc = __builtin_bit_cast(int, count - 1u);
        back = static_cast<SelectablePartLink*>(owner->field_1b8);
    }
    RefreshGarage();
}
}  // namespace nfs::frontend
