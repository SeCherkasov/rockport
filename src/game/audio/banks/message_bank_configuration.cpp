#include "game/audio/banks/message_bank_callback_storage.h"
#include "game/audio/banks/message_bank_runtime.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"
#include <cstddef>

namespace nfs::audio {
namespace {
typedef unsigned AliasWord __attribute__((may_alias));
bool IsInitialized() {
    return *reinterpret_cast<volatile AliasWord*>(NFS_AT(bss_009C2C0C)) == 0x01789a34u;
}
} // namespace

// 832D92: IMUL keeps its low DWORD before each signed, truncating division.
int MessageBankRuntime::ScaleSetting(int first, int second, int mode) {
    const unsigned productBits = static_cast<unsigned>(first) * static_cast<unsigned>(second);
    const int eighth = __builtin_bit_cast(int, productBits) / 8;
    if (mode == 1) return eighth / 10;
    if (mode == 2) {
        const unsigned doubledBits = static_cast<unsigned>(eighth) + static_cast<unsigned>(eighth);
        return __builtin_bit_cast(int, doubledBits) / 7;
    }
    return eighth;
}

__attribute__((noipa, force_align_arg_pointer)) unsigned
MessageBankRuntime::ConfigureDeliveryIncoming(volatile Word* input, unsigned incomingEax) {
    if (!IsInitialized()) return incomingEax;
    const unsigned callback0 = input[0];
    MessageDelivery().reply = callback0;
    // The original second incoming word is read after the first publication.
    const unsigned notify = input[1];
    MessageDelivery().notify = reinterpret_cast<MessageRecordNotification*>(notify);
    return notify;
}
__attribute__((noipa, force_align_arg_pointer)) unsigned
MessageBankRuntime::SetDeliveryCallback2Incoming(volatile Word* input, unsigned incomingEax) {
    if (!IsInitialized()) return incomingEax;
    const unsigned callback = input[0];
    MessageDelivery().filter = callback;
    return callback;
}
__attribute__((noipa, force_align_arg_pointer)) unsigned
MessageBankRuntime::SetDeliveryCallback3Incoming(volatile Word* input, unsigned incomingEax) {
    if (!IsInitialized()) return incomingEax;
    const unsigned callback = input[0];
    MessageDelivery().refill = callback;
    return callback;
}

// Borrow original stack words; the void entry retains native EAX on a
// refused gate and the last published pointer bits otherwise. ECX/EDX survive.
__attribute__((naked, noipa)) void MessageBankRuntime::ConfigureDelivery(void*, void*) {
    asm volatile("push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 2, -8\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 1, -12\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "lea 16(%%esp), %%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %c0\n\t"
                 "add $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
                 "pop %%ecx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 1\n\t"
                 "pop %%edx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 2\n\tret"
                 : : "i"(&MessageBankRuntime::ConfigureDeliveryIncoming));
}

// Borrow original stack words; the void entry retains native EAX on a
// refused gate and the last published pointer bits otherwise. ECX/EDX survive.
__attribute__((naked, noipa)) void MessageBankRuntime::SetDeliveryCallback2(void*) {
    asm volatile("push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 2, -8\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 1, -12\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "lea 16(%%esp), %%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %c0\n\t"
                 "add $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
                 "pop %%ecx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 1\n\t"
                 "pop %%edx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 2\n\tret"
                 : : "i"(&MessageBankRuntime::SetDeliveryCallback2Incoming));
}

// Borrow original stack words; the void entry retains native EAX on a
// refused gate and the last published pointer bits otherwise. ECX/EDX survive.
__attribute__((naked, noipa)) void MessageBankRuntime::SetDeliveryCallback3(void*) {
    asm volatile("push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 2, -8\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 1, -12\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "lea 16(%%esp), %%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %c0\n\t"
                 "add $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
                 "pop %%ecx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 1\n\t"
                 "pop %%edx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 2\n\tret"
                 : : "i"(&MessageBankRuntime::SetDeliveryCallback3Incoming));
}
} // namespace nfs::audio
NFS_BIND_CODE(0x00832d92, nfs::audio::MessageBankRuntime::ScaleSetting);
NFS_DIAGNOSTIC_CODE(0x00832d92, nfs::audio::MessageBankRuntime::ScaleSetting);
NFS_BIND_CODE(0x00832db8, nfs::audio::MessageBankRuntime::ConfigureDelivery);
NFS_DIAGNOSTIC_CODE(0x00832db8, nfs::audio::MessageBankRuntime::ConfigureDelivery);
NFS_BIND_CODE(0x00832df3, nfs::audio::MessageBankRuntime::SetDeliveryCallback3);
NFS_DIAGNOSTIC_CODE(0x00832df3, nfs::audio::MessageBankRuntime::SetDeliveryCallback3);
NFS_BIND_CODE(0x00832e09, nfs::audio::MessageBankRuntime::SetDeliveryCallback2);
NFS_DIAGNOSTIC_CODE(0x00832e09, nfs::audio::MessageBankRuntime::SetDeliveryCallback2);
