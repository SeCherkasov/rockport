#include "game/frontend/widgets/icon_panel_item.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/garage/set_stock_part_option.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Constructor of the stock-part option (vtable 0x008B7564); its destructor
// and deleting entry are owned beside the typed body.

namespace nfs::frontend {

// 0x00586FA0 (msvc/ctorhashed.cpp ConstructHashed): thiscall, `ret 0xc`.

// 0x007AA070, 71 bytes. The base option is built with `key`, 0x60A662F5
// and 0 (0x00586FA0); +0x58 takes the owned object, +0x4C the word
// 0x00890978, +0x54 one, +0x50 `value` doubled into both halves
// ((value << 16) | value over the whole word), the vtable 0x008B7564 goes in
// and the byte +0x45 is set. Nothing calls it directly. Thiscall,
// `ret 0xc`, this in eax.
SetStockPartOption* SetStockPartOption::Initialize(void* owned, unsigned key,
                                                   unsigned value) {
    base.Initialize(key, reinterpret_cast<void*>(0x60a662f5u), nullptr);
    const unsigned duplicatedValue = (value << 16) | value;
    volatile SetStockPartOption* const publication = this;
    publication->field_58 = owned;
    publication->field_4c = NFS_AT(sharedZeroSentinel);
    publication->field_54 = 1u;
    publication->field_50 = duplicatedValue;
    publication->base.table = NFS_AT(rdata_008B7518, 0x4c);
    publication->base.field_45 = 1u;
    return this;
}

void* NFS_THISCALL ConstructStockPartOption(void* self, void* owned,
                                           unsigned key, unsigned value) {
    return static_cast<SetStockPartOption*>(self)->Initialize(owned, key, value);
}

__attribute__((naked, noipa)) bool NFS_THISCALL IsStockPartOptionStock(const SetStockPartOption*) {
    asm volatile("movb $1, %%al\n\tret" ::: "eax");
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007AA070, nfs::frontend::ConstructStockPartOption);
NFS_DIAGNOSTIC_CODE(0x007AA070, nfs::frontend::ConstructStockPartOption);

NFS_BIND_CODE(0x007aa0c0, nfs::frontend::IsStockPartOptionStock);
NFS_DIAGNOSTIC_CODE(0x007aa0c0, nfs::frontend::IsStockPartOptionStock);
