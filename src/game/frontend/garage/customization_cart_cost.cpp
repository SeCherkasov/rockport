#include "game/frontend/garage/customization_mode.h"
#include "game/frontend/garage/customization_cart_settlement_detail.h"

namespace nfs::frontend {
using namespace customization_cart;
namespace {
bool IsPriceExempt(unsigned slot) {
    switch (slot) {
    case 0x4F:
    case 0x50:
    case 0x51:
    case 0x52:
    case 0x72:
    case 0x85:
    case 0x86:
    case 0x87:
        return true;
    default:
        return false;
    }
}
unsigned Price(PendingPartCarrier* carrier) {
    if (::nfs::frontend::customization_mode::IsBackRoom() != 0) {
        return 1;
    }
    // The mode callback may replace the carrier's selected record.
    SelectablePartRecord* const selected =
        static_cast<volatile PendingPartCarrier*>(carrier)->selected;
    return static_cast<volatile SelectablePartRecord*>(selected)->score;
}
} // namespace

int CarCustomizeManager::PendingPartsCost(int mode) {
    auto* const head = reinterpret_cast<SelectablePartLink*>(&field_1b4);
    PendingPartCarrier* const end = Carrier(head);
    PendingPartCarrier* carrier = Opaque(Carrier(
        static_cast<SelectablePartLink*>(View(this)->field_1b4)));
    unsigned total = 0;
    while (carrier != end) {
        auto* const fields = static_cast<volatile PendingPartCarrier*>(carrier);
        if (fields->marked != 0) {
            if (mode == 0 || mode == 2) {
                auto* const part = static_cast<volatile SelectablePartRecord*>(fields->selected);
                if (part->disabled != 0 || !IsPriceExempt(part->code)) {
                    total += Price(carrier);
                }
            }
            if (mode == 1 || (mode == 2 && ::nfs::frontend::customization_mode::IsBackRoom() == 0)) {
                total -= TradeIn(fields->saved);
            }
        }
        carrier = Opaque(Carrier(fields->link.next));
    }
    return std::bit_cast<int>(total);
}
} // namespace nfs::frontend
