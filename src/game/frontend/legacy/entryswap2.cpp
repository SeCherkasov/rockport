#include "game/frontend/garage/carcustomizemanager.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/garage/set_stock_part_option.h"
#include "core/original_data/shared/objects.h"

// A caller of the row swap 0x007B5870 on the screen at 0x009B9EC0
// (unassigned_05.obj), now handled by CarCustomizeManager cart staging.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}


}  // namespace

// 0x007B7000, 47 bytes, slot 20 of 0x008B7518. Unless bits 4..7 of the
// word +0x20 of the entry at +0x58 read 1, the screen 0x009B9EC0 swaps
// the entry (0x007B5870) and the entry's word +0x20 keeps its low four bits
// with 0x20 put over them. The five stack words are unused. Thiscall,
// `ret 0x14`.
void NFS_THISCALL Refresh_7b7000(void* self, int first, int second,
                                 int third, int fourth, int fifth) {
    auto* const setStockPartOption = static_cast<SetStockPartOption*>(self);
    (void)first;
    (void)second;
    (void)third;
    (void)fourth;
    (void)fifth;
    void* entry = setStockPartOption->field_58;
    if ((At<unsigned char>(entry, 0x20) & 0xf0u) == 0x10u) {
        return;
    }
    CarCustomizeManager::Instance()->ReplacePendingPart(
        static_cast<SelectablePartRecord*>(entry));
    entry = setStockPartOption->field_58;
    At<unsigned>(entry, 0x20) = (At<unsigned>(entry, 0x20) & 0xfu) | 0x20u;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007b7000, nfs::frontend::Refresh_7b7000);
NFS_DIAGNOSTIC_CODE(0x007b7000, nfs::frontend::Refresh_7b7000);
