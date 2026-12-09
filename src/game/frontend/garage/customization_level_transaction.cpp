#include "game/frontend/garage/customization_state_detail.h"
#include "game/frontend/garage/customization_cart_detail.h"

namespace nfs::frontend {
namespace {
using namespace customization_state;
using LevelWord __attribute__((may_alias)) = unsigned;

// The record has seven normal level words followed by the disabled mask.
// Native indexed stores are unchecked; calculate wrapped addresses explicitly.
volatile LevelWord& RecordLevel(void* record, unsigned slot) {
    return At<LevelWord>(record, 0x118u + slot * 4u);
}

unsigned LevelBit(unsigned slot) {
    return 1u << (slot & 31u);
}
} // namespace

void CarCustomizeManager::ApplyPreviewLevel(unsigned slot, unsigned value) {
    if (value == 7u) {
        At<unsigned>(this, 0x150) |= LevelBit(slot);
    } else {
        At<LevelWord>(this, 0x134u + slot * 4u) = value;
    }
    Test_56f210(Record(this), Vehicle(this));
}

void CarCustomizeManager::CommitCustomizationLevel(unsigned slot, unsigned value) {
    const unsigned arguments[2]{slot, value};
    CommitCustomizationLevelIncoming(arguments);
}

void CarCustomizeManager::CommitCustomizationLevelIncoming(
    const volatile unsigned* arguments) {
    void* const database = CurrentDatabase();
    const unsigned char index = CurrentCustomizationIndex(this);
    void* const record = RecordAt_56f100(database, index);
    // Native 7A4C42/48 read both actual words after the record lookup.
    const unsigned slot = arguments[0];
    const unsigned value = arguments[1];
    if (value == 7u) {
        const unsigned bit = LevelBit(slot);
        At<unsigned>(record, 0x134) |= bit;
        if (!Test_56f210(record, Vehicle(this))) {
            At<unsigned>(record, 0x134) &= ~bit;
            Test_56f210(record, Vehicle(this));
        }
    } else {
        RecordLevel(record, slot) = value;
        if (!Test_56f210(record, Vehicle(this))) {
            RecordLevel(record, slot) = 0;
            Test_56f210(record, Vehicle(this));
        }
    }
    // The slot stays held; the actual value is read again after validation.
    ApplyPreviewLevel(slot, arguments[1]);
}

bool CarCustomizeManager::HasPendingCustomization() {
    using customization_cart::PendingPartCarrier;
    void* const sentinel = reinterpret_cast<void*>(reinterpret_cast<unsigned>(this) + 0x1b4u);
    void* link = View(this)->field_1b4;
    while (link != sentinel) {
        auto* const carrier = reinterpret_cast<volatile PendingPartCarrier*>(
            link != nullptr ? reinterpret_cast<unsigned>(link) - 4u : 0u);
        SelectablePartRecord* const selected = carrier->selected;
        bool checkMarked = true;
        if (selected != nullptr && At<unsigned char>(selected, 0x1c) == 0) {
            const unsigned code = At<unsigned>(selected, 0x10) - 0x4fu;
            if (code <= 0x38u && (code < 4u || code > 53u)) {
                checkMarked = false;
            }
        }
        if (checkMarked && carrier->marked != 0) {
            return true;
        }
        link = carrier->link.next;
    }
    return false;
}
} // namespace nfs::frontend
