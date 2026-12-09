#include "game/frontend/screens/owned_dialog_session.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/online/personal_rankings_screen_detail.h"

namespace nfs::frontend {
using namespace personal_rankings_detail;
namespace {
enum class RankingsMessage : unsigned {
    PreviousCategory = 0x5073ef13u,
    NextCategory = 0xd9feec59u,
    Retry = 0x4ebed0a1u,
    Back = 0x00ca4ce1u,
    DismissExplanation = 0x911ab364u
};
}
void OnlinePersonalRankingsScreen::RequestRanks() {
    PersonalRankingsRequest::RequestRanks(this);
}
void OnlinePersonalRankingsScreen::ChangeCategory(bool forward) {
    auto* const fields = static_cast<volatile OnlinePersonalRankingsScreen*>(this);
    const unsigned next = fields->category + (forward ? 1u : 0xffffffffu);
    fields->category = next;
    const int signedNext = __builtin_bit_cast(int, next);
    if (forward) {
        if (signedNext >= 3) fields->category = 0;
    } else if (signedNext < 0) {
        fields->category = 2;
    }
    fields->requestCompleted = 0;
    RequestRanks();
}
void OnlinePersonalRankingsScreen::RetryOrExplain() {
    auto* const fields = static_cast<volatile OnlinePersonalRankingsScreen*>(this);
    void* const dialog = fields->waitDialog;
    if (dialog != nullptr) {
        ::nfs::frontend::OwnedDialogSession::Dismiss(dialog);
        fields->waitDialog = nullptr;
    }
    if (fields->status == 0) {
        RequestRanks();
        fields->requestCompleted = 1;
        return;
    }
    const char* const heldPackage = fields->base.packageName;
    const unsigned body = FindOrFallback(0xb6aae6a6u);
    ShowOneButton_598970(reinterpret_cast<unsigned>(heldPackage), NFS_AT(sharedZeroSentinel),
                          1, 0x417b2601u, 0x911ab364u, 0x911ab364u,
                          body, 0xb6aae6a6u);
}
void OnlinePersonalRankingsScreen::Leave(volatile unsigned* arguments) {
    if (IsOverlay()) {
        ::nfs::frontend::ScreenPackageStack::Pop(Engine(), 1);
        return;
    }
    Global<unsigned char>(NFS_AT(bss_0091CA86)) = 1;
    // The native tail reuses the true four incoming words, not a local packet.
    arguments[3] = 0;
    arguments[2] = 0;
    arguments[1] = 0;
    arguments[0] = NFS_AT(rdata_0089B044);
    void* const engine = Engine();
    const unsigned message = arguments[0];
    const unsigned first = arguments[1];
    const unsigned second = arguments[2];
    const unsigned third = arguments[3];
    ::nfs::frontend::ScreenPackageStack::Switch(engine, reinterpret_cast<unsigned char*>(message),
                      reinterpret_cast<void*>(first), reinterpret_cast<void*>(second),
                      static_cast<char>(third));
}
void OnlinePersonalRankingsScreen::HandleMessage(volatile unsigned* arguments) {
    const auto message = static_cast<RankingsMessage>(arguments[0]);
    switch (message) {
    case RankingsMessage::PreviousCategory: ChangeCategory(false); break;
    case RankingsMessage::NextCategory: ChangeCategory(true); break;
    case RankingsMessage::Retry: RetryOrExplain(); break;
    case RankingsMessage::Back:
    case RankingsMessage::DismissExplanation: Leave(arguments); break;
    }
}
} // namespace nfs::frontend
