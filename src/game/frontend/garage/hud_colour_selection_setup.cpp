#include "game/frontend/garage/hud_colour_selection_detail.h"

namespace nfs::frontend {
using namespace hud_colour_detail;

void HudColourSelectionScreen::ResetScroll() {
    if (View(this)->parts.field_129 == 0)
        return;
    View(this)->parts.field_11c = 0;
    View(this)->parts.field_119 = 1;
    View(this)->parts.field_11a = 0;
    View(this)->parts.field_110 = 0;
}

void HudColourSelectionScreen::SelectInitialCategory() {
    void* const list = reinterpret_cast<unsigned char*>(this) + 0x2c;
    const unsigned pending = Global<unsigned>(NFS_AT(bss_009B9E84));
    ResetScroll();
    if (pending != 0) {
        Slot<void NFS_THISCALL(void*, unsigned)>(list, 0x40)(list, pending);
        Global<unsigned>(NFS_AT(bss_009B9E84)) = 0;
    } else {
        Slot<void NFS_THISCALL(void*, unsigned)>(list, 0x40)(list, 1);
    }
}

void HudColourSelectionScreen::Setup() {
    View(this)->parts.details.labelHash = 0xb1b0e8afu;
    sweep51::Insert_7b7a50(this, reinterpret_cast<void*>(0x86),
        reinterpret_cast<void*>(0x70f56628u), reinterpret_cast<void*>(0xe18ddce1u));
    sweep51::Insert_7b7a50(this, reinterpret_cast<void*>(0x87),
        reinterpret_cast<void*>(0xbf6682c9u), reinterpret_cast<void*>(0xe18ddce0u));
    sweep51::Insert_7b7a50(this, reinterpret_cast<void*>(0x85),
        reinterpret_cast<void*>(0xcc9e1ce4u), reinterpret_cast<void*>(0xe18ddcdfu));
    SelectInitialCategory();
    RebuildColourRows();
    RefreshTachByRedline_7b2460(this);
    PublishCarColours();
    RefreshSlot(this);
}

} // namespace nfs::frontend
