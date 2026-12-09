#include "game/frontend/garage/selectable_part_record.h"
#include "game/memory/scalar_deleting_storage.h"
#include "core/opaque.h"
#include "core/hook.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {
SelectablePartRecord* SelectablePartLink::Record(SelectablePartLink* link) {
    return ::nfs::Opaque(link != nullptr ? reinterpret_cast<SelectablePartRecord*>(
        reinterpret_cast<unsigned>(link) - 4u) : nullptr);
}

SelectedPartNode* SelectedPartNode::FromLink(SelectablePartLink* link) {
    return ::nfs::Opaque(link != nullptr ? reinterpret_cast<SelectedPartNode*>(
        reinterpret_cast<unsigned>(link) - 4u) : nullptr);
}

void SelectablePartLink::Unlink() {
    auto* fields = static_cast<volatile SelectablePartLink*>(this);
    SelectablePartLink* nextLink = fields->next;
    SelectablePartLink* previousLink = fields->previous;
    static_cast<volatile SelectablePartLink*>(previousLink)->next = nextLink;
    static_cast<volatile SelectablePartLink*>(nextLink)->previous = previousLink;
}

void SelectablePartRecord::Initialize(void* part, unsigned slot, unsigned tier) {
    auto* fields = static_cast<volatile SelectablePartRecord*>(this);
    fields->table = NFS_AT(rdata_008B7518);
    fields->record = part;
    fields->code = slot;
    fields->kind = tier;
    fields->category = 7;
    fields->disabled = 0;
    fields->flags = 1;
    fields->score = 0;
    fields->bitField = 0;
}

void SelectablePartRecord::InitializeSlotProbe(unsigned slot) {
    auto* fields = static_cast<volatile SelectablePartRecord*>(this);
    fields->record = nullptr;
    fields->kind = 0;
    fields->disabled = 0;
    fields->score = 0;
    fields->bitField = 0;
    fields->table = NFS_AT(rdata_008B7518);
    fields->code = slot;
    fields->category = 7;
    fields->flags = 1;
}

void SelectablePartRecord::InitializeCataloguePart(void* part, unsigned slot, unsigned tier) {
    auto* fields = static_cast<volatile SelectablePartRecord*>(this);
    fields->kind = tier;
    fields->table = NFS_AT(rdata_008B7518);
    fields->record = part;
    fields->code = slot;
    fields->category = 7;
    fields->disabled = 0;
    fields->flags = 1;
    fields->score = 0;
    fields->bitField = 0;
}

SelectablePartRecord* SelectablePartRecord::CopyFrom(const SelectablePartRecord* source) {
    auto* fields = static_cast<volatile SelectablePartRecord*>(this);
    auto* input = static_cast<const volatile SelectablePartRecord*>(source);
    fields->table = NFS_AT(rdata_008B7518);
    fields->record = input->record;
    fields->code = input->code;
    fields->kind = input->kind;
    fields->category = input->category;
    fields->disabled = input->disabled;
    fields->flags = input->flags;
    fields->score = input->score;
    fields->bitField = input->bitField;
    return this;
}

void SelectablePartRecord::Delete(unsigned flags) {
    using DeleteFn = void* NFS_THISCALL(void*, unsigned);
    auto* fields = static_cast<volatile SelectablePartRecord*>(this);
    auto* table = reinterpret_cast<DeleteFn* const volatile*>(fields->table);
    table[0](this, flags);
}

void SelectablePartList::Initialize() {
    auto* fields = static_cast<volatile SelectablePartLink*>(&head);
    fields->next = &head;
    fields->previous = &head;
}

void SelectablePartList::Append(SelectablePartRecord* record) {
    auto* fields = static_cast<volatile SelectablePartLink*>(&head);
    auto* link = reinterpret_cast<SelectablePartLink*>(reinterpret_cast<unsigned>(record) + 4u);
    SelectablePartLink* tail = fields->previous;
    static_cast<volatile SelectablePartLink*>(tail)->next = link;
    fields->previous = link;
    static_cast<volatile SelectablePartLink*>(link)->previous = tail;
    static_cast<volatile SelectablePartLink*>(link)->next = &head;
}

SelectablePartLink* SelectablePartList::Clear() {
    auto* fields = static_cast<volatile SelectablePartLink*>(&head);
    SelectablePartLink* link = fields->next;
    while (link != &head) {
        link->Unlink();
        auto* record = reinterpret_cast<SelectablePartRecord*>(reinterpret_cast<unsigned>(link) - 4u);
        if (record != nullptr) record->Delete(1);
        link = fields->next;
    }
    return link;
}
}  // namespace nfs::frontend



namespace nfs::frontend {
void SelectablePartRecord::RestoreBaseTable(volatile unsigned& table) {
    table = NFS_AT(rdata_008B7518);
}

__attribute__((naked, noipa))
void NFS_THISCALL SelectablePartRecord::RestoreBaseDispatchStorage(SelectablePartRecord*) {
    asm volatile("movl $%c[table],%c[dispatch](%%ecx)\n\tret"
                 :
                 : [table] "i"(NFS_AT(rdata_008B7518)),
                   [dispatch] "i"(offsetof(SelectablePartRecord, table))
                 : "memory");
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x007a9ef0, nfs::frontend::SelectablePartRecord::RestoreBaseDispatchStorage);
NFS_DIAGNOSTIC_CODE(0x007a9ef0, nfs::frontend::SelectablePartRecord::RestoreBaseDispatchStorage);
NFS_BIND_CODE(0x007a9f00, nfs::memory::DeleteOwnedStorage<0x007a9f00, &nfs::frontend::SelectablePartRecord::RestoreBaseDispatchStorage>);
NFS_DIAGNOSTIC_CODE(0x007a9f00, nfs::memory::DeleteOwnedStorage<0x007a9f00, &nfs::frontend::SelectablePartRecord::RestoreBaseDispatchStorage>);
