#include "game/frontend/online/uionlinelogin.h"

#include "core/hook.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {
void NFS_THISCALL Stop_78c680(void*);
void NFS_THISCALL Configure_794b30(void*);
}
namespace nfs::frontend {
void* SingletonAt9b4c08();
bool RaiseInGameDialog_549460(unsigned);
void NFS_THISCALL Push_56e300(void*, void*);
void* PostLocalisedText_598a60(void*, void*, void*, void*, void*, unsigned, ...);

namespace {
struct __attribute__((may_alias)) ConnectionRegistry {
    unsigned char unk_00[0x21c];
    unsigned char connected;
};
static_assert(offsetof(ConnectionRegistry, connected) == 0x21c);

volatile ConnectionRegistry* Registry() {
    return *reinterpret_cast<ConnectionRegistry* volatile*>(NFS_AT(bss_0091CF90));
}

// The providers remain void. Only their physical EAX is transported through
// these exact thiscall tails; no semantic reply is assigned to either one.
__attribute__((naked, noipa)) unsigned NFS_THISCALL ConfigureReply(void*) {
    asm volatile("jmp %c[target]" : : [target] "i"(&net::Configure_794b30) : "memory");
}
__attribute__((naked, noipa)) unsigned NFS_THISCALL PushReply(void*, void*) {
    asm volatile("jmp %c[target]" : : [target] "i"(&Push_56e300) : "memory");
}
}

unsigned UIOnlineLogin::PublishStoppedConnection(unsigned reason) {
    RaiseInGameDialog_549460(reason);
    // The dialog can replace the registry. Native fetches this receiver only
    // after the dialog has returned, and forwards Push's complete EAX.
    void* const settings = reinterpret_cast<void*>(
        reinterpret_cast<unsigned>(Registry()) + 0x134u);
    return PushReply(settings, reinterpret_cast<void*>(1u));
}

unsigned UIOnlineLogin::FinishConnection() {
    net::Stop_78c680(SingletonAt9b4c08());
    return PublishStoppedConnection(0u);
}

unsigned UIOnlineLogin::ProcessCancellation(const volatile unsigned* mode) {
    net::Stop_78c680(SingletonAt9b4c08());
    // 54AEFC reads the actual incoming home after both providers have run.
    const unsigned reason = *mode == 1u ? 0xccc6b264u : 0u;
    return PublishStoppedConnection(reason);
}

unsigned UIOnlineLogin::ProcessConnectionReply(volatile unsigned* incoming) {
    const unsigned code = incoming[0];
    volatile ConnectionRegistry* const registry = Registry();
    if (code == 2u) {
        registry->connected = 1;
        const unsigned reply = ConfigureReply(SingletonAt9b4c08());
        // 512C75 reloads the callback's original second cell after Configure.
        auto* const target = reinterpret_cast<volatile UIOnlineLogin*>(incoming[1]);
        target->field_2c = 2u;
        return reply;
    }
    if (registry->connected != 0) return FinishConnection();
    auto* const target = reinterpret_cast<const volatile unsigned*>(incoming[1]);
    void* const package = reinterpret_cast<void*>(target[0x10 / 4]);
    return reinterpret_cast<unsigned>(PostLocalisedText_598a60(
        package, reinterpret_cast<void*>(NFS_AT(sharedZeroSentinel)),
        reinterpret_cast<void*>(1u), reinterpret_cast<void*>(0x417b2601u),
        reinterpret_cast<void*>(0x2c0e485au), 0x13138f54u));
}

unsigned UIOnlineLogin::ConnectionReply(unsigned, UIOnlineLogin*) {
    asm volatile(
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[target]\n\t"
        "addl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [target] "i"(&UIOnlineLogin::ProcessConnectionReply) : "memory");
}
unsigned UIOnlineLogin::CancelConnection(unsigned) {
    asm volatile(
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[target]\n\t"
        "addl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [target] "i"(&UIOnlineLogin::ProcessCancellation) : "memory");
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x00512c20, nfs::frontend::UIOnlineLogin::ConnectionReply);
NFS_DIAGNOSTIC_CODE(0x00512c20, nfs::frontend::UIOnlineLogin::ConnectionReply);
NFS_BIND_CODE(0x0054aef0, nfs::frontend::UIOnlineLogin::CancelConnection);
NFS_DIAGNOSTIC_CODE(0x0054aef0, nfs::frontend::UIOnlineLogin::CancelConnection);
NFS_BIND_CODE(0x0054af30, nfs::frontend::UIOnlineLogin::FinishConnection);
NFS_DIAGNOSTIC_CODE(0x0054af30, nfs::frontend::UIOnlineLogin::FinishConnection);
