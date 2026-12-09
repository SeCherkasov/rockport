#include "game/sim/cinematic_storage.h"
#include "game/ai/pursuit/pursuit_disable_gate.h"
#include "game/ai/pursuit/aicopmanager.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"
#include "game/ai/original_data/objects.h"

namespace nfs::ai {
namespace {
using Word = unsigned __attribute__((may_alias));
unsigned Read(unsigned address) {
    return *reinterpret_cast<const volatile Word*>(address);
}
unsigned Byte(unsigned address) {
    return *reinterpret_cast<const volatile unsigned char*>(address);
}
unsigned BooleanByte(unsigned residue, bool set) {
    return (residue & 0xffffff00u) | unsigned(set);
}
// The virtual methods promise AL; their complete physical EAX is retained
// because each native query replaces only AL before returning.
using Query = unsigned NFS_THISCALL(void*);
unsigned QueryAt(unsigned object, unsigned slot) {
    const unsigned table = Read(object);
    auto* const method = reinterpret_cast<Query*>(Read(table + slot));
    return method(reinterpret_cast<void*>(object));
}
} // namespace

unsigned AICopManager::QueryPlayerPursuit(AICopManager* manager) {
    const unsigned owner = reinterpret_cast<unsigned>(manager);
    unsigned reply = Read(owner + 0x128u);
    unsigned node = Read(reply);
    if (node == reply) return BooleanByte(reply, false);
    for (;;) {
        const unsigned pursuit = Read(node + 8u);
        reply = QueryAt(pursuit, 0x8cu);
        if (static_cast<unsigned char>(reply) != 0) return BooleanByte(reply, true);
        // Callbacks may relink both the current node and the manager sentinel.
        node = Read(node);
        const unsigned head = Read(owner + 0x128u);
        if (node == head) return BooleanByte(reply, false);
    }
}

unsigned AICopManager::CheckPursuitStart(AICopManager* manager,
    const volatile unsigned* arguments, unsigned incoming) {
    const unsigned owner = reinterpret_cast<unsigned>(manager);
    const unsigned enabled = Byte(owner + 0xb4u);
    const unsigned requested = *reinterpret_cast<const volatile unsigned char*>(arguments);
    if (enabled != 0 && requested == 0) return BooleanByte(incoming, false);

    unsigned short status;
    // The FCOMP status replaces AX, including AH; the original incoming EAX
    // high half survives this gate. This also preserves the unordered branch.
    asm volatile("flds %[countdown]\n\tfcomps %[zero]\n\tfnstsw %%ax"
        : "=a"(status)
        : [countdown] "m"(*reinterpret_cast<const volatile float*>(owner + 0xacu)),
          [zero] "m"(*reinterpret_cast<const volatile float*>(NFS_AT(sharedFloatZero)))
        : "st", "cc", "memory");
    unsigned reply = (incoming & 0xffff0000u) | status;
    if ((status & 0x4100u) == 0) return BooleanByte(reply, false);
    reply = Read(::nfs::ai::PursuitDisabledWordAddress());
    if (reply != 0) return BooleanByte(reply, false);
    const unsigned gate = Read(::nfs::sim::CinematicDirectorAddress());
    if (gate == 0) return BooleanByte(reply, true);
    if (requested == 0) return BooleanByte(reply, false);
    reply = QueryAt(gate, 0x64u);
    return BooleanByte(reply, static_cast<unsigned char>(reply) != 0);
}

unsigned long long AICopManager::ReadForcePursuitMessage(AICopManager* manager,
    const volatile unsigned* arguments) {
    const unsigned record = arguments[0];
    const unsigned value = Read(record + 0x10u);
    // The native payload read precedes the table read. Consume it across a
    // compiler memory barrier so scheduling cannot reverse these two loads.
    asm volatile("" : : "r"(value) : "memory");
    const unsigned table = Read(reinterpret_cast<unsigned>(manager) + 0x54u);
    return static_cast<unsigned long long>(table) |
           (static_cast<unsigned long long>(value) << 32);
}

unsigned NFS_THISCALL AICopManager::PlayerPursuitActiveEntry(void*) {
    asm volatile(
        "subl $84, %%ecx\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "leal 4(%%esp), %%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : [body] "i"(&QueryPlayerPursuit));
}

unsigned NFS_THISCALL AICopManager::CanStartPursuitEntry(void*, unsigned) {
    asm volatile(
        "leal 4(%%esp), %%edx\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "subl $84, %%ecx\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "leal 12(%%esp), %%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
        "ret $4\n\t"
        : : [body] "i"(&CheckPursuitStart));
}

void NFS_THISCALL AICopManager::ForcePursuitMessage(AICopManager*, const void*) {
    asm volatile(
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "leal 8(%%esp), %%edx\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "leal 8(%%esp), %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "popl %%ecx\n\t.cfi_adjust_cfa_offset -4\n\t"
        "addl $84, %%ecx\n\t"
        // Preserve the real public argument and native EAX/EDX at the virtual
        // tail. The selected method performs the original single-word cleanup.
        "movl %%edx, 4(%%esp)\n\t"
        "jmp *52(%%eax)\n\t"
        : : [body] "i"(&ReadForcePursuitMessage));
}
} // namespace nfs::ai

NFS_BIND_CODE(0x00426d10, nfs::ai::AICopManager::PlayerPursuitActiveEntry);
NFS_DIAGNOSTIC_CODE(0x00426d10, nfs::ai::AICopManager::PlayerPursuitActiveEntry);
NFS_BIND_CODE(0x00410e20, nfs::ai::AICopManager::CanStartPursuitEntry);
NFS_DIAGNOSTIC_CODE(0x00410e20, nfs::ai::AICopManager::CanStartPursuitEntry);
NFS_BIND_CODE(0x00406320, nfs::ai::AICopManager::ForcePursuitMessage);
NFS_DIAGNOSTIC_CODE(0x00406320, nfs::ai::AICopManager::ForcePursuitMessage);
