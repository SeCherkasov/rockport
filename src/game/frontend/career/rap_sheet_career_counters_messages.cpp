#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/widgets/array_scroller.h"
#include "game/frontend/career/rap_sheet_career_counters_detail.h"

namespace nfs::frontend {
using namespace career_counters_detail;
namespace { constexpr unsigned kBack = 0xE1FDE1D1u; }
void RapSheetCareerCountersScreen::HandleMessage(volatile unsigned& message, volatile unsigned& first,
                                                volatile unsigned& second, volatile unsigned& third) {
    const unsigned heldThird = third;
    const unsigned heldSecond = second;
    const unsigned heldMessage = message;
    const unsigned heldFirst = first;
    ArrayScroller::DispatchFromOwner(this, heldMessage, heldFirst, heldSecond, heldThird);
    if (heldMessage == kBack) {
        void* const engine = Engine();
        third = 0;
        second = 0;
        first = 0;
        message = NFS_AT(rdata_0089D370);
        ::nfs::frontend::ScreenPackageStack::Switch(engine, reinterpret_cast<unsigned char*>(static_cast<unsigned>(message)),
                         Pointer(first), Pointer(second), static_cast<char>(third));
    }
}
}  // namespace nfs::frontend
