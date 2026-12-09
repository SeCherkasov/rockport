#include "game/message/observers/observer_list.h"

#include "core/hook.h"

namespace nfs::message {

// 0x00629DF0–0x0062A1F0: sixty-five identical cdecl entries. The target
// sees both EAX and S4 as the event, and ECX as the subscription. The final
// pop consumes the inner argument and leaves ECX holding the event.
__attribute__((naked)) void Subscription::InvokeSingleWordDelegate(
    void* /*event*/, void* /*subscription*/) {
    __asm__ volatile(
        "mov 0x4(%%esp), %%eax\n\t"
        "mov 0x8(%%esp), %%ecx\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call *(%%ecx)\n\t"
        "pop %%ecx\n\t.cfi_adjust_cfa_offset -4\n\t"
        "ret" ::: "memory");
}

// The child consumes the pushed event. It sees EAX as the subscription
// and ECX as the bound object; the bridge leaves the child's EAX intact.
__attribute__((naked)) void Subscription::InvokeBoundDelegate(
    void* /*event*/, void* /*subscription*/) {
    __asm__ volatile(
        "mov 0x4(%%esp), %%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "mov 0xc(%%esp), %%eax\n\t"
        "mov 0x4(%%eax), %%ecx\n\t"
        "call *(%%eax)\n\t.cfi_adjust_cfa_offset -4\n\t"
        "ret" ::: "memory");
}

// Same child packet, with a byte adjustment to the bound object. Keep
// the base load before the adjustment read and the addition in a 32-bit register.
__attribute__((naked)) void Subscription::InvokeAdjustedDelegate(
    void* /*event*/, void* /*subscription*/) {
    __asm__ volatile(
        "mov 0x4(%%esp), %%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "mov 0xc(%%esp), %%eax\n\t"
        "mov 0x8(%%eax), %%ecx\n\t"
        "add 0x4(%%eax), %%ecx\n\t"
        "call *(%%eax)\n\t.cfi_adjust_cfa_offset -4\n\t"
        "ret" ::: "memory");
}

}  // namespace nfs::message

NFS_BIND_CODE(0x00629df0, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x00629df0, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_BIND_CODE(0x00629e00, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x00629e00, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_BIND_CODE(0x00629e10, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x00629e10, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_BIND_CODE(0x00629e20, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x00629e20, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_BIND_CODE(0x00629e30, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x00629e30, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_BIND_CODE(0x00629e40, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x00629e40, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_BIND_CODE(0x00629e50, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x00629e50, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_BIND_CODE(0x00629e60, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x00629e60, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_BIND_CODE(0x00629e70, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x00629e70, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_BIND_CODE(0x00629e80, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x00629e80, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_BIND_CODE(0x00629e90, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x00629e90, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_BIND_CODE(0x00629ea0, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x00629ea0, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_BIND_CODE(0x00629eb0, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x00629eb0, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_BIND_CODE(0x00629ec0, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x00629ec0, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_BIND_CODE(0x00629ed0, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x00629ed0, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_BIND_CODE(0x00629ee0, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x00629ee0, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_BIND_CODE(0x00629ef0, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x00629ef0, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_BIND_CODE(0x00629f00, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x00629f00, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_BIND_CODE(0x00629f10, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x00629f10, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_BIND_CODE(0x00629f20, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x00629f20, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_BIND_CODE(0x00629f30, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x00629f30, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_BIND_CODE(0x00629f40, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x00629f40, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_BIND_CODE(0x00629f50, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x00629f50, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_BIND_CODE(0x00629f60, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x00629f60, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_BIND_CODE(0x00629f70, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x00629f70, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_BIND_CODE(0x00629f80, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x00629f80, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_BIND_CODE(0x00629f90, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x00629f90, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_BIND_CODE(0x00629fa0, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x00629fa0, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_BIND_CODE(0x00629fb0, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x00629fb0, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_BIND_CODE(0x00629fc0, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x00629fc0, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_BIND_CODE(0x00629fd0, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x00629fd0, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_BIND_CODE(0x00629fe0, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x00629fe0, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_BIND_CODE(0x00629ff0, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x00629ff0, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_BIND_CODE(0x0062a000, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x0062a000, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_BIND_CODE(0x0062a010, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x0062a010, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_BIND_CODE(0x0062a020, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x0062a020, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_BIND_CODE(0x0062a030, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x0062a030, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_BIND_CODE(0x0062a040, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x0062a040, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_BIND_CODE(0x0062a050, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x0062a050, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_BIND_CODE(0x0062a060, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x0062a060, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_BIND_CODE(0x0062a070, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x0062a070, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_BIND_CODE(0x0062a080, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x0062a080, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_BIND_CODE(0x0062a090, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x0062a090, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_BIND_CODE(0x0062a0a0, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x0062a0a0, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_BIND_CODE(0x0062a0b0, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x0062a0b0, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_BIND_CODE(0x0062a0c0, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x0062a0c0, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_BIND_CODE(0x0062a0d0, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x0062a0d0, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_BIND_CODE(0x0062a0e0, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x0062a0e0, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_BIND_CODE(0x0062a0f0, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x0062a0f0, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_BIND_CODE(0x0062a100, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x0062a100, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_BIND_CODE(0x0062a110, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x0062a110, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_BIND_CODE(0x0062a120, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x0062a120, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_BIND_CODE(0x0062a130, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x0062a130, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_BIND_CODE(0x0062a140, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x0062a140, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_BIND_CODE(0x0062a150, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x0062a150, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_BIND_CODE(0x0062a160, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x0062a160, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_BIND_CODE(0x0062a170, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x0062a170, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_BIND_CODE(0x0062a180, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x0062a180, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_BIND_CODE(0x0062a190, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x0062a190, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_BIND_CODE(0x0062a1a0, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x0062a1a0, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_BIND_CODE(0x0062a1b0, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x0062a1b0, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_BIND_CODE(0x0062a1c0, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x0062a1c0, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_BIND_CODE(0x0062a1d0, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x0062a1d0, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_BIND_CODE(0x0062a1e0, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x0062a1e0, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_BIND_CODE(0x0062a1f0, nfs::message::Subscription::InvokeSingleWordDelegate);
NFS_DIAGNOSTIC_CODE(0x0062a1f0, nfs::message::Subscription::InvokeSingleWordDelegate);

NFS_BIND_CODE(0x0040ebe0, nfs::message::Subscription::InvokeAdjustedDelegate);
NFS_DIAGNOSTIC_CODE(0x0040ebe0, nfs::message::Subscription::InvokeAdjustedDelegate);
NFS_BIND_CODE(0x0040ec00, nfs::message::Subscription::InvokeAdjustedDelegate);
NFS_DIAGNOSTIC_CODE(0x0040ec00, nfs::message::Subscription::InvokeAdjustedDelegate);
NFS_BIND_CODE(0x0040ec20, nfs::message::Subscription::InvokeAdjustedDelegate);
NFS_DIAGNOSTIC_CODE(0x0040ec20, nfs::message::Subscription::InvokeAdjustedDelegate);
NFS_BIND_CODE(0x0040ec40, nfs::message::Subscription::InvokeAdjustedDelegate);
NFS_DIAGNOSTIC_CODE(0x0040ec40, nfs::message::Subscription::InvokeAdjustedDelegate);
NFS_BIND_CODE(0x0040ec60, nfs::message::Subscription::InvokeAdjustedDelegate);
NFS_DIAGNOSTIC_CODE(0x0040ec60, nfs::message::Subscription::InvokeAdjustedDelegate);
NFS_BIND_CODE(0x0040ec80, nfs::message::Subscription::InvokeAdjustedDelegate);
NFS_DIAGNOSTIC_CODE(0x0040ec80, nfs::message::Subscription::InvokeAdjustedDelegate);
NFS_BIND_CODE(0x00448c40, nfs::message::Subscription::InvokeAdjustedDelegate);
NFS_DIAGNOSTIC_CODE(0x00448c40, nfs::message::Subscription::InvokeAdjustedDelegate);
NFS_BIND_CODE(0x0046fbf0, nfs::message::Subscription::InvokeAdjustedDelegate);
NFS_DIAGNOSTIC_CODE(0x0046fbf0, nfs::message::Subscription::InvokeAdjustedDelegate);
NFS_BIND_CODE(0x004b7d50, nfs::message::Subscription::InvokeBoundDelegate);
NFS_DIAGNOSTIC_CODE(0x004b7d50, nfs::message::Subscription::InvokeBoundDelegate);
NFS_BIND_CODE(0x004b7d60, nfs::message::Subscription::InvokeBoundDelegate);
NFS_DIAGNOSTIC_CODE(0x004b7d60, nfs::message::Subscription::InvokeBoundDelegate);
NFS_BIND_CODE(0x004b7d70, nfs::message::Subscription::InvokeBoundDelegate);
NFS_DIAGNOSTIC_CODE(0x004b7d70, nfs::message::Subscription::InvokeBoundDelegate);
NFS_BIND_CODE(0x004b7d80, nfs::message::Subscription::InvokeBoundDelegate);
NFS_DIAGNOSTIC_CODE(0x004b7d80, nfs::message::Subscription::InvokeBoundDelegate);
NFS_BIND_CODE(0x004e4b80, nfs::message::Subscription::InvokeBoundDelegate);
NFS_DIAGNOSTIC_CODE(0x004e4b80, nfs::message::Subscription::InvokeBoundDelegate);
NFS_BIND_CODE(0x004e4b90, nfs::message::Subscription::InvokeBoundDelegate);
NFS_DIAGNOSTIC_CODE(0x004e4b90, nfs::message::Subscription::InvokeBoundDelegate);
NFS_BIND_CODE(0x004e4ba0, nfs::message::Subscription::InvokeBoundDelegate);
NFS_DIAGNOSTIC_CODE(0x004e4ba0, nfs::message::Subscription::InvokeBoundDelegate);
NFS_BIND_CODE(0x004e4bb0, nfs::message::Subscription::InvokeBoundDelegate);
NFS_DIAGNOSTIC_CODE(0x004e4bb0, nfs::message::Subscription::InvokeBoundDelegate);
NFS_BIND_CODE(0x004e4bc0, nfs::message::Subscription::InvokeBoundDelegate);
NFS_DIAGNOSTIC_CODE(0x004e4bc0, nfs::message::Subscription::InvokeBoundDelegate);
NFS_BIND_CODE(0x004e4bd0, nfs::message::Subscription::InvokeBoundDelegate);
NFS_DIAGNOSTIC_CODE(0x004e4bd0, nfs::message::Subscription::InvokeBoundDelegate);
NFS_BIND_CODE(0x006ebda0, nfs::message::Subscription::InvokeAdjustedDelegate);
NFS_DIAGNOSTIC_CODE(0x006ebda0, nfs::message::Subscription::InvokeAdjustedDelegate);
NFS_BIND_CODE(0x00703660, nfs::message::Subscription::InvokeBoundDelegate);
NFS_DIAGNOSTIC_CODE(0x00703660, nfs::message::Subscription::InvokeBoundDelegate);
NFS_BIND_CODE(0x00703670, nfs::message::Subscription::InvokeBoundDelegate);
NFS_DIAGNOSTIC_CODE(0x00703670, nfs::message::Subscription::InvokeBoundDelegate);
NFS_BIND_CODE(0x00703680, nfs::message::Subscription::InvokeBoundDelegate);
NFS_DIAGNOSTIC_CODE(0x00703680, nfs::message::Subscription::InvokeBoundDelegate);
NFS_BIND_CODE(0x00703690, nfs::message::Subscription::InvokeBoundDelegate);
NFS_DIAGNOSTIC_CODE(0x00703690, nfs::message::Subscription::InvokeBoundDelegate);
NFS_BIND_CODE(0x007036a0, nfs::message::Subscription::InvokeBoundDelegate);
NFS_DIAGNOSTIC_CODE(0x007036a0, nfs::message::Subscription::InvokeBoundDelegate);
NFS_BIND_CODE(0x007036b0, nfs::message::Subscription::InvokeBoundDelegate);
NFS_DIAGNOSTIC_CODE(0x007036b0, nfs::message::Subscription::InvokeBoundDelegate);
NFS_BIND_CODE(0x007036c0, nfs::message::Subscription::InvokeBoundDelegate);
NFS_DIAGNOSTIC_CODE(0x007036c0, nfs::message::Subscription::InvokeBoundDelegate);
NFS_BIND_CODE(0x007036d0, nfs::message::Subscription::InvokeBoundDelegate);
NFS_DIAGNOSTIC_CODE(0x007036d0, nfs::message::Subscription::InvokeBoundDelegate);
NFS_BIND_CODE(0x007036e0, nfs::message::Subscription::InvokeAdjustedDelegate);
NFS_DIAGNOSTIC_CODE(0x007036e0, nfs::message::Subscription::InvokeAdjustedDelegate);
NFS_BIND_CODE(0x00703700, nfs::message::Subscription::InvokeAdjustedDelegate);
NFS_DIAGNOSTIC_CODE(0x00703700, nfs::message::Subscription::InvokeAdjustedDelegate);
NFS_BIND_CODE(0x00703720, nfs::message::Subscription::InvokeAdjustedDelegate);
NFS_DIAGNOSTIC_CODE(0x00703720, nfs::message::Subscription::InvokeAdjustedDelegate);
NFS_BIND_CODE(0x00703740, nfs::message::Subscription::InvokeAdjustedDelegate);
NFS_DIAGNOSTIC_CODE(0x00703740, nfs::message::Subscription::InvokeAdjustedDelegate);
NFS_BIND_CODE(0x00703760, nfs::message::Subscription::InvokeAdjustedDelegate);
NFS_DIAGNOSTIC_CODE(0x00703760, nfs::message::Subscription::InvokeAdjustedDelegate);
