#include "core/original_data/shared/online_mixed_operands.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/screens/online_ranking_board.h"
#include "game/net/rooms/lobbycore.h"
#include "game/frontend/manager/manager.h"
#include "core/hook.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sweep13 { void* GetSingleton_799f50(); }
namespace nfs::net {
void NFS_THISCALL RemoveByHandler_793170(void* self, unsigned key, unsigned char every);
}

// 0x560220: whole board, void native4 thiscall0 / RET0.
// Keep callback 558A70 registration and the three distinct signed replies.
namespace nfs::frontend {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

// 0x00799F50 -- cdecl, no arguments, `ret`; it never reads ecx.
using ContextFn = void*();
// 0x0078B800 -- cdecl, three arguments, `ret`.
using ResolveFn = void*(void* a, void* b, void* c);
// 0x007976F0 -- thiscall, three stack arguments, `ret 0xC`.
using StartFn = int NFS_THISCALL(void* context, void* resolved, void* table,
                                 void* owner);
// 0x0056BC10 HashTable_FindOrFallback -- cdecl, one argument, `ret`.
// 0x00598970 -- cdecl, `ret`; it takes the address of its eighth slot, so
// everything from there on is a variable argument list. The original pushes
// exactly eight slots, and eight are declared here for that reason.
using ReportFn = int(void* subject, const char* text, int one, unsigned kind,
                     unsigned first, unsigned second, void* found,
                     unsigned key);

}  // namespace

void OnlineRankingBoard::PublishPendingActionResult(Class_0089F044* self, int started) {
    if (started < 0) {
        void* const subject = self->field_10;
        void* const found = reinterpret_cast<void*>(::nfs::frontend::FindOrFallback(0x6cf6e689u));
        ::nfs::CodeAt<ReportFn>(0x00598970u)(
            subject, reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)), 1,
            0x417b2601u, 0x911ab364u, 0x911ab364u, found, 0x6cf6e689u);
        return;
    }

    if (started == 0) {
        OnlineRankingBoard::RefreshSelection(self, 0u);
        ::nfs::frontend::FEManager::Current()->allowControllerPromptsDuringSimulation = 1;
        return;
    }

    void* const subject = self->field_10;
    void* const found = reinterpret_cast<void*>(::nfs::frontend::FindOrFallback(0x12df9f4fu));
    At<int>(self, 0x26c) = ::nfs::CodeAt<ReportFn>(0x00598970u)(
        subject, reinterpret_cast<const char*>(NFS_AT(animatingFlagName)), 1, 0x1a294dadu,
        0x00ca4ce1u, 0x00ca4ce1u, found, 0x12df9f4fu);
}

// The two words belong to RemoveByHandler, but are already pending when
// the zero-argument lobby getter runs (560242..560253).
__attribute__((noipa, optimize("no-omit-frame-pointer")))
static void PublishResolvedAndRemovePrevious(Class_0089F044* board, void* resolved) {
    asm volatile(
        "pushl $1\n\tpushl %[callback]\n\t"
        "movl %%edi, 0x38(%%esi)\n\t"
        "call %P[get]\n\tmovl %%eax, %%ecx\n\tcall %P[remove]"
        : : "S"(board), "D"(resolved),
            [callback] "i"(&OnlineRankingBoard::CompletePendingAction),
            [get] "i"(&::nfs::net::LobbyCore::Global),
            [remove] "i"(&::nfs::net::RemoveByHandler_793170)
        : "eax", "ecx", "edx", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

void NFS_THISCALL OnlineRankingBoard::StartPendingAction(Class_0089F044* self) {
    void* const context = ::nfs::Named<ContextFn>(&::nfs::sweep13::GetSingleton_799f50)();

    void* const resolved = ::nfs::CodeAt<ResolveFn>(0x0078b800u)(
        At<void*>(self, 0x30), At<void*>(self, 0x34), At<void*>(self, 0x354));

    PublishResolvedAndRemovePrevious(self, resolved);

    const int started = ::nfs::CodeAt<StartFn>(0x007976f0u)(
        context, At<void*>(self,
            0x38), reinterpret_cast<void*>(&OnlineRankingBoard::CompletePendingAction),
        self);
    self->field_44 = started;

    PublishPendingActionResult(self, started);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00560220, nfs::frontend::OnlineRankingBoard::StartPendingAction);
NFS_DIAGNOSTIC_CODE(0x00560220, nfs::frontend::OnlineRankingBoard::StartPendingAction);
