#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/garage/paint_selection_detail.h"

namespace nfs::frontend {
namespace {
constexpr unsigned kDropPendingPaint=0x5a928018u;
constexpr unsigned kBack=0x911ab364u;
constexpr unsigned kSwitchPalette=0x5073ef13u;
constexpr unsigned kSwitchPaletteAlternate=0xd9feec59u;
constexpr unsigned kRememberPalette=0xc519bfbfu;
}
void PaintSelectionScreen::TogglePalette() {
    View(this)->namedPalette=View(this)->namedPalette==0 ? 1 : 0;
    unsigned wanted=0;
    if (At<void*>(SelectedRow(this),0xc)!=nullptr) {
        void* const part=At<void*>(SelectedRow(this),0xc);
        wanted=ReadAttribute(part,0xebb03e66u);
    }
    BuildPaintRows(wanted);
    RefreshSlot(this);
}
void PaintSelectionScreen::HandleMessage(unsigned message,void* first,void* second,void* third) {
    parts.HandleMessage(message,first,second,third);
    switch (message) {
    case kDropPendingPaint: {
        void* const item=Slot<void* NFS_THISCALL(void*)>(this,0x18)(this);
        if (item==nullptr || CodeAt<unsigned NFS_THISCALL(void*,void*)>(0x007aeca0u)(Menu(),item)!=0) return;
        At<unsigned>(item,0x20)&=0xfu;
        RefreshSlot(this);
        break;
    }
    case kBack: {
        const unsigned category=View(this)->parts.category;
        const unsigned subcategory=View(this)->parts.subcategoryWord;
        void* const target=Global<void*>(NFS_AT(data_00905EAC));
        const unsigned packed=(category<<16)|subcategory;
        void* const engine=Global<void*>(NFS_AT(publishedFrontendController));
        ::nfs::frontend::ScreenPackageStack::SwitchAs<void NFS_THISCALL(void*,void*,unsigned,unsigned,unsigned)>(engine,target,packed,0,0);
        break;
    }
    case kSwitchPalette:
    case kSwitchPaletteAlternate: TogglePalette(); break;
    case kRememberPalette: Global<unsigned>(NFS_AT(data_00905E38))=View(this)->namedPalette; break;
    default: break;
    }
}
} // namespace nfs::frontend
