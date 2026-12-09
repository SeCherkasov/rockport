#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/widgets/array_scroller.h"
#include "game/frontend/career/rap_sheet_infractions_detail.h"

namespace nfs::frontend {
using namespace infractions_detail;
namespace {
constexpr unsigned kToggleOutstanding = 0xC519BFC4u;
constexpr unsigned kBack = 0xE1FDE1D1u;
}
void RapSheetInfractionsScreen::HandleMessage(volatile unsigned& message, volatile unsigned& first,
                                              volatile unsigned& second, volatile unsigned& third) {
    const unsigned heldThird = third;
    const unsigned heldFirst = first;
    const unsigned heldMessage = message;
    const unsigned heldSecond = second;
    ArrayScroller::DispatchFromOwner(this, heldMessage, heldFirst, heldSecond, heldThird);
    switch (heldMessage) {
    case kToggleOutstanding: {
        auto& selected = static_cast<volatile RapSheetInfractionsScreen*>(this)->showOutstanding;
        selected = selected == 0 ? 1 : 0;
        RebuildRows();
        break;
    }
    case kBack:
        // Native reuses the true incoming packet for its OpenScreen tail.
        third = 0;
        second = 0;
        first = 0;
        message = NFS_AT(rdata_0089D370);
        ::nfs::frontend::ScreenPackageStack::Switch(Engine(), reinterpret_cast<unsigned char*>(static_cast<unsigned>(message)),
                         Pointer(first), Pointer(second), static_cast<char>(third));
        break;
    default:
        break;
    }
}
}  // namespace nfs::frontend
