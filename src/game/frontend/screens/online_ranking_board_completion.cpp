#include "game/frontend/language/language_services.h"
#include "game/frontend/screens/online_ranking_board.h"
#include "game/frontend/screens/owned_dialog_session.h"
#include "game/frontend/manager/manager.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
unsigned FindOrFallback(unsigned key);

namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// Reuse the existing one-word cdecl lookup profile and raw pointer answer.
inline const char* LocalText(unsigned key) {
    return reinterpret_cast<const char*>(::nfs::frontend::FindOrFallback(
        key));
}
}  // namespace

// The response is borrowed: inspect it only after dialog dismissal and the
// fresh manager update. Keep the lookup inside the banner argument expression.
void OnlineRankingBoard::PublishPendingActionCompletion(
    void* answer, Class_0089F044* self) {
    using BannerFn = void(void* owner, const char* text, int kind, unsigned a,
                          unsigned b, unsigned c, const char* body,
                          unsigned tail);

    if (At<unsigned>(answer, 0x0c) == 0) {
        OnlineRankingBoard::RefreshSelection(self, 0u);
        return;
    }
    ::nfs::CodeAt<BannerFn>(0x00598970u)(
        self->field_10, reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)), 1,
        0x417b2601u, 0x911ab364u, 0x911ab364u, LocalText(0x6cf6e689u),
        0x6cf6e689u);
}

// 0x558A70 is cdecl(answer, whole board), not a member-call packet. The
// registration supplies this same board as its context; no physical void
// reply or additional record extent is asserted.
void OnlineRankingBoard::CompletePendingAction(void* answer, Class_0089F044* self) {
    OwnedDialogSession::Dismiss(At<void*>(self, 0x26c));
    At<void*>(self, 0x26c) = nullptr;
    FEManager::Current()->allowControllerPromptsDuringSimulation = 1;
    self->field_44 = -1;

    PublishPendingActionCompletion(answer, self);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00558a70, nfs::frontend::OnlineRankingBoard::CompletePendingAction);
NFS_DIAGNOSTIC_CODE(0x00558a70, nfs::frontend::OnlineRankingBoard::CompletePendingAction);
