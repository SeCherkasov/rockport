#include "game/memory/runtime_memory.h"
#include "game/frontend/garage/customization_cart_detail.h"

namespace nfs::frontend {
using namespace customization_cart;

SelectablePartRecord* CarCustomizeManager::SavePendingPart(PendingPartCarrier* carrier,
    SelectablePartRecord* selected) {
    SelectablePartRecord* saved = nullptr;
    if (Accepts_7a4a40(this, selected) &&
        static_cast<volatile PendingPartCarrier*>(carrier)->saved != nullptr) {
        SelectablePartRecord* const block = AllocateRecord();
        if (block != nullptr) {
            // Allocation may replace the carrier's saved record.
            const auto* const source = static_cast<volatile PendingPartCarrier*>(carrier)->saved;
            saved = static_cast<SelectablePartRecord*>(CopyInto_7a9e60(block, source));
        }
    }
    return saved;
}

SelectablePartRecord* CarCustomizeManager::MakePendingPartSnapshot(SelectablePartRecord* selected) {
    auto* const input = static_cast<volatile SelectablePartRecord*>(selected);
    if (input->disabled != 0 || !Accepts_7a4a40(this, selected)) {
        return nullptr;
    }
    void* const subject = sweep13::Lookup_7a4b80(this, input->code);
    if (subject == nullptr) {
        return nullptr;
    }
    SelectablePartRecord* snapshot = AllocateRecord();
    if (snapshot != nullptr) {
        const unsigned tier = At<unsigned char>(subject, 5) >> 5;
        const unsigned code = input->code;
        snapshot = static_cast<SelectablePartRecord*>(ConstructEight_7a9ea0(
            snapshot, reinterpret_cast<unsigned>(subject), code, tier, 7, 0, 0x10, 0, 0));
    }
    // Native ranks even a null allocation and then performs the unchecked store.
    snapshot = Opaque(snapshot);
    const unsigned score = Value_7aef70(this, snapshot);
    static_cast<volatile SelectablePartRecord*>(snapshot)->score = score;
    return snapshot;
}

void CarCustomizeManager::AppendPendingPart(SelectablePartRecord* selected,
    SelectablePartRecord* saved) {
    SelectablePartRecord* copy = AllocateRecord();
    if (copy != nullptr) {
        copy->CopyFrom(selected);
    }
    auto* const block = static_cast<PendingPartCarrier*>(::nfs::memory::runtime::Allocate(0x18));
    SelectablePartLink* link = nullptr;
    if (block != nullptr) {
        auto* const fields = static_cast<volatile PendingPartCarrier*>(block);
        fields->table = NFS_AT(rdata_008B7518, 4);
        fields->selected = copy;
        fields->saved = saved;
        fields->marked = 1;
        link = &block->link;
    }
    // Do not add allocation-failure recovery absent from the native publication.
    link = Opaque(link);
    auto* const tail = static_cast<SelectablePartLink*>(View(this)->field_1b8);
    auto* const head = reinterpret_cast<SelectablePartLink*>(&field_1b4);
    static_cast<volatile SelectablePartLink*>(tail)->next = link;
    View(this)->field_1b8 = link;
    static_cast<volatile SelectablePartLink*>(link)->previous = tail;
    static_cast<volatile SelectablePartLink*>(link)->next = head;
    At<unsigned>(this, 0x1BC) = At<unsigned>(this, 0x1BC) + 1u;
}

void CarCustomizeManager::ReplacePendingPart(SelectablePartRecord* selected) {
    // Native keeps the incoming entry in EDI across the lookup callback.
    __asm__ __volatile__("" : "+r"(selected) : : "memory");
    auto* const carrier = reinterpret_cast<PendingPartCarrier*>(FindPartBySlot(selected));
    SelectablePartRecord* saved;
    if (carrier != nullptr) {
        saved = SavePendingPart(carrier, selected);
        RemovePendingPart(reinterpret_cast<SelectedPartNode*>(carrier));
    } else {
        saved = MakePendingPartSnapshot(selected);
    }
    AppendPendingPart(selected, saved);
}

bool CarCustomizeManager::RemovePendingPart(SelectedPartNode* node) {
    if (node == nullptr) {
        return false;
    }
    node->link.Unlink();
    DeleteCarrier(node);
    // The deleting callback may alter the count before this decrement.
    At<unsigned>(this, 0x1BC) = At<unsigned>(this, 0x1BC) - 1u;
    return true;
}
} // namespace nfs::frontend
