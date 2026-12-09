#include "game/message/events/online_race_over_message.h"
#include "core/hook.h"

namespace nfs::message {
unsigned* MNotifyOnlineRaceOver__GetKind(unsigned*);

OnlineRaceOverMessage* OnlineRaceOverMessage::ConstructBorrowed(
    OnlineRaceOverMessage* self, volatile unsigned* identifier,
    const volatile unsigned* argument) {
    MNotifyOnlineRaceOver__GetKind(const_cast<unsigned*>(identifier));
    const unsigned id = *identifier;
    const unsigned char kind = *reinterpret_cast<const volatile unsigned char*>(argument);
    self->identifier = id;
    self->unk_04 = 0;
    self->unk_0c = 0;
    self->bytes = 0x14;
    self->kind = kind;
    return self;
}

OnlineRaceOverMessage* OnlineRaceOverMessage::Initialize(unsigned char kind) {
    volatile unsigned identifier;
    const volatile unsigned argument = kind;
    return ConstructBorrowed(this, &identifier, &argument);
}

// Identifier storage remains native E-4 and kind remains true original S4.
OnlineRaceOverMessage* NFS_THISCALL OnlineRaceOverMessage::ConstructEntry(
    OnlineRaceOverMessage*, unsigned) {
    asm volatile(
        "pushl %%ecx\n\t.cfi_def_cfa_offset 8\n\t"
        "pushl %%esi\n\t.cfi_def_cfa_offset 12\n\t.cfi_offset 6,-12\n\t"
        "movl %%ecx,%%esi\n\tpushl %%ebp\n\t.cfi_def_cfa_offset 16\n\t.cfi_offset 5,-16\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "leal 16(%%ebp),%%edx\n\tleal 8(%%ebp),%%eax\n\t"
        "andl $-16,%%esp\n\tsubl $4,%%esp\n\tpushl %%edx\n\tpushl %%eax\n\tpushl %%esi\n\tcall %P[body]\n\t"
        "movl %%ebp,%%esp\n\t.cfi_def_cfa 4,16\n\tpopl %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa_offset 12\n\t"
        "popl %%esi\n\t.cfi_restore 6\n\t.cfi_def_cfa_offset 8\n\tpopl %%ecx\n\t.cfi_def_cfa_offset 4\n\tret $4"
        : : [body] "i"(&OnlineRaceOverMessage::ConstructBorrowed) : "memory", "cc");
}
} // namespace nfs::message

NFS_BIND_CODE(0x00734d30, nfs::message::OnlineRaceOverMessage::ConstructEntry);
NFS_DIAGNOSTIC_CODE(0x00734d30, nfs::message::OnlineRaceOverMessage::ConstructEntry);
