#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/garage/part_style_selection_detail.h"

namespace nfs::frontend {
using namespace part_style_detail;
namespace {
enum class PartStyleMessage : unsigned {
    PreviousStyle = 0x5073ef13u,
    ReleaseSelectedRow = 0x5a928018u,
    ReturnToPackage = 0x911ab364u,
    CategoryChanged = 0x9120409eu,
    SelectionChanged = 0xb5971bf1u,
    RememberStyle = 0xc519bfbfu,
    NextStyle = 0xd9feec59u,
};
}

void PartStyleSelectionScreen::ChangeStyle(int oldStyle, int nextStyle) {
    if (nextStyle == oldStyle)
        return;
    View(this)->style = nextStyle;
    void* volatile wanted = nullptr;
    FillRows(wanted);
    RefreshSlot(this);
}

void PartStyleSelectionScreen::StepStyle(int direction) {
    const int oldStyle = View(this)->style;
    unsigned next = static_cast<unsigned>(oldStyle);
    if (direction == -1) {
        --next;
        if (__builtin_bit_cast(int, next) < 0)
            next = 3;
    } else if (direction == 1) {
        ++next;
        if (__builtin_bit_cast(int, next) > 3)
            next = 0;
    }
    ChangeStyle(oldStyle, __builtin_bit_cast(int, next));
}

void PartStyleSelectionScreen::RememberCurrentPosition() {
    void* const item = View(this)->parts.field_38;
    void* const list = reinterpret_cast<unsigned char*>(this) + 0x2c;
    int position = 0;
    if (item != nullptr)
        position = Slot<int NFS_THISCALL(void*, void*)>(list, 0x24)(list, item);
    Position(this) = position;
}

void PartStyleSelectionScreen::HandleMessage(const volatile unsigned* arguments) {
    void* const third = reinterpret_cast<void*>(arguments[3]);
    void* const first = reinterpret_cast<void*>(arguments[1]);
    const unsigned message = arguments[0];
    void* const second = reinterpret_cast<void*>(arguments[2]);
    parts.HandleMessage(message, first, second, third);
    switch (static_cast<PartStyleMessage>(message)) {
    case PartStyleMessage::ReturnToPackage: {
        const unsigned category = View(this)->parts.category;
        const unsigned subcategory = View(this)->parts.subcategoryWord;
        const unsigned package = Global<unsigned>(NFS_AT(data_00905EA8));
        const unsigned argument = (category << 16) | subcategory;
        void* const engine = Global<void*>(NFS_AT(publishedFrontendController));
        ::nfs::frontend::ScreenPackageStack::SwitchAs<void NFS_THISCALL(void*, unsigned, unsigned, unsigned, unsigned)>(engine, package, argument, 0, 0);
        return;
    }
    case PartStyleMessage::ReleaseSelectedRow: {
        void* const row = Slot<void* NFS_THISCALL(void*)>(this, 0x18)(this);
        if (row != nullptr && FindNode_7aeca0(Menu(), row) == nullptr) {
            At<unsigned>(row, 0x20) &= 0xfu;
            RefreshSlot(this);
        }
        return;
    }
    case PartStyleMessage::PreviousStyle:
        StepStyle(-1);
        return;
    case PartStyleMessage::NextStyle:
        StepStyle(1);
        return;
    case PartStyleMessage::RememberStyle:
        Global<int>(NFS_AT(data_00905E38)) = View(this)->style;
        return;
    case PartStyleMessage::CategoryChanged:
    case PartStyleMessage::SelectionChanged:
        RememberCurrentPosition();
        return;
    default:
        return;
    }
}

} // namespace nfs::frontend
