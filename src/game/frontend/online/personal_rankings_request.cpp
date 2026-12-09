#include "core/original_data/shared/online_mixed_operands.h"
#include "game/frontend/screens/base_screen.h"
#include "game/net/rooms/lobbycore.h"
#include "game/frontend/screens/owned_dialog_session.h"
#include "game/frontend/online/personal_rankings_request.h"
#include "game/frontend/manager/manager.h"
#include "core/hook.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {
int Slot_78b800(int position, int base, int kind);
void NFS_THISCALL RemoveByHandler_793170(void* owner, unsigned callback, unsigned char every);
int NFS_THISCALL OpenChannelPair_7976f0(void* owner, int slot, unsigned callback, unsigned context);
}
namespace nfs::sweep13 {
void* GetSingleton_799f50();
}
namespace nfs::frontend {
unsigned FindOrFallback(unsigned key);
void* ShowOneButton_598970(unsigned package, unsigned name, unsigned kind,
                          unsigned first, unsigned second, unsigned third, unsigned text, ...);

void* FieldOfNamed_591e90(const char* name);

namespace {
constexpr unsigned kErrorText = 0x6cf6e689u;
constexpr unsigned kWaitingText = 0x12df9f4fu;
constexpr unsigned kDismissError = 0x911ab364u;
constexpr unsigned kCancelWait = 0x00ca4ce1u;

#define RANK_FRAME __attribute__((noipa, optimize("no-omit-frame-pointer")))
#define RANK_CLOBBERS "ecx", "edx", "cc", "memory", \
    "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)"

// The callback/flag packet is already pending at the owner lookup. For a new
// request its slot is published between that packet and the lookup, as native.
RANK_FRAME void CancelPrevious(PersonalRankingsRequest* publishTo, int slot,
                               volatile unsigned* destructionCredits) {
    volatile unsigned frame = 0;
    const unsigned callback = reinterpret_cast<unsigned>(&PersonalRankingsRequest::Complete);
    asm volatile(
        "pushl $1\n\tpushl %[callback]\n\ttestl %%ebx, %%ebx\n\tjz 2f\n\t"
        "movl $2, (%%ebx)\n\t2:\n\ttestl %%esi, %%esi\n\tjz 1f\n\t"
        "movl %%edi, 0x278(%%esi)\n\t1:\n\tcall %P[owner]\n\t"
        "movl %%eax, %%ecx\n\tcall %P[remove]"
        : : "S"(publishTo), "D"(slot), "b"(destructionCredits), [callback] "m"(callback),
            [owner] "i"(&::nfs::net::LobbyCore::Global),
            [remove] "i"(&net::RemoveByHandler_793170), [frame] "m"(frame)
        : "eax", RANK_CLOBBERS);
}

// Localization's key is the eighth word of ShowOneButton's variadic packet.
// The package was captured before localization and remains held across it.
RANK_FRAME void* ShowRequestDialog(void* package, const char* name, unsigned key,
                                   unsigned first, unsigned dismiss) {
    volatile unsigned frame = 0;
    void* dialog;
    asm volatile(
        "pushl %%edi\n\tcall %P[text]\n\tpushl %%eax\n\t"
        "pushl %[dismiss]\n\tpushl %[dismiss]\n\tpushl %[first]\n\t"
        "pushl $1\n\tpushl %%ebx\n\tpushl %%esi\n\tcall %P[show]\n\taddl $32, %%esp"
        : "=a"(dialog)
        : "S"(package), "b"(name), "D"(key), [first] "m"(first),
          [dismiss] "m"(dismiss), [text] "i"(&FindOrFallback),
          [show] "i"(&ShowOneButton_598970), [frame] "m"(frame)
        : RANK_CLOBBERS);
    return dialog;
}
#undef RANK_CLOBBERS
#undef RANK_FRAME
} // namespace

struct PersonalRankingsRequest::Destruction {
    PersonalRankingsRequest* screen;
    // Native state 1 owns arrays and base; state 0 owns only the base.
    volatile unsigned credits = 0;
};

void NFS_THISCALL PersonalRankingsRequest::RequestRanks(void* raw) {
    auto* const screen = static_cast<PersonalRankingsRequest*>(raw);
    auto* const state = static_cast<volatile PersonalRankingsRequest*>(screen);
    void* const pool = sweep13::GetSingleton_799f50();
    const int base = state->slotBase;
    const int category = state->category;
    const int kind = state->rankingKind;
    const int slot = net::Slot_78b800(category, base, kind);
    CancelPrevious(screen, slot, nullptr);
    const int currentSlot = state->requestSlot;
    const int status = net::OpenChannelPair_7976f0(
        pool, currentSlot, reinterpret_cast<unsigned>(&PersonalRankingsRequest::Complete), reinterpret_cast<unsigned>(screen));
    state->requestStatus = status;
    screen->PresentResult(status);
}

void PersonalRankingsRequest::PresentResult(int status) {
    auto* const state = static_cast<volatile PersonalRankingsRequest*>(this);
    if (status < 0) {
        void* const heldPackage = state->package;
        ShowRequestDialog(heldPackage, reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)),
                          kErrorText, 0x417b2601u, kDismissError);
    } else if (status == 0) {
        RefreshStatistics(this);
        FEManager::Current()->allowControllerPromptsDuringSimulation = 1;
    } else {
        void* const heldPackage = state->package;
        void* const dialog = ShowRequestDialog(
            heldPackage, reinterpret_cast<const char*>(NFS_AT(animatingFlagName)),
            kWaitingText, 0x1a294dadu, kCancelWait);
        state->waitDialog = dialog;
    }
}

void PersonalRankingsRequest::DismissWaitDialog() {
    auto* const state = static_cast<volatile PersonalRankingsRequest*>(this);
    void* const dialog = state->waitDialog;
    if (dialog != nullptr) {
        ::nfs::frontend::OwnedDialogSession::Dismiss(dialog);
        state->waitDialog = nullptr;
    }
}

void PersonalRankingsRequest::ReleaseOverlayFlag() {
    if (static_cast<volatile PersonalRankingsRequest*>(this)->package != nullptr) {
        const void* const overlay = FieldOfNamed_591e90(
            reinterpret_cast<const char*>(NFS_AT(rdata_0089E8E4)));
        if (overlay == nullptr)
            *reinterpret_cast<volatile unsigned char*>(NFS_AT(bss_0091CA87)) = 0;
        else
            *reinterpret_cast<volatile unsigned char*>(NFS_AT(bss_0091CA88)) = 0;
    }
}

void PersonalRankingsRequest::ReleaseBase(void* payload) {
    auto& state = *static_cast<Destruction*>(payload);
    if (state.credits != 0) {
        state.credits = 0;
        reinterpret_cast<::nfs::frontend::BaseScreen*>(state.screen)->Destroy();
    }
}

void PersonalRankingsRequest::DestroyStorage(void* payload) {
    auto& state = *static_cast<Destruction*>(payload);
    auto* const screen = state.screen;
    static_cast<volatile PersonalRankingsRequest*>(screen)->table = NFS_AT(rdata_0089E8E4, 0x24);
    CancelPrevious(nullptr, 0, &state.credits);
    screen->DismissWaitDialog();
    screen->ReleaseOverlayFlag();
    FEManager::Current()->allowControllerPromptsDuringSimulation = 1;
    state.credits = 0;
    reinterpret_cast<::nfs::frontend::BaseScreen*>(screen)->Destroy();
}

void NFS_THISCALL PersonalRankingsRequest::Destroy(void* raw) {
    Destruction state{static_cast<PersonalRankingsRequest*>(raw)};
    platform::RunWithRuntimeCleanup(DestroyStorage, ReleaseBase, &state);
}

} // namespace nfs::frontend
NFS_BIND_CODE(0x0054b730, nfs::frontend::PersonalRankingsRequest::RequestRanks);
NFS_DIAGNOSTIC_CODE(0x0054b730, nfs::frontend::PersonalRankingsRequest::RequestRanks);
NFS_BIND_CODE(0x0054b680, nfs::frontend::PersonalRankingsRequest::Destroy);
NFS_DIAGNOSTIC_CODE(0x0054b680, nfs::frontend::PersonalRankingsRequest::Destroy);
