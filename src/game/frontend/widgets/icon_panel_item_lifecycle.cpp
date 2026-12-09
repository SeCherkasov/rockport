#include "game/frontend/widgets/icon_panel_item.h"
#include "game/frontend/original_data/owned_record_names.h"

#include "core/original.h"
#include "core/hook.h"
#include "game/memory/scalar_deleting_storage.h"
#include "game/frontend/original_data/objects.h"
#include "game/runtime/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
IconPanelItem* IconPanelItem::Initialize(unsigned name, void* first, void* second) {
    return InitializeArguments(name, first, second);
}

IconPanelItem* IconPanelItem::InitializeArguments(
    unsigned name, void* const& firstArgument, void* const& secondArgument) {
    auto* const fields = static_cast<volatile IconPanelItem*>(this);
    void* const first = static_cast<void* const volatile&>(firstArgument);
    fields->payload = first;
    void* const second = static_cast<void* const volatile&>(secondArgument);
    fields->secondaryPayload = second;
    fields->table = NFS_AT(rdata_0089B890, 0x38);
    fields->key = name;
    fields->image = nullptr;
    fields->xWord = 0;
    fields->yWord = 0;
    fields->disabled = 0;
    fields->placeholder = 1;
    fields->targetScaleWord = 0x3f800000u;
    fields->startedWord = 0x3f800000u;
    fields->durationWord = 0x3f800000u;
    fields->initialScaleWord = 0x3f800000u;
    fields->settled = 1;
    fields->unk_45 = 0;
    fields->unk_46 = 0;
    fields->optionalWord = 0;
    if (name == 0xaaab31e9u) {
        const unsigned value = *reinterpret_cast<const volatile unsigned*>(
            NFS_AT(data_008F50FC));
        fields->unk_46 = 1;
        fields->optionalWord = value;
    } else if (name == 0x66c9a7b6u) {
        const unsigned value = *reinterpret_cast<const volatile unsigned*>(
            NFS_AT(data_008F5100));
        fields->optionalWord = value;
        fields->unk_46 = 1;
    }
    return this;
}

IconPanelItem* IconPanelItem::InitializeDerived(
    unsigned name, void* first, void* second, unsigned derivedTable) {
    InitializeArguments(name, first, second);
    static_cast<volatile IconPanelItem*>(this)->table = derivedTable;
    return this;
}

IconPanelItem* IconPanelItem::InitializeBookEnd(unsigned name) {
    Initialize(name, nullptr, nullptr);
    static_cast<volatile IconPanelItem*>(this)->table =
        NFS_AT(iconPanelAndPackageTables);
    return this;
}

void IconPanelItem::Destroy() {
    static_cast<volatile IconPanelItem*>(this)->table =
        NFS_AT(rdata_0089B890, 0x38);
}

IconPanelItem* IconPanelItem::Delete(const unsigned& flags) {
    Destroy();
    const unsigned char value =
        *reinterpret_cast<const volatile unsigned char*>(&flags);
    if ((value & 1u) != 0) {
        CodeAt<void(void*)>(0x00652b00u)(this);
    }
    return this;
}

IconPanelItem* NFS_THISCALL IconPanelItem::InitializeStorage(
    IconPanelItem* item, unsigned name, void* first, void* second) {
    const unsigned heldName = *static_cast<const volatile unsigned*>(&name);
    return item->InitializeArguments(heldName, first, second);
}

IconPanelItem* NFS_THISCALL IconPanelItem::InitializeBookEndStorage(
    IconPanelItem* item, unsigned name) {
    const unsigned heldName = *static_cast<const volatile unsigned*>(&name);
    return item->InitializeBookEnd(heldName);
}

void NFS_THISCALL IconPanelItem::DestroyStorage(IconPanelItem* item) {
    item->Destroy();
}

void NFS_THISCALL IconPanelItem::DestroyBookEndStorage(IconPanelItem* item) {
    item->Destroy();
}

IconPanelItem* NFS_THISCALL IconPanelItem::DeleteStorage(
    IconPanelItem* item, unsigned flags) {
    return item->Delete(flags);
}

IconPanelItem* NFS_THISCALL IconPanelItem::DeleteBookEndStorage(
    IconPanelItem* item, unsigned flags) {
    return item->Delete(flags);
}
}  // namespace nfs::frontend

#define BIND_ICON_PANEL_ITEM(Address, Operation) \
    NFS_BIND_CODE(Address, nfs::frontend::IconPanelItem::Operation); \
    NFS_DIAGNOSTIC_CODE(Address, nfs::frontend::IconPanelItem::Operation)
BIND_ICON_PANEL_ITEM(0x00586fa0, InitializeStorage);
BIND_ICON_PANEL_ITEM(0x0058bc30, InitializeBookEndStorage);
BIND_ICON_PANEL_ITEM(0x0051a4f0, DestroyStorage);
BIND_ICON_PANEL_ITEM(0x0058bc80, DestroyBookEndStorage);
BIND_ICON_PANEL_ITEM(0x0051a500, DeleteStorage);
BIND_ICON_PANEL_ITEM(0x0058bc60, DeleteBookEndStorage);
#undef BIND_ICON_PANEL_ITEM

namespace nfs::frontend {
namespace {

// The native base destructor leaves EAX, EDX and flags unchanged. Each entry
// retains its own identity because the original tables and EH can call it.
template <unsigned EntryAddress>
__attribute__((naked, noipa))
void NFS_THISCALL RestoreIconPanelItemDispatch(IconPanelItem*) {
    asm volatile("movl $%c[table],%c[dispatch](%%ecx)\n\tret"
                 :
                 : [table] "i"(NFS_AT(rdata_0089B890, 0x38)),
                   [dispatch] "i"(offsetof(IconPanelItem, table))
                 : "memory");
}

}  // namespace
}  // namespace nfs::frontend

NFS_BIND_CODE(0x00528150, nfs::frontend::RestoreIconPanelItemDispatch<0x00528150>);
NFS_DIAGNOSTIC_CODE(0x00528150, nfs::frontend::RestoreIconPanelItemDispatch<0x00528150>);
NFS_BIND_CODE(0x00528130, nfs::memory::DeleteOwnedStorage<0x00528130, &nfs::frontend::RestoreIconPanelItemDispatch<0x00528150>>);
NFS_DIAGNOSTIC_CODE(0x00528130, nfs::memory::DeleteOwnedStorage<0x00528130, &nfs::frontend::RestoreIconPanelItemDispatch<0x00528150>>);
NFS_BIND_CODE(0x00528180, nfs::frontend::RestoreIconPanelItemDispatch<0x00528180>);
NFS_DIAGNOSTIC_CODE(0x00528180, nfs::frontend::RestoreIconPanelItemDispatch<0x00528180>);
NFS_BIND_CODE(0x00528160, nfs::memory::DeleteOwnedStorage<0x00528160, &nfs::frontend::RestoreIconPanelItemDispatch<0x00528180>>);
NFS_DIAGNOSTIC_CODE(0x00528160, nfs::memory::DeleteOwnedStorage<0x00528160, &nfs::frontend::RestoreIconPanelItemDispatch<0x00528180>>);
NFS_BIND_CODE(0x005281b0, nfs::frontend::RestoreIconPanelItemDispatch<0x005281b0>);
NFS_DIAGNOSTIC_CODE(0x005281b0, nfs::frontend::RestoreIconPanelItemDispatch<0x005281b0>);
NFS_BIND_CODE(0x00528190, nfs::memory::DeleteOwnedStorage<0x00528190, &nfs::frontend::RestoreIconPanelItemDispatch<0x005281b0>>);
NFS_DIAGNOSTIC_CODE(0x00528190, nfs::memory::DeleteOwnedStorage<0x00528190, &nfs::frontend::RestoreIconPanelItemDispatch<0x005281b0>>);
NFS_BIND_CODE(0x005281e0, nfs::frontend::RestoreIconPanelItemDispatch<0x005281e0>);
NFS_DIAGNOSTIC_CODE(0x005281e0, nfs::frontend::RestoreIconPanelItemDispatch<0x005281e0>);
NFS_BIND_CODE(0x005281c0, nfs::memory::DeleteOwnedStorage<0x005281c0, &nfs::frontend::RestoreIconPanelItemDispatch<0x005281e0>>);
NFS_DIAGNOSTIC_CODE(0x005281c0, nfs::memory::DeleteOwnedStorage<0x005281c0, &nfs::frontend::RestoreIconPanelItemDispatch<0x005281e0>>);
NFS_BIND_CODE(0x00528210, nfs::frontend::RestoreIconPanelItemDispatch<0x00528210>);
NFS_DIAGNOSTIC_CODE(0x00528210, nfs::frontend::RestoreIconPanelItemDispatch<0x00528210>);
NFS_BIND_CODE(0x005281f0, nfs::memory::DeleteOwnedStorage<0x005281f0, &nfs::frontend::RestoreIconPanelItemDispatch<0x00528210>>);
NFS_DIAGNOSTIC_CODE(0x005281f0, nfs::memory::DeleteOwnedStorage<0x005281f0, &nfs::frontend::RestoreIconPanelItemDispatch<0x00528210>>);
NFS_BIND_CODE(0x00528240, nfs::frontend::RestoreIconPanelItemDispatch<0x00528240>);
NFS_DIAGNOSTIC_CODE(0x00528240, nfs::frontend::RestoreIconPanelItemDispatch<0x00528240>);
NFS_BIND_CODE(0x00528220, nfs::memory::DeleteOwnedStorage<0x00528220, &nfs::frontend::RestoreIconPanelItemDispatch<0x00528240>>);
NFS_DIAGNOSTIC_CODE(0x00528220, nfs::memory::DeleteOwnedStorage<0x00528220, &nfs::frontend::RestoreIconPanelItemDispatch<0x00528240>>);
NFS_BIND_CODE(0x00528270, nfs::frontend::RestoreIconPanelItemDispatch<0x00528270>);
NFS_DIAGNOSTIC_CODE(0x00528270, nfs::frontend::RestoreIconPanelItemDispatch<0x00528270>);
NFS_BIND_CODE(0x00528250, nfs::memory::DeleteOwnedStorage<0x00528250, &nfs::frontend::RestoreIconPanelItemDispatch<0x00528270>>);
NFS_DIAGNOSTIC_CODE(0x00528250, nfs::memory::DeleteOwnedStorage<0x00528250, &nfs::frontend::RestoreIconPanelItemDispatch<0x00528270>>);
NFS_BIND_CODE(0x005282a0, nfs::frontend::RestoreIconPanelItemDispatch<0x005282a0>);
NFS_DIAGNOSTIC_CODE(0x005282a0, nfs::frontend::RestoreIconPanelItemDispatch<0x005282a0>);
NFS_BIND_CODE(0x00528280, nfs::memory::DeleteOwnedStorage<0x00528280, &nfs::frontend::RestoreIconPanelItemDispatch<0x005282a0>>);
NFS_DIAGNOSTIC_CODE(0x00528280, nfs::memory::DeleteOwnedStorage<0x00528280, &nfs::frontend::RestoreIconPanelItemDispatch<0x005282a0>>);
NFS_BIND_CODE(0x005289c0, nfs::frontend::RestoreIconPanelItemDispatch<0x005289c0>);
NFS_DIAGNOSTIC_CODE(0x005289c0, nfs::frontend::RestoreIconPanelItemDispatch<0x005289c0>);
NFS_BIND_CODE(0x005289a0, nfs::memory::DeleteOwnedStorage<0x005289a0, &nfs::frontend::RestoreIconPanelItemDispatch<0x005289c0>>);
NFS_DIAGNOSTIC_CODE(0x005289a0, nfs::memory::DeleteOwnedStorage<0x005289a0, &nfs::frontend::RestoreIconPanelItemDispatch<0x005289c0>>);
NFS_BIND_CODE(0x00528a90, nfs::frontend::RestoreIconPanelItemDispatch<0x00528a90>);
NFS_DIAGNOSTIC_CODE(0x00528a90, nfs::frontend::RestoreIconPanelItemDispatch<0x00528a90>);
NFS_BIND_CODE(0x00528a70, nfs::memory::DeleteOwnedStorage<0x00528a70, &nfs::frontend::RestoreIconPanelItemDispatch<0x00528a90>>);
NFS_DIAGNOSTIC_CODE(0x00528a70, nfs::memory::DeleteOwnedStorage<0x00528a70, &nfs::frontend::RestoreIconPanelItemDispatch<0x00528a90>>);
NFS_BIND_CODE(0x00528ac0, nfs::frontend::RestoreIconPanelItemDispatch<0x00528ac0>);
NFS_DIAGNOSTIC_CODE(0x00528ac0, nfs::frontend::RestoreIconPanelItemDispatch<0x00528ac0>);
NFS_BIND_CODE(0x00528aa0, nfs::memory::DeleteOwnedStorage<0x00528aa0, &nfs::frontend::RestoreIconPanelItemDispatch<0x00528ac0>>);
NFS_DIAGNOSTIC_CODE(0x00528aa0, nfs::memory::DeleteOwnedStorage<0x00528aa0, &nfs::frontend::RestoreIconPanelItemDispatch<0x00528ac0>>);
NFS_BIND_CODE(0x00528af0, nfs::frontend::RestoreIconPanelItemDispatch<0x00528af0>);
NFS_DIAGNOSTIC_CODE(0x00528af0, nfs::frontend::RestoreIconPanelItemDispatch<0x00528af0>);
NFS_BIND_CODE(0x00528ad0, nfs::memory::DeleteOwnedStorage<0x00528ad0, &nfs::frontend::RestoreIconPanelItemDispatch<0x00528af0>>);
NFS_DIAGNOSTIC_CODE(0x00528ad0, nfs::memory::DeleteOwnedStorage<0x00528ad0, &nfs::frontend::RestoreIconPanelItemDispatch<0x00528af0>>);
NFS_BIND_CODE(0x00528b20, nfs::frontend::RestoreIconPanelItemDispatch<0x00528b20>);
NFS_DIAGNOSTIC_CODE(0x00528b20, nfs::frontend::RestoreIconPanelItemDispatch<0x00528b20>);
NFS_BIND_CODE(0x00528b00, nfs::memory::DeleteOwnedStorage<0x00528b00, &nfs::frontend::RestoreIconPanelItemDispatch<0x00528b20>>);
NFS_DIAGNOSTIC_CODE(0x00528b00, nfs::memory::DeleteOwnedStorage<0x00528b00, &nfs::frontend::RestoreIconPanelItemDispatch<0x00528b20>>);
NFS_BIND_CODE(0x00528b50, nfs::frontend::RestoreIconPanelItemDispatch<0x00528b50>);
NFS_DIAGNOSTIC_CODE(0x00528b50, nfs::frontend::RestoreIconPanelItemDispatch<0x00528b50>);
NFS_BIND_CODE(0x00528b30, nfs::memory::DeleteOwnedStorage<0x00528b30, &nfs::frontend::RestoreIconPanelItemDispatch<0x00528b50>>);
NFS_DIAGNOSTIC_CODE(0x00528b30, nfs::memory::DeleteOwnedStorage<0x00528b30, &nfs::frontend::RestoreIconPanelItemDispatch<0x00528b50>>);
NFS_BIND_CODE(0x00528b80, nfs::frontend::RestoreIconPanelItemDispatch<0x00528b80>);
NFS_DIAGNOSTIC_CODE(0x00528b80, nfs::frontend::RestoreIconPanelItemDispatch<0x00528b80>);
NFS_BIND_CODE(0x00528b60, nfs::memory::DeleteOwnedStorage<0x00528b60, &nfs::frontend::RestoreIconPanelItemDispatch<0x00528b80>>);
NFS_DIAGNOSTIC_CODE(0x00528b60, nfs::memory::DeleteOwnedStorage<0x00528b60, &nfs::frontend::RestoreIconPanelItemDispatch<0x00528b80>>);
NFS_BIND_CODE(0x00528bb0, nfs::frontend::RestoreIconPanelItemDispatch<0x00528bb0>);
NFS_DIAGNOSTIC_CODE(0x00528bb0, nfs::frontend::RestoreIconPanelItemDispatch<0x00528bb0>);
NFS_BIND_CODE(0x00528b90, nfs::memory::DeleteOwnedStorage<0x00528b90, &nfs::frontend::RestoreIconPanelItemDispatch<0x00528bb0>>);
NFS_DIAGNOSTIC_CODE(0x00528b90, nfs::memory::DeleteOwnedStorage<0x00528b90, &nfs::frontend::RestoreIconPanelItemDispatch<0x00528bb0>>);
NFS_BIND_CODE(0x0052b1c0, nfs::frontend::RestoreIconPanelItemDispatch<0x0052b1c0>);
NFS_DIAGNOSTIC_CODE(0x0052b1c0, nfs::frontend::RestoreIconPanelItemDispatch<0x0052b1c0>);
NFS_BIND_CODE(0x0052b1a0, nfs::memory::DeleteOwnedStorage<0x0052b1a0, &nfs::frontend::RestoreIconPanelItemDispatch<0x0052b1c0>>);
NFS_DIAGNOSTIC_CODE(0x0052b1a0, nfs::memory::DeleteOwnedStorage<0x0052b1a0, &nfs::frontend::RestoreIconPanelItemDispatch<0x0052b1c0>>);
NFS_BIND_CODE(0x0052b260, nfs::frontend::RestoreIconPanelItemDispatch<0x0052b260>);
NFS_DIAGNOSTIC_CODE(0x0052b260, nfs::frontend::RestoreIconPanelItemDispatch<0x0052b260>);
NFS_BIND_CODE(0x0052b240, nfs::memory::DeleteOwnedStorage<0x0052b240, &nfs::frontend::RestoreIconPanelItemDispatch<0x0052b260>>);
NFS_DIAGNOSTIC_CODE(0x0052b240, nfs::memory::DeleteOwnedStorage<0x0052b240, &nfs::frontend::RestoreIconPanelItemDispatch<0x0052b260>>);
NFS_BIND_CODE(0x0052b290, nfs::frontend::RestoreIconPanelItemDispatch<0x0052b290>);
NFS_DIAGNOSTIC_CODE(0x0052b290, nfs::frontend::RestoreIconPanelItemDispatch<0x0052b290>);
NFS_BIND_CODE(0x0052b270, nfs::memory::DeleteOwnedStorage<0x0052b270, &nfs::frontend::RestoreIconPanelItemDispatch<0x0052b290>>);
NFS_DIAGNOSTIC_CODE(0x0052b270, nfs::memory::DeleteOwnedStorage<0x0052b270, &nfs::frontend::RestoreIconPanelItemDispatch<0x0052b290>>);
NFS_BIND_CODE(0x0052b330, nfs::frontend::RestoreIconPanelItemDispatch<0x0052b330>);
NFS_DIAGNOSTIC_CODE(0x0052b330, nfs::frontend::RestoreIconPanelItemDispatch<0x0052b330>);
NFS_BIND_CODE(0x0052b310, nfs::memory::DeleteOwnedStorage<0x0052b310, &nfs::frontend::RestoreIconPanelItemDispatch<0x0052b330>>);
NFS_DIAGNOSTIC_CODE(0x0052b310, nfs::memory::DeleteOwnedStorage<0x0052b310, &nfs::frontend::RestoreIconPanelItemDispatch<0x0052b330>>);
NFS_BIND_CODE(0x0052b400, nfs::frontend::RestoreIconPanelItemDispatch<0x0052b400>);
NFS_DIAGNOSTIC_CODE(0x0052b400, nfs::frontend::RestoreIconPanelItemDispatch<0x0052b400>);
NFS_BIND_CODE(0x0052b3e0, nfs::memory::DeleteOwnedStorage<0x0052b3e0, &nfs::frontend::RestoreIconPanelItemDispatch<0x0052b400>>);
NFS_DIAGNOSTIC_CODE(0x0052b3e0, nfs::memory::DeleteOwnedStorage<0x0052b3e0, &nfs::frontend::RestoreIconPanelItemDispatch<0x0052b400>>);
NFS_BIND_CODE(0x0052b430, nfs::frontend::RestoreIconPanelItemDispatch<0x0052b430>);
NFS_DIAGNOSTIC_CODE(0x0052b430, nfs::frontend::RestoreIconPanelItemDispatch<0x0052b430>);
NFS_BIND_CODE(0x0052b410, nfs::memory::DeleteOwnedStorage<0x0052b410, &nfs::frontend::RestoreIconPanelItemDispatch<0x0052b430>>);
NFS_DIAGNOSTIC_CODE(0x0052b410, nfs::memory::DeleteOwnedStorage<0x0052b410, &nfs::frontend::RestoreIconPanelItemDispatch<0x0052b430>>);
NFS_BIND_CODE(0x0052b460, nfs::frontend::RestoreIconPanelItemDispatch<0x0052b460>);
NFS_DIAGNOSTIC_CODE(0x0052b460, nfs::frontend::RestoreIconPanelItemDispatch<0x0052b460>);
NFS_BIND_CODE(0x0052b440, nfs::memory::DeleteOwnedStorage<0x0052b440, &nfs::frontend::RestoreIconPanelItemDispatch<0x0052b460>>);
NFS_DIAGNOSTIC_CODE(0x0052b440, nfs::memory::DeleteOwnedStorage<0x0052b440, &nfs::frontend::RestoreIconPanelItemDispatch<0x0052b460>>);
NFS_BIND_CODE(0x0052b490, nfs::frontend::RestoreIconPanelItemDispatch<0x0052b490>);
NFS_DIAGNOSTIC_CODE(0x0052b490, nfs::frontend::RestoreIconPanelItemDispatch<0x0052b490>);
NFS_BIND_CODE(0x0052b470, nfs::memory::DeleteOwnedStorage<0x0052b470, &nfs::frontend::RestoreIconPanelItemDispatch<0x0052b490>>);
NFS_DIAGNOSTIC_CODE(0x0052b470, nfs::memory::DeleteOwnedStorage<0x0052b470, &nfs::frontend::RestoreIconPanelItemDispatch<0x0052b490>>);
NFS_BIND_CODE(0x0052b4c0, nfs::frontend::RestoreIconPanelItemDispatch<0x0052b4c0>);
NFS_DIAGNOSTIC_CODE(0x0052b4c0, nfs::frontend::RestoreIconPanelItemDispatch<0x0052b4c0>);
NFS_BIND_CODE(0x0052b4a0, nfs::memory::DeleteOwnedStorage<0x0052b4a0, &nfs::frontend::RestoreIconPanelItemDispatch<0x0052b4c0>>);
NFS_DIAGNOSTIC_CODE(0x0052b4a0, nfs::memory::DeleteOwnedStorage<0x0052b4a0, &nfs::frontend::RestoreIconPanelItemDispatch<0x0052b4c0>>);
NFS_BIND_CODE(0x0052ede0, nfs::frontend::RestoreIconPanelItemDispatch<0x0052ede0>);
NFS_DIAGNOSTIC_CODE(0x0052ede0, nfs::frontend::RestoreIconPanelItemDispatch<0x0052ede0>);
NFS_BIND_CODE(0x0052edc0, nfs::memory::DeleteOwnedStorage<0x0052edc0, &nfs::frontend::RestoreIconPanelItemDispatch<0x0052ede0>>);
NFS_DIAGNOSTIC_CODE(0x0052edc0, nfs::memory::DeleteOwnedStorage<0x0052edc0, &nfs::frontend::RestoreIconPanelItemDispatch<0x0052ede0>>);
NFS_BIND_CODE(0x00532070, nfs::frontend::RestoreIconPanelItemDispatch<0x00532070>);
NFS_DIAGNOSTIC_CODE(0x00532070, nfs::frontend::RestoreIconPanelItemDispatch<0x00532070>);
NFS_BIND_CODE(0x00532050, nfs::memory::DeleteOwnedStorage<0x00532050, &nfs::frontend::RestoreIconPanelItemDispatch<0x00532070>>);
NFS_DIAGNOSTIC_CODE(0x00532050, nfs::memory::DeleteOwnedStorage<0x00532050, &nfs::frontend::RestoreIconPanelItemDispatch<0x00532070>>);
NFS_BIND_CODE(0x005320d0, nfs::frontend::RestoreIconPanelItemDispatch<0x005320d0>);
NFS_DIAGNOSTIC_CODE(0x005320d0, nfs::frontend::RestoreIconPanelItemDispatch<0x005320d0>);
NFS_BIND_CODE(0x005320b0, nfs::memory::DeleteOwnedStorage<0x005320b0, &nfs::frontend::RestoreIconPanelItemDispatch<0x005320d0>>);
NFS_DIAGNOSTIC_CODE(0x005320b0, nfs::memory::DeleteOwnedStorage<0x005320b0, &nfs::frontend::RestoreIconPanelItemDispatch<0x005320d0>>);
NFS_BIND_CODE(0x00532140, nfs::frontend::RestoreIconPanelItemDispatch<0x00532140>);
NFS_DIAGNOSTIC_CODE(0x00532140, nfs::frontend::RestoreIconPanelItemDispatch<0x00532140>);
NFS_BIND_CODE(0x00532120, nfs::memory::DeleteOwnedStorage<0x00532120, &nfs::frontend::RestoreIconPanelItemDispatch<0x00532140>>);
NFS_DIAGNOSTIC_CODE(0x00532120, nfs::memory::DeleteOwnedStorage<0x00532120, &nfs::frontend::RestoreIconPanelItemDispatch<0x00532140>>);
NFS_BIND_CODE(0x005321b0, nfs::frontend::RestoreIconPanelItemDispatch<0x005321b0>);
NFS_DIAGNOSTIC_CODE(0x005321b0, nfs::frontend::RestoreIconPanelItemDispatch<0x005321b0>);
NFS_BIND_CODE(0x00532190, nfs::memory::DeleteOwnedStorage<0x00532190, &nfs::frontend::RestoreIconPanelItemDispatch<0x005321b0>>);
NFS_DIAGNOSTIC_CODE(0x00532190, nfs::memory::DeleteOwnedStorage<0x00532190, &nfs::frontend::RestoreIconPanelItemDispatch<0x005321b0>>);
NFS_BIND_CODE(0x00532210, nfs::frontend::RestoreIconPanelItemDispatch<0x00532210>);
NFS_DIAGNOSTIC_CODE(0x00532210, nfs::frontend::RestoreIconPanelItemDispatch<0x00532210>);
NFS_BIND_CODE(0x005321f0, nfs::memory::DeleteOwnedStorage<0x005321f0, &nfs::frontend::RestoreIconPanelItemDispatch<0x00532210>>);
NFS_DIAGNOSTIC_CODE(0x005321f0, nfs::memory::DeleteOwnedStorage<0x005321f0, &nfs::frontend::RestoreIconPanelItemDispatch<0x00532210>>);
NFS_BIND_CODE(0x00532740, nfs::frontend::RestoreIconPanelItemDispatch<0x00532740>);
NFS_DIAGNOSTIC_CODE(0x00532740, nfs::frontend::RestoreIconPanelItemDispatch<0x00532740>);
NFS_BIND_CODE(0x00532720, nfs::memory::DeleteOwnedStorage<0x00532720, &nfs::frontend::RestoreIconPanelItemDispatch<0x00532740>>);
NFS_DIAGNOSTIC_CODE(0x00532720, nfs::memory::DeleteOwnedStorage<0x00532720, &nfs::frontend::RestoreIconPanelItemDispatch<0x00532740>>);
NFS_BIND_CODE(0x00532800, nfs::frontend::RestoreIconPanelItemDispatch<0x00532800>);
NFS_DIAGNOSTIC_CODE(0x00532800, nfs::frontend::RestoreIconPanelItemDispatch<0x00532800>);
NFS_BIND_CODE(0x005327e0, nfs::memory::DeleteOwnedStorage<0x005327e0, &nfs::frontend::RestoreIconPanelItemDispatch<0x00532800>>);
NFS_DIAGNOSTIC_CODE(0x005327e0, nfs::memory::DeleteOwnedStorage<0x005327e0, &nfs::frontend::RestoreIconPanelItemDispatch<0x00532800>>);
NFS_BIND_CODE(0x00532880, nfs::frontend::RestoreIconPanelItemDispatch<0x00532880>);
NFS_DIAGNOSTIC_CODE(0x00532880, nfs::frontend::RestoreIconPanelItemDispatch<0x00532880>);
NFS_BIND_CODE(0x00532860, nfs::memory::DeleteOwnedStorage<0x00532860, &nfs::frontend::RestoreIconPanelItemDispatch<0x00532880>>);
NFS_DIAGNOSTIC_CODE(0x00532860, nfs::memory::DeleteOwnedStorage<0x00532860, &nfs::frontend::RestoreIconPanelItemDispatch<0x00532880>>);
NFS_BIND_CODE(0x00535c60, nfs::frontend::RestoreIconPanelItemDispatch<0x00535c60>);
NFS_DIAGNOSTIC_CODE(0x00535c60, nfs::frontend::RestoreIconPanelItemDispatch<0x00535c60>);
NFS_BIND_CODE(0x00535c40, nfs::memory::DeleteOwnedStorage<0x00535c40, &nfs::frontend::RestoreIconPanelItemDispatch<0x00535c60>>);
NFS_DIAGNOSTIC_CODE(0x00535c40, nfs::memory::DeleteOwnedStorage<0x00535c40, &nfs::frontend::RestoreIconPanelItemDispatch<0x00535c60>>);
NFS_BIND_CODE(0x00535c90, nfs::frontend::RestoreIconPanelItemDispatch<0x00535c90>);
NFS_DIAGNOSTIC_CODE(0x00535c90, nfs::frontend::RestoreIconPanelItemDispatch<0x00535c90>);
NFS_BIND_CODE(0x00535c70, nfs::memory::DeleteOwnedStorage<0x00535c70, &nfs::frontend::RestoreIconPanelItemDispatch<0x00535c90>>);
NFS_DIAGNOSTIC_CODE(0x00535c70, nfs::memory::DeleteOwnedStorage<0x00535c70, &nfs::frontend::RestoreIconPanelItemDispatch<0x00535c90>>);
NFS_BIND_CODE(0x00535cc0, nfs::frontend::RestoreIconPanelItemDispatch<0x00535cc0>);
NFS_DIAGNOSTIC_CODE(0x00535cc0, nfs::frontend::RestoreIconPanelItemDispatch<0x00535cc0>);
NFS_BIND_CODE(0x00535ca0, nfs::memory::DeleteOwnedStorage<0x00535ca0, &nfs::frontend::RestoreIconPanelItemDispatch<0x00535cc0>>);
NFS_DIAGNOSTIC_CODE(0x00535ca0, nfs::memory::DeleteOwnedStorage<0x00535ca0, &nfs::frontend::RestoreIconPanelItemDispatch<0x00535cc0>>);
NFS_BIND_CODE(0x0053a400, nfs::frontend::RestoreIconPanelItemDispatch<0x0053a400>);
NFS_DIAGNOSTIC_CODE(0x0053a400, nfs::frontend::RestoreIconPanelItemDispatch<0x0053a400>);
NFS_BIND_CODE(0x0053a3e0, nfs::memory::DeleteOwnedStorage<0x0053a3e0, &nfs::frontend::RestoreIconPanelItemDispatch<0x0053a400>>);
NFS_DIAGNOSTIC_CODE(0x0053a3e0, nfs::memory::DeleteOwnedStorage<0x0053a3e0, &nfs::frontend::RestoreIconPanelItemDispatch<0x0053a400>>);
NFS_BIND_CODE(0x0053a4f0, nfs::frontend::RestoreIconPanelItemDispatch<0x0053a4f0>);
NFS_DIAGNOSTIC_CODE(0x0053a4f0, nfs::frontend::RestoreIconPanelItemDispatch<0x0053a4f0>);
NFS_BIND_CODE(0x0053a4d0, nfs::memory::DeleteOwnedStorage<0x0053a4d0, &nfs::frontend::RestoreIconPanelItemDispatch<0x0053a4f0>>);
NFS_DIAGNOSTIC_CODE(0x0053a4d0, nfs::memory::DeleteOwnedStorage<0x0053a4d0, &nfs::frontend::RestoreIconPanelItemDispatch<0x0053a4f0>>);
NFS_BIND_CODE(0x0053a550, nfs::frontend::RestoreIconPanelItemDispatch<0x0053a550>);
NFS_DIAGNOSTIC_CODE(0x0053a550, nfs::frontend::RestoreIconPanelItemDispatch<0x0053a550>);
NFS_BIND_CODE(0x0053a530, nfs::memory::DeleteOwnedStorage<0x0053a530, &nfs::frontend::RestoreIconPanelItemDispatch<0x0053a550>>);
NFS_DIAGNOSTIC_CODE(0x0053a530, nfs::memory::DeleteOwnedStorage<0x0053a530, &nfs::frontend::RestoreIconPanelItemDispatch<0x0053a550>>);
NFS_BIND_CODE(0x0053a5b0, nfs::frontend::RestoreIconPanelItemDispatch<0x0053a5b0>);
NFS_DIAGNOSTIC_CODE(0x0053a5b0, nfs::frontend::RestoreIconPanelItemDispatch<0x0053a5b0>);
NFS_BIND_CODE(0x0053a590, nfs::memory::DeleteOwnedStorage<0x0053a590, &nfs::frontend::RestoreIconPanelItemDispatch<0x0053a5b0>>);
NFS_DIAGNOSTIC_CODE(0x0053a590, nfs::memory::DeleteOwnedStorage<0x0053a590, &nfs::frontend::RestoreIconPanelItemDispatch<0x0053a5b0>>);
NFS_BIND_CODE(0x0053a630, nfs::frontend::RestoreIconPanelItemDispatch<0x0053a630>);
NFS_DIAGNOSTIC_CODE(0x0053a630, nfs::frontend::RestoreIconPanelItemDispatch<0x0053a630>);
NFS_BIND_CODE(0x0053a610, nfs::memory::DeleteOwnedStorage<0x0053a610, &nfs::frontend::RestoreIconPanelItemDispatch<0x0053a630>>);
NFS_DIAGNOSTIC_CODE(0x0053a610, nfs::memory::DeleteOwnedStorage<0x0053a610, &nfs::frontend::RestoreIconPanelItemDispatch<0x0053a630>>);
NFS_BIND_CODE(0x0053a690, nfs::frontend::RestoreIconPanelItemDispatch<0x0053a690>);
NFS_DIAGNOSTIC_CODE(0x0053a690, nfs::frontend::RestoreIconPanelItemDispatch<0x0053a690>);
NFS_BIND_CODE(0x0053a670, nfs::memory::DeleteOwnedStorage<0x0053a670, &nfs::frontend::RestoreIconPanelItemDispatch<0x0053a690>>);
NFS_DIAGNOSTIC_CODE(0x0053a670, nfs::memory::DeleteOwnedStorage<0x0053a670, &nfs::frontend::RestoreIconPanelItemDispatch<0x0053a690>>);
NFS_BIND_CODE(0x0053a6f0, nfs::frontend::RestoreIconPanelItemDispatch<0x0053a6f0>);
NFS_DIAGNOSTIC_CODE(0x0053a6f0, nfs::frontend::RestoreIconPanelItemDispatch<0x0053a6f0>);
NFS_BIND_CODE(0x0053a6d0, nfs::memory::DeleteOwnedStorage<0x0053a6d0, &nfs::frontend::RestoreIconPanelItemDispatch<0x0053a6f0>>);
NFS_DIAGNOSTIC_CODE(0x0053a6d0, nfs::memory::DeleteOwnedStorage<0x0053a6d0, &nfs::frontend::RestoreIconPanelItemDispatch<0x0053a6f0>>);
NFS_BIND_CODE(0x0053cf10, nfs::frontend::RestoreIconPanelItemDispatch<0x0053cf10>);
NFS_DIAGNOSTIC_CODE(0x0053cf10, nfs::frontend::RestoreIconPanelItemDispatch<0x0053cf10>);
NFS_BIND_CODE(0x0053cef0, nfs::memory::DeleteOwnedStorage<0x0053cef0, &nfs::frontend::RestoreIconPanelItemDispatch<0x0053cf10>>);
NFS_DIAGNOSTIC_CODE(0x0053cef0, nfs::memory::DeleteOwnedStorage<0x0053cef0, &nfs::frontend::RestoreIconPanelItemDispatch<0x0053cf10>>);
NFS_BIND_CODE(0x0053cf70, nfs::frontend::RestoreIconPanelItemDispatch<0x0053cf70>);
NFS_DIAGNOSTIC_CODE(0x0053cf70, nfs::frontend::RestoreIconPanelItemDispatch<0x0053cf70>);
NFS_BIND_CODE(0x0053cf50, nfs::memory::DeleteOwnedStorage<0x0053cf50, &nfs::frontend::RestoreIconPanelItemDispatch<0x0053cf70>>);
NFS_DIAGNOSTIC_CODE(0x0053cf50, nfs::memory::DeleteOwnedStorage<0x0053cf50, &nfs::frontend::RestoreIconPanelItemDispatch<0x0053cf70>>);
NFS_BIND_CODE(0x0053cfd0, nfs::frontend::RestoreIconPanelItemDispatch<0x0053cfd0>);
NFS_DIAGNOSTIC_CODE(0x0053cfd0, nfs::frontend::RestoreIconPanelItemDispatch<0x0053cfd0>);
NFS_BIND_CODE(0x0053cfb0, nfs::memory::DeleteOwnedStorage<0x0053cfb0, &nfs::frontend::RestoreIconPanelItemDispatch<0x0053cfd0>>);
NFS_DIAGNOSTIC_CODE(0x0053cfb0, nfs::memory::DeleteOwnedStorage<0x0053cfb0, &nfs::frontend::RestoreIconPanelItemDispatch<0x0053cfd0>>);
NFS_BIND_CODE(0x00543020, nfs::frontend::RestoreIconPanelItemDispatch<0x00543020>);
NFS_DIAGNOSTIC_CODE(0x00543020, nfs::frontend::RestoreIconPanelItemDispatch<0x00543020>);
NFS_BIND_CODE(0x00543000, nfs::memory::DeleteOwnedStorage<0x00543000, &nfs::frontend::RestoreIconPanelItemDispatch<0x00543020>>);
NFS_DIAGNOSTIC_CODE(0x00543000, nfs::memory::DeleteOwnedStorage<0x00543000, &nfs::frontend::RestoreIconPanelItemDispatch<0x00543020>>);
NFS_BIND_CODE(0x00543080, nfs::frontend::RestoreIconPanelItemDispatch<0x00543080>);
NFS_DIAGNOSTIC_CODE(0x00543080, nfs::frontend::RestoreIconPanelItemDispatch<0x00543080>);
NFS_BIND_CODE(0x00543060, nfs::memory::DeleteOwnedStorage<0x00543060, &nfs::frontend::RestoreIconPanelItemDispatch<0x00543080>>);
NFS_DIAGNOSTIC_CODE(0x00543060, nfs::memory::DeleteOwnedStorage<0x00543060, &nfs::frontend::RestoreIconPanelItemDispatch<0x00543080>>);
NFS_BIND_CODE(0x005430e0, nfs::frontend::RestoreIconPanelItemDispatch<0x005430e0>);
NFS_DIAGNOSTIC_CODE(0x005430e0, nfs::frontend::RestoreIconPanelItemDispatch<0x005430e0>);
NFS_BIND_CODE(0x005430c0, nfs::memory::DeleteOwnedStorage<0x005430c0, &nfs::frontend::RestoreIconPanelItemDispatch<0x005430e0>>);
NFS_DIAGNOSTIC_CODE(0x005430c0, nfs::memory::DeleteOwnedStorage<0x005430c0, &nfs::frontend::RestoreIconPanelItemDispatch<0x005430e0>>);
NFS_BIND_CODE(0x00543140, nfs::frontend::RestoreIconPanelItemDispatch<0x00543140>);
NFS_DIAGNOSTIC_CODE(0x00543140, nfs::frontend::RestoreIconPanelItemDispatch<0x00543140>);
NFS_BIND_CODE(0x00543120, nfs::memory::DeleteOwnedStorage<0x00543120, &nfs::frontend::RestoreIconPanelItemDispatch<0x00543140>>);
NFS_DIAGNOSTIC_CODE(0x00543120, nfs::memory::DeleteOwnedStorage<0x00543120, &nfs::frontend::RestoreIconPanelItemDispatch<0x00543140>>);
NFS_BIND_CODE(0x00543170, nfs::frontend::RestoreIconPanelItemDispatch<0x00543170>);
NFS_DIAGNOSTIC_CODE(0x00543170, nfs::frontend::RestoreIconPanelItemDispatch<0x00543170>);
NFS_BIND_CODE(0x00543150, nfs::memory::DeleteOwnedStorage<0x00543150, &nfs::frontend::RestoreIconPanelItemDispatch<0x00543170>>);
NFS_DIAGNOSTIC_CODE(0x00543150, nfs::memory::DeleteOwnedStorage<0x00543150, &nfs::frontend::RestoreIconPanelItemDispatch<0x00543170>>);
NFS_BIND_CODE(0x007aa060, nfs::frontend::RestoreIconPanelItemDispatch<0x007aa060>);
NFS_DIAGNOSTIC_CODE(0x007aa060, nfs::frontend::RestoreIconPanelItemDispatch<0x007aa060>);
NFS_BIND_CODE(0x007b4260, nfs::memory::DeleteOwnedStorage<0x007b4260, &nfs::frontend::RestoreIconPanelItemDispatch<0x007aa060>>);
NFS_DIAGNOSTIC_CODE(0x007b4260, nfs::memory::DeleteOwnedStorage<0x007b4260, &nfs::frontend::RestoreIconPanelItemDispatch<0x007aa060>>);
NFS_BIND_CODE(0x007b42a0, nfs::frontend::RestoreIconPanelItemDispatch<0x007b42a0>);
NFS_DIAGNOSTIC_CODE(0x007b42a0, nfs::frontend::RestoreIconPanelItemDispatch<0x007b42a0>);
NFS_BIND_CODE(0x007b4280, nfs::memory::DeleteOwnedStorage<0x007b4280, &nfs::frontend::RestoreIconPanelItemDispatch<0x007b42a0>>);
NFS_DIAGNOSTIC_CODE(0x007b4280, nfs::memory::DeleteOwnedStorage<0x007b4280, &nfs::frontend::RestoreIconPanelItemDispatch<0x007b42a0>>);
NFS_BIND_CODE(0x007b4970, nfs::frontend::RestoreIconPanelItemDispatch<0x007b4970>);
NFS_DIAGNOSTIC_CODE(0x007b4970, nfs::frontend::RestoreIconPanelItemDispatch<0x007b4970>);
NFS_BIND_CODE(0x007b4950, nfs::memory::DeleteOwnedStorage<0x007b4950, &nfs::frontend::RestoreIconPanelItemDispatch<0x007b4970>>);
NFS_DIAGNOSTIC_CODE(0x007b4950, nfs::memory::DeleteOwnedStorage<0x007b4950, &nfs::frontend::RestoreIconPanelItemDispatch<0x007b4970>>);
NFS_BIND_CODE(0x007b49a0, nfs::frontend::RestoreIconPanelItemDispatch<0x007b49a0>);
NFS_DIAGNOSTIC_CODE(0x007b49a0, nfs::frontend::RestoreIconPanelItemDispatch<0x007b49a0>);
NFS_BIND_CODE(0x007b4980, nfs::memory::DeleteOwnedStorage<0x007b4980, &nfs::frontend::RestoreIconPanelItemDispatch<0x007b49a0>>);
NFS_DIAGNOSTIC_CODE(0x007b4980, nfs::memory::DeleteOwnedStorage<0x007b4980, &nfs::frontend::RestoreIconPanelItemDispatch<0x007b49a0>>);
NFS_BIND_CODE(0x007b49d0, nfs::frontend::RestoreIconPanelItemDispatch<0x007b49d0>);
NFS_DIAGNOSTIC_CODE(0x007b49d0, nfs::frontend::RestoreIconPanelItemDispatch<0x007b49d0>);
NFS_BIND_CODE(0x007b49b0, nfs::memory::DeleteOwnedStorage<0x007b49b0, &nfs::frontend::RestoreIconPanelItemDispatch<0x007b49d0>>);
NFS_DIAGNOSTIC_CODE(0x007b49b0, nfs::memory::DeleteOwnedStorage<0x007b49b0, &nfs::frontend::RestoreIconPanelItemDispatch<0x007b49d0>>);
