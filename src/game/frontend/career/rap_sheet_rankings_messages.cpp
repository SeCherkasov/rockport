#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/widgets/array_scroller.h"
#include "game/frontend/career/rap_sheet_rankings_detail.h"
#include "game/frontend/engine/fengine.h"

namespace nfs::frontend {
using namespace rankings_detail;
namespace {
constexpr unsigned kPageUp = 0x35F8620Bu;
constexpr unsigned kPageDown = 0x72619778u;
constexpr unsigned kSelectionChanged = 0x911C0A4Bu;
constexpr unsigned kToggleLifetime = 0xC519BFC4u;
constexpr unsigned kBack = 0xE1FDE1D1u;
}
void RapSheetRankingsScreen::PublishPage() {
    auto& fields = *static_cast<volatile RapSheetRankingsScreen*>(this);
    const unsigned first = static_cast<unsigned>(fields.rankings.firstVisible);
    const int page = std::bit_cast<int>(fields.playerRank - first);
    unsigned message = 0x58B123F7u;
    void* wrapper;
    if (page > 0 && page <= std::bit_cast<int>(stl::RingPositionOf(&rankings.rows, nullptr))) {
        wrapper = Engine();
        message = str::HashFormatted(Text(NFS_AT(rdata_0089C32C)), page);
    } else {
        wrapper = Engine();
    }
    const unsigned list = reinterpret_cast<unsigned>(At<void*>(wrapper, 0)) + 0xD8u;
    if (list == 0) return;
    void* node = At<void*>(Pointer(list), 8);
    while (node != nullptr) {
        static_cast<FEngine*>(At<void*>(wrapper, 0))->QueueMessage(Pointer(message), nullptr, node, Pointer(0xFFFFFFFCu), nullptr);
        node = At<void*>(node, 4);
    }
}
void RapSheetRankingsScreen::HandleMessage(volatile unsigned& message, volatile unsigned& first,
                                           volatile unsigned& second, volatile unsigned& third) {
    const unsigned heldThird = third;
    const unsigned heldFirst = first;
    const unsigned heldMessage = message;
    const unsigned heldSecond = second;
    ArrayScroller::DispatchFromOwner(this, heldMessage, heldFirst, heldSecond, heldThird);
    switch (heldMessage) {
    case kPageUp:
    case kPageDown:
    case kSelectionChanged:
        PublishPage();
        break;
    case kToggleLifetime:
        Global<unsigned char>(NFS_AT(bss_0091CA35)) = LifetimeMode() == 0 ? 1 : 0;
        RebuildRows();
        break;
    case kBack:
        Global<unsigned char>(NFS_AT(bss_0091CA34)) = LifetimeMode();
        // These are the original four incoming cells, also reused by the native tail.
        third = 0;
        second = 0;
        first = 0;
        message = NFS_AT(rdata_0089D3A0);
        ::nfs::frontend::ScreenPackageStack::Switch(Engine(), reinterpret_cast<unsigned char*>(static_cast<unsigned>(message)),
                         Pointer(first), Pointer(second), static_cast<char>(third));
        break;
    default:
        break;
    }
}
}  // namespace nfs::frontend
