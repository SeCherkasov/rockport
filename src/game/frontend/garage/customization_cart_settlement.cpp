#include "game/frontend/garage/customization_mode.h"
#include "game/frontend/map/marker_record_bank.h"
#include "game/frontend/garage/carcustomizemanager.h"
#include "game/frontend/garage/customization_cart_settlement_detail.h"

namespace nfs::frontend {
using namespace customization_cart;

void CarCustomizeManager::SettlePendingPart(PendingPartCarrier* carrier,
    SelectablePartRecord* heldPart) {
    auto* const fields = static_cast<volatile PendingPartCarrier*>(carrier);
    if (static_cast<volatile SelectablePartRecord*>(heldPart)->code == 0x72) {
        return;
    }
    if (::nfs::frontend::customization_mode::IsBackRoom() != 0) {
        auto* const released = static_cast<volatile SelectablePartRecord*>(fields->selected);
        if (released->disabled != 0) {
            MarkerRecordBank(&::nfs::frontend::CareerMarkerRecords()).ReleaseCategory(released->category);
        } else {
            MarkerRecordBank(&::nfs::frontend::CareerMarkerRecords()).ReleasePart(released->code);
        }
        return;
    }
    SelectablePartRecord* const saved = fields->saved;
    auto* const priced = static_cast<volatile SelectablePartRecord*>(fields->selected);
    const unsigned price = priced->score;
    const unsigned owed = price - TradeIn(saved);
    void* const profile = CurrentProfile();
    if (std::bit_cast<int>(owed) >= 0) {
        SubtractClamped_56d7a0(reinterpret_cast<void*>(
            reinterpret_cast<unsigned>(profile) + 0xA8u), owed);
    } else {
        At<unsigned>(profile, 0xB4) = At<unsigned>(profile, 0xB4) - owed;
    }
}

void CarCustomizeManager::PublishPendingPart(SelectablePartRecord* heldPart,
    void* heldStats) {
    auto* const part = static_cast<volatile SelectablePartRecord*>(heldPart);
    if (part->disabled != 0) {
        const unsigned kind = part->kind;
        const unsigned category = part->category;
        CommitCustomizationLevel(category, kind);
        return;
    }
    void* const profile = CurrentProfile();
    void* const car = View(this)->field_4;
    void* const item = part->record;
    const unsigned code = part->code;
    const unsigned char index = At<unsigned char>(car, 0x10);
    void* const target = RecordAt_56f100(reinterpret_cast<void*>(
        reinterpret_cast<unsigned>(profile) + 0x414u), index);
    Store_56f270(target, code, item);
    PublishPart(code, item);
    attrib::Apply_7af330(this, heldPart, heldStats);
}

void CarCustomizeManager::ClearPendingCarriers() {
    auto* const head = reinterpret_cast<SelectablePartLink*>(&field_1b4);
    auto* link = static_cast<SelectablePartLink*>(View(this)->field_1b4);
    while (link != head) {
        link->Unlink();
        PendingPartCarrier* const carrier = Opaque(Carrier(link));
        if (carrier != nullptr) {
            DeleteCarrier(carrier);
        }
        link = static_cast<SelectablePartLink*>(View(this)->field_1b4);
    }
}

void CarCustomizeManager::ApplyPendingParts() {
    void* const profile = CurrentProfile();
    void* const car = View(this)->field_4;
    const unsigned char index = At<unsigned char>(car, 0x11);
    void* const heldStats = RecordAt_56f120(reinterpret_cast<void*>(
        reinterpret_cast<unsigned>(profile) + 0x414u), index);
    auto* const head = reinterpret_cast<SelectablePartLink*>(&field_1b4);
    PendingPartCarrier* const end = Carrier(head);
    PendingPartCarrier* carrier = Opaque(Carrier(
        static_cast<SelectablePartLink*>(View(this)->field_1b4)));
    while (carrier != end) {
        auto* const fields = static_cast<volatile PendingPartCarrier*>(carrier);
        if (fields->marked != 0) {
            const bool career = (At<unsigned char>(
                Global<void*>(NFS_AT(bss_0091CF90)), 0x12C) & 1u) != 0;
            SelectablePartRecord* const heldPart = fields->selected;
            if (career || Global<unsigned char>(NFS_AT(bss_009B9E8D)) != 0) {
                SettlePendingPart(carrier, heldPart);
            }
            PublishPendingPart(heldPart, heldStats);
        }
        carrier = Opaque(Carrier(fields->link.next));
    }
    ClearPendingCarriers();
    RefreshGarage();
}
} // namespace nfs::frontend
