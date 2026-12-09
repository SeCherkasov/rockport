#include "game/lua/bindings/gameplay_activity_requests.h"
#include "core/hook.h"

namespace nfs::lua {
// Only transport the original argument address. Allocation, null handling and
// event construction remain in the ordinary C++ owner stage.
#define NFS_BORROW_ACTIVITY_REQUEST(method, eventKind) \
void __attribute__((naked, noipa)) GameplayActivityRequests::method(unsigned) { \
    asm volatile("pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t" \
        ".cfi_offset 5,-8\n\tmovl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t" \
        "andl $-16,%%esp\n\tsubl $8,%%esp\n\t" \
        "pushl %[kind]\n\tleal 8(%%ebp),%%eax\n\tpushl %%eax\n\tcall %P[body]\n\t" \
        "movl %%ebp,%%esp\n\tpopl %%ebp\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret" \
        : : [body] "i"(&GameplayActivityRequests::CreateIncoming), \
            [kind] "i"(static_cast<unsigned>(EventKind::eventKind)) : "memory"); \
}
NFS_BORROW_ACTIVITY_REQUEST(EnterTrigger, EnterTrigger)
NFS_BORROW_ACTIVITY_REQUEST(ExitTrigger, ExitTrigger)
NFS_BORROW_ACTIVITY_REQUEST(ReloadWorld, ReloadWorld)
#undef NFS_BORROW_ACTIVITY_REQUEST
} // namespace nfs::lua

NFS_BIND_CODE(0x00604f80, nfs::lua::GameplayActivityRequests::EnterTrigger);
NFS_DIAGNOSTIC_CODE(0x00604f80, nfs::lua::GameplayActivityRequests::EnterTrigger);
NFS_BIND_CODE(0x00604fd0, nfs::lua::GameplayActivityRequests::ExitTrigger);
NFS_DIAGNOSTIC_CODE(0x00604fd0, nfs::lua::GameplayActivityRequests::ExitTrigger);
NFS_BIND_CODE(0x006050f0, nfs::lua::GameplayActivityRequests::Pause);
NFS_DIAGNOSTIC_CODE(0x006050f0, nfs::lua::GameplayActivityRequests::Pause);
NFS_BIND_CODE(0x00605250, nfs::lua::GameplayActivityRequests::ReturnToCarLot);
NFS_DIAGNOSTIC_CODE(0x00605250, nfs::lua::GameplayActivityRequests::ReturnToCarLot);
NFS_BIND_CODE(0x006052b0, nfs::lua::GameplayActivityRequests::ReturnToSafeHouse);
NFS_DIAGNOSTIC_CODE(0x006052b0, nfs::lua::GameplayActivityRequests::ReturnToSafeHouse);
NFS_BIND_CODE(0x00605500, nfs::lua::GameplayActivityRequests::Fade);
NFS_DIAGNOSTIC_CODE(0x00605500, nfs::lua::GameplayActivityRequests::Fade);
NFS_BIND_CODE(0x006057e0, nfs::lua::GameplayActivityRequests::ReloadWorld);
NFS_DIAGNOSTIC_CODE(0x006057e0, nfs::lua::GameplayActivityRequests::ReloadWorld);
