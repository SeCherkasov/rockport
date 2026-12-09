#include "core/original_data/shared/text_tokens.h"
#include "game/net/rooms/request_storage.h"
#include "game/net/sessions/sessionrecords.h"
#include "game/net/rooms/lobbycore.h"
#include "game/net/sessions/pending_request_list.h"
#include "game/net/parameters/escaped_parameter.h"
#include "game/net/parameters/parameter_text_editor.h"
#include "game/frontend/online/selected_identity_storage.h"
#include "game/thread/system_mutex.h"
#include "platform/threads.h"
#include "core/hook.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str { int Compare(const char*, const char*); }
namespace nfs::net {
namespace {
using Word = unsigned __attribute__((may_alias, aligned(1)));
unsigned ReadWord(const void* base, unsigned offset = 0) {
    return *reinterpret_cast<const volatile Word*>(reinterpret_cast<unsigned>(base) + offset);
}
thread::SystemMutex* Guard() {
    return reinterpret_cast<thread::SystemMutex*>(NFS_AT_INT(lobbyRequestMutex));
}
long* Counter() { return reinterpret_cast<long*>(NFS_AT_INT(lobbyRequestCounter)); }
void LeaveMinimumSizeGuard() {
    platform::InterlockedDecrement(Counter());
    Guard()->Unlock();
}

// A successful check deliberately leaves the lock held for text publication.
// The original has no exception cleanup around either phase.
bool BeginMinimumSize(RosterOwnerPrefix*) __attribute__((noipa, force_align_arg_pointer));
bool BeginMinimumSize(RosterOwnerPrefix* self) {
    Guard()->Lock();
    platform::InterlockedIncrement(Counter());
    if (ReadWord(&self->member_08.field_00) == ~0u) {
        LeaveMinimumSizeGuard();
        return false;
    }
    void* const profile = reinterpret_cast<void*>(ReadWord(
        reinterpret_cast<void*>(NFS_AT_INT(bss_0091CF90))));
    const char* const identity = frontend::SelectedIdentityStorage(
        static_cast<unsigned char*>(profile) + 0x134);
    if (str::Compare(&self->member_08.field_38, identity) != 0) {
        LeaveMinimumSizeGuard();
        return false;
    }
    return true;
}

// Native byte +15 unaligned DWORDs +word +byte clear. The final two stores
// follow NAME's pending words, preserving callback-visible packet ordering.
__attribute__((naked, noipa)) void WriteMinimumSizeRoomName(char*, const char*) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "pushl %%edi\n\t.cfi_offset 7,-12\n\tandl $-16,%%esp\n\t"
        "movl 8(%%ebp),%%edi\n\tmovb $0,(%%edi)\n\tincl %%edi\n\t"
        "xorl %%eax,%%eax\n\tmovl $15,%%ecx\n\trep stosl\n\t"
        "pushl 12(%%ebp)\n\tpushl %[name]\n\tstosw\n\t"
        "pushl $64\n\tpushl 8(%%ebp)\n\tstosb\n\tcall %P[write]\n\t"
        "movl -4(%%ebp),%%edi\n\t.cfi_restore 7\n\tmovl %%ebp,%%esp\n\t"
        "popl %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [name] "i"(NFS_AT_INT(nameFieldToken)), [write] "i"(&PutEscapedParameter));
}

// All seven request words precede Global, including the two late actual words.
__attribute__((naked, noipa)) int QueueMinimumSize(char*, unsigned, unsigned, unsigned) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tandl $-16,%%esp\n\tsubl $4,%%esp\n\t"
        "pushl $0\n\tpushl 16(%%ebp)\n\tpushl 12(%%ebp)\n\tpushl $0\n\t"
        "pushl 20(%%ebp)\n\tpushl 8(%%ebp)\n\tpushl $0x67736574\n\t"
        "call %P[root]\n\tmovl %%eax,%%ecx\n\tcall %P[queue]\n\t"
        "movl %%ebp,%%esp\n\tpopl %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [root] "i"(&LobbyCore::Global), [queue] "i"(&PendingRequestList::AllocateAndLink));
}

int PublishMinimumSize(RosterOwnerPrefix*, const volatile unsigned*, char*)
    __attribute__((noipa, force_align_arg_pointer));
int PublishMinimumSize(RosterOwnerPrefix* self, const volatile unsigned* arguments, char* text) {
    WriteMinimumSizeRoomName(text, reinterpret_cast<const char*>(&self->member_08) + 4);
    // NAME's formatter may change the selected profile or its minimum-size byte.
    const auto* const profile = reinterpret_cast<const unsigned char*>(ReadWord(
        reinterpret_cast<void*>(NFS_AT_INT(bss_0091CF90))));
    const unsigned minimum = *reinterpret_cast<const volatile unsigned char*>(profile + 0x138);
    ParameterTextEditor::PutInteger(text, 64,
        reinterpret_cast<const char*>(NFS_AT_INT(rdata_008B6E88)), static_cast<int>(minimum));
    const unsigned second = arguments[1];
    const unsigned first = arguments[0];
    const int reply = QueueMinimumSize(text, first, second, reinterpret_cast<unsigned>(&::nfs::net::LobbyCore::CompletePendingRequest));
    LeaveMinimumSizeGuard();
    return reply;
}
}

int RosterOwnerPrefix::RequestMinimumSize(RosterOwnerPrefix* self, unsigned first, unsigned second) {
    if (!BeginMinimumSize(self)) return -1;
    volatile unsigned arguments[]{first, second};
    alignas(4) char text[64];
    return PublishMinimumSize(self, arguments, text);
}

int NFS_THISCALL RosterOwnerPrefix::RequestMinimumSizeEntry(RosterOwnerPrefix*, unsigned, unsigned) {
    // Native text E-64, saved ESI E-68; saved EDI E-72 is created only after
    // the ownership gate. Temporary EBP saves stay below these physical homes.
    asm volatile(
        "subl $64,%%esp\n\t.cfi_adjust_cfa_offset 64\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-72\n\tmovl %%ecx,%%esi\n\t"
        "subl $4,%%esp\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-80\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tandl $-16,%%esp\n\tsubl $12,%%esp\n\t"
        "pushl %%esi\n\tcall %P[begin]\n\tmovl %%ebp,%%esp\n\t.cfi_def_cfa_register 4\n\t"
        "popl %%ebp\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 5\n\t"
        "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\ttestb %%al,%%al\n\tjnz 1f\n\t"
        ".cfi_remember_state\n\tmovl $-1,%%eax\n\tpopl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\t"
        "addl $64,%%esp\n\t.cfi_adjust_cfa_offset -64\n\tret $8\n\t"
        "1:\n\t.cfi_restore_state\n\tpushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-76\n\t"
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-80\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tleal 12(%%ebp),%%edx\n\tleal 80(%%ebp),%%eax\n\t"
        "andl $-16,%%esp\n\tsubl $4,%%esp\n\tpushl %%edx\n\tpushl %%eax\n\tpushl %%esi\n\tcall %P[publish]\n\t"
        "movl %%ebp,%%esp\n\t.cfi_def_cfa_register 4\n\tpopl %%ebp\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 5\n\t"
        "popl %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 7\n\tpopl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\t"
        "addl $64,%%esp\n\t.cfi_adjust_cfa_offset -64\n\tret $8"
        : : [begin] "i"(&BeginMinimumSize), [publish] "i"(&PublishMinimumSize) : "memory", "cc");
}
}

NFS_BIND_CODE(0x00795c50, nfs::net::RosterOwnerPrefix::RequestMinimumSizeEntry);
NFS_DIAGNOSTIC_CODE(0x00795c50, nfs::net::RosterOwnerPrefix::RequestMinimumSizeEntry);
