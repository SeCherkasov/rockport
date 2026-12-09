#include "game/audio/banks/message_bank_record_binding.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"

namespace nfs::audio {
// The native leaf modifies only AX, preserving incoming EAX's high half.
// Keep its WORD increment/sign correction/fresh read without a stack frame.
__attribute__((naked, noipa)) unsigned short MessageBankRecordBinding::NextTicket() {
    asm volatile("incw %c[slot]\n\tjns 1f\n\tmovw $1,%c[slot]\n"
        "1:\tmovw %c[slot],%%ax\n\tret"
        : : [slot] "i"(NFS_AT_INT(bss_009C29E0)) : "memory", "cc");
}
} // namespace nfs::audio
NFS_BIND_CODE(0x00830f27, nfs::audio::MessageBankRecordBinding::NextTicket);
NFS_DIAGNOSTIC_CODE(0x00830f27, nfs::audio::MessageBankRecordBinding::NextTicket);
NFS_BIND_CODE(0x0083104c, nfs::audio::MessageBankRecordBinding::Attach);
NFS_DIAGNOSTIC_CODE(0x0083104c, nfs::audio::MessageBankRecordBinding::Attach);
NFS_BIND_CODE(0x00831109, nfs::audio::MessageBankRecordBinding::Detach);
NFS_DIAGNOSTIC_CODE(0x00831109, nfs::audio::MessageBankRecordBinding::Detach);
