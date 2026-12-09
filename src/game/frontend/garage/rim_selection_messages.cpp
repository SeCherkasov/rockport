#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/garage/rim_selection_detail.h"

namespace nfs::frontend {
using namespace rim_selection_detail;

namespace {
constexpr unsigned kRememberDiameter = 0xc519bfbfu;
constexpr unsigned kIncreaseDiameter = 0xd9feec59u;
constexpr unsigned kDecreaseDiameter = 0x5073ef13u;
constexpr unsigned kLeaveRims = 0x911ab364u;
constexpr unsigned kRefreshRim = 0x5a928018u;
}

void RimSelectionScreen::HandleMessage(unsigned message, void* first, void* second, void* third) {
    parts.HandleMessage(message, first, second, third);
    switch (message) {
        case kRememberDiameter:
            Global<int>(NFS_AT(data_00905E38)) = View(this)->diameter;
            return;
        case kIncreaseDiameter:
            StepDiameter(1);
            return;
        case kDecreaseDiameter:
            StepDiameter(-1);
            return;
        case kLeaveRims: {
            const unsigned category = View(this)->parts.category;
            const unsigned subcategory = View(this)->parts.subcategoryWord;
            const void* const target = Global<const void*>(NFS_AT(data_00905EAC));
            ::nfs::frontend::ScreenPackageStack::SwitchAs<void NFS_THISCALL(void*, const void*, unsigned, int, int)>(
                Engine(), target, (category << 16) | subcategory, 0, 0);
            return;
        }
        case kRefreshRim: {
            void* const shown = Slot<void* NFS_THISCALL(void*)>(this, 0x18)(this);
            if (shown == nullptr)
                return;
            if (CodeAt<int NFS_THISCALL(void*, void*)>(0x007aeca0u)(Menu(), shown) != 0)
                return;
            At<unsigned>(shown, 0x20) = At<unsigned>(shown, 0x20) & 0xfu;
            RefreshSelection(this);
            return;
        }
        default:
            return;
    }
}

} // namespace nfs::frontend
