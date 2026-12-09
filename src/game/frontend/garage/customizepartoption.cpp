#include "core/hook.h"
#include "game/memory/scalar_deleting_storage.h"
#include "core/original.h"
#include "game/frontend/garage/customize_part_option.h"
#include "game/frontend/garage/set_stock_part_option.h"
#include "game/memory/release_transport.h"
#include "game/frontend/original_data/objects.h"

// The stock-part and paint-option owners each destroy their owned record
// before restoring the base IconPanelItem vtable 0x0089B8C8.

namespace nfs::frontend {
namespace {

// Slot 0 of the owned object -- its deleting destructor, thiscall,
// `ret 0x4`.
using OwnedDeleteFn = void* NFS_THISCALL(void* self, int flags);

inline void DeleteOwned(void* owned) {
    if (owned != nullptr) {
        OwnedDeleteFn* const* const table =
            *reinterpret_cast<OwnedDeleteFn* const**>(owned);
        table[0](owned, 1);
    }
}

}  // namespace

// Full body of the 0x007AA0F0 stock-part option destructor.
void SetStockPartOption::Destroy() {
    base.table = NFS_AT(rdata_008B7518, 0x4c);
    DeleteOwned(field_58);
    base.table = NFS_AT(rdata_0089B890, 0x38);
}

void NFS_THISCALL SetStockPartOption::DestroyStorage(SetStockPartOption* self) {
    self->Destroy();
}

SetStockPartOption* SetStockPartOption::DeleteIncoming(
    const volatile unsigned* actualFlags) {
    DestroyStorage(this);
    if ((*actualFlags & 1u) != 0) memory::runtime::ReleaseUnspecified(this);
    return this;
}

// 0x007AA190, 78 bytes. Vtable 0x008B7570 goes in, the object at +0x4C is
// deleted through its slot 0 with 1, the base vtable goes back. The EH
// frame only unwinds. Thiscall, no stack words, bare `ret`.
void CustomizePartOption::Destroy() {
    item.table = NFS_AT(rdata_008B7518, 0x58);
    DeleteOwned(selectedRecord);
    item.table = NFS_AT(rdata_0089B890, 0x38);
}

void NFS_THISCALL CustomizePartOption::DestroyStorage(void* option) {
    static_cast<CustomizePartOption*>(option)->Destroy();
}

__attribute__((noipa, used, force_align_arg_pointer))
static void* DeleteStockPartOptionIncoming(
    SetStockPartOption* self, const volatile unsigned* actualFlags) {
    return self->DeleteIncoming(actualFlags);
}

__attribute__((naked, noipa))
void* NFS_THISCALL DeleteStockPartOptionStorage(SetStockPartOption*, unsigned) {
    asm volatile(
        "leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "ret $4"
        : : [body] "i"(&DeleteStockPartOptionIncoming) : "eax", "memory");
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007aa0f0, nfs::frontend::SetStockPartOption::DestroyStorage);
NFS_DIAGNOSTIC_CODE(0x007aa0f0, nfs::frontend::SetStockPartOption::DestroyStorage);
NFS_BIND_CODE(0x007aa0d0, nfs::frontend::DeleteStockPartOptionStorage);
NFS_DIAGNOSTIC_CODE(0x007aa0d0, nfs::frontend::DeleteStockPartOptionStorage);
NFS_BIND_CODE(0x007aa190, nfs::frontend::CustomizePartOption::DestroyStorage);
NFS_DIAGNOSTIC_CODE(0x007aa190, nfs::frontend::CustomizePartOption::DestroyStorage);

namespace nfs::frontend {

__attribute__((naked, noipa)) void NFS_THISCALL
OnCustomizePartReaction(CustomizePartOption*, unsigned, unsigned, unsigned, unsigned, unsigned) {
    asm volatile("ret $20");
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x007aa180, nfs::frontend::OnCustomizePartReaction);
NFS_DIAGNOSTIC_CODE(0x007aa180, nfs::frontend::OnCustomizePartReaction);

NFS_BIND_CODE(0x007aa1e0,
    nfs::memory::DeleteOwnedStorage<0x007aa1e0, &nfs::frontend::CustomizePartOption::DestroyStorage>);
NFS_DIAGNOSTIC_CODE(0x007aa1e0,
    nfs::memory::DeleteOwnedStorage<0x007aa1e0, &nfs::frontend::CustomizePartOption::DestroyStorage>);
