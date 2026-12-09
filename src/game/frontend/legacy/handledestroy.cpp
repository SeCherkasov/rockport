#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/base_screen.h"
#include "core/original_data/location.h"
#include "game/frontend/original_data/objects.h"
#include "game/memory/scalar_deleting_storage.h"
#include "game/frontend/screens/owned_dialog_session.h"
#include "game/frontend/screens/screen_stack.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/screens/online_race_menu.h"

extern "C" bool OnlineRaceDispatch(nfs::frontend::OnlineRaceMenu*,
                                   volatile nfs::frontend::OnlineRaceMessage*)
    __asm__("nfs_online_race_dispatch");

namespace nfs::sweep18 {
// Native 53CE88..53CEAE reuses the caller cells and tail-enters PushScreen.
// Keep only that physical boundary here; lookup and policy live in the owner.
__attribute__((naked)) void NFS_THISCALL Handle_53ce20(void*, unsigned, unsigned,
                                                     unsigned, unsigned) {
    asm volatile(
        "pushl %ebp\n\t"
        "movl %esp, %ebp\n\t"
        "andl $-16, %esp\n\t"
        "subl $16, %esp\n\t"
        "movl %ecx, (%esp)\n\t"
        "leal 8(%ebp), %eax\n\t"
        "movl %eax, 4(%esp)\n\t"
        "call nfs_online_race_dispatch\n\t"
        "movl %ebp, %esp\n\t"
        "popl %ebp\n\t"
        "testb %al, %al\n\t"
        "jnz 1f\n\t"
        "ret $16\n\t"
        "1: movl $0, 16(%esp)\n\t"
        "movl $0, 12(%esp)\n\t"
        "movl $0, 8(%esp)\n\t"
        "movl $" NFS_ASM_AT(rdata_0089B044, +0x0, 0x0089b044) ", 4(%esp)\n\t" // 0x89B044
        "movl " NFS_ASM_AT(publishedFrontendController, +0x0, 0x0091cadc) ", %ecx\n\t" // 0x91CADC
        "jmp " "nfs_screen_stack_switch" "\n\t"); // 0x525940
}
}  // namespace nfs::sweep18

namespace nfs::shape34 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// Shape 1. 0x0056C6E0 -- cdecl, one argument, `ret` with no operand.
using ReleaseFn = void(void*);
// 0x0052C450 and 0x00572360 -- thiscall, nothing but this, both `ret`.
using MemberDtorFn = void NFS_THISCALL(void*);

constexpr unsigned kMemberDtor = 0x0052c450u;

}  // namespace

// ---------------------------------------------------------------------------
// Shape 1.
// ---------------------------------------------------------------------------

template <auto Vtable, unsigned Member>
void NFS_THISCALL DestroyHeldThenBase(void* self) {
    At<unsigned>(self, 0x00) = Vtable.Address();

    void* const held = At<void*>(self, 0x2c);
    if (held != nullptr) {
        ::nfs::frontend::OwnedDialogSession::Dismiss(held);
        At<void*>(self, 0x2c) = nullptr;
    }

    CodeAt<MemberDtorFn>(kMemberDtor)(
        static_cast<unsigned char*>(self) + Member);
    reinterpret_cast<::nfs::frontend::BaseScreen*>(self)->Destroy();
}
void NFS_THISCALL Destroy_540c50(void* self) {
    DestroyHeldThenBase<NFS_COPY_LOCATION(rdata_0089E2AC, 0xc), 0x44u>(self);
}

}  // namespace nfs::shape34

NFS_BIND_CODE(0x0053ce20, nfs::sweep18::Handle_53ce20);
NFS_DIAGNOSTIC_CODE(0x0053ce20, nfs::sweep18::Handle_53ce20);
NFS_BIND_CODE(0x00540c50, nfs::shape34::Destroy_540c50);
NFS_DIAGNOSTIC_CODE(0x00540c50, nfs::shape34::Destroy_540c50);
NFS_BIND_CODE(0x0054d460,
            nfs::memory::DeleteOwnedStorage<0x0054d460,
                &nfs::shape34::Destroy_540c50>);
NFS_DIAGNOSTIC_CODE(0x0054d460,
            nfs::memory::DeleteOwnedStorage<0x0054d460,
                &nfs::shape34::Destroy_540c50>);
