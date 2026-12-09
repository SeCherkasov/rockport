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
const char* Text(unsigned address) { return reinterpret_cast<const char*>(address); }
thread::SystemMutex* Guard() {
    return reinterpret_cast<thread::SystemMutex*>(NFS_AT_INT(lobbyRequestMutex));
}
long* Counter() { return reinterpret_cast<long*>(NFS_AT_INT(lobbyRequestCounter)); }
void LeaveProgressGuard() {
    platform::InterlockedDecrement(Counter());
    Guard()->Unlock();
}

// Native split clear: byte,31 unaligned DWORDs,word,byte. NAME's outgoing
// arguments become pending before the final word/byte stores,795F29..795F3B.
__attribute__((naked, noipa)) void WriteRoomName(char*, const char*) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "pushl %%edi\n\t.cfi_offset 7,-12\n\t"
        "andl $-16,%%esp\n\tmovl 8(%%ebp),%%edi\n\t"
        "movb $0,(%%edi)\n\tincl %%edi\n\txorl %%eax,%%eax\n\tmovl $31,%%ecx\n\trep stosl\n\t"
        "pushl 12(%%ebp)\n\tpushl %[name]\n\tstosw\n\t"
        "pushl $128\n\tpushl 8(%%ebp)\n\tstosb\n\tcall %P[write]\n\t"
        "movl -4(%%ebp),%%edi\n\t.cfi_restore 7\n\tmovl %%ebp,%%esp\n\t"
        "popl %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [name] "i"(NFS_AT_INT(nameFieldToken)), [write] "i"(&PutEscapedParameter));
}

// All seven request values are pending during Global, just as795F8B..795FA7.
__attribute__((naked, noipa)) int QueueProgress(char*, unsigned, unsigned, unsigned) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tandl $-16,%%esp\n\tsubl $4,%%esp\n\t"
        "pushl $0\n\tpushl 16(%%ebp)\n\tpushl 12(%%ebp)\n\tpushl $0\n\t"
        "pushl 20(%%ebp)\n\tpushl 8(%%ebp)\n\tpushl $0x67736574\n\t"
        "call %P[root]\n\tmovl %%eax,%%ecx\n\tcall %P[queue]\n\t"
        "movl %%ebp,%%esp\n\tpopl %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [root] "i"(&LobbyCore::Global), [queue] "i"(&PendingRequestList::AllocateAndLink));
}

int ClearProgressIncoming(RosterOwnerPrefix*, const volatile unsigned*, char*)
    __attribute__((noipa, force_align_arg_pointer));
int ClearProgressIncoming(RosterOwnerPrefix* self, const volatile unsigned* arguments, char* text) {
    Guard()->Lock();
    platform::InterlockedIncrement(Counter());
    if (ReadWord(&self->member_08.field_00) == ~0u) {
        LeaveProgressGuard();
        return -1;
    }
    void* const settings = reinterpret_cast<void*>(ReadWord(
        reinterpret_cast<void*>(NFS_AT_INT(bss_0091CF90))));
    const char* const identity = frontend::SelectedIdentityStorage(
        reinterpret_cast<unsigned char*>(settings) + 0x134);
    if (str::Compare(&self->member_08.field_38, identity) != 0 ||
        (ReadWord(&self->member_08.field_164) & 0x1000u) == 0) {
        LeaveProgressGuard();
        return -1;
    }

    const char* const name = reinterpret_cast<const char*>(&self->member_08) + 4;
    WriteRoomName(text, name);
    const unsigned system = ReadWord(&self->member_08.field_164) & ~0x1000u;
    ParameterTextEditor::PutInteger(text, 128, Text(NFS_AT_INT(rdata_008B6E9C)),
        SessionSignedWord(system));
    const unsigned user = ReadWord(self, 0x27c) & ~0x08000000u;
    ParameterTextEditor::PutInteger(text, 128, Text(NFS_AT_INT(rdata_008B6E90)),
        SessionSignedWord(user));
    const unsigned second = arguments[1];
    const unsigned first = arguments[0];
    const int reply = QueueProgress(text, first, second, reinterpret_cast<unsigned>(&::nfs::net::LobbyCore::CompletePendingRequest));
    LeaveProgressGuard();
    return reply;
}

int RaiseProgressIncoming(RosterOwnerPrefix*, const volatile unsigned*, char*)
    __attribute__((noipa, force_align_arg_pointer));
int RaiseProgressIncoming(RosterOwnerPrefix* self, const volatile unsigned* arguments, char* text) {
    constexpr unsigned systemBit = 0x1000;
    constexpr unsigned userBit = 0x08000000;
    // RosterRecordPrefix starts at owner+8. Its players start at record+0x214,
    // with OPFLAG at player+0x60 and a stride of 0x8C.
    constexpr unsigned firstPlayerFlags = 0x27c;
    constexpr unsigned playerStride = 0x8c;

    Guard()->Lock();
    platform::InterlockedIncrement(Counter());
    if (ReadWord(&self->member_08.field_00) == ~0u) {
        LeaveProgressGuard();
        return -1;
    }
    void* const settings = reinterpret_cast<void*>(ReadWord(
        reinterpret_cast<void*>(NFS_AT_INT(bss_0091CF90))));
    const char* const identity = frontend::SelectedIdentityStorage(
        reinterpret_cast<unsigned char*>(settings) + 0x134);
    if (str::Compare(&self->member_08.field_38, identity) != 0 ||
        (ReadWord(&self->member_08.field_164) & systemBit) != 0) {
        LeaveProgressGuard();
        return -1;
    }

    const int count = SessionSignedWord(ReadWord(&self->member_08.field_20c));
    bool otherMemberFlagged = false;
    unsigned offset = firstPlayerFlags + playerStride;
    for (int index = 1; index < count; ++index, offset += playerStride) {
        if ((ReadWord(self, offset) & userBit) != 0) {
            otherMemberFlagged = true;
            break;
        }
    }
    if (!otherMemberFlagged) {
        LeaveProgressGuard();
        return -1;
    }

    const char* const name = reinterpret_cast<const char*>(&self->member_08) + 4;
    WriteRoomName(text, name);
    const unsigned system = ReadWord(&self->member_08.field_164) | systemBit;
    ParameterTextEditor::PutInteger(text, 128, Text(NFS_AT_INT(rdata_008B6E9C)),
        SessionSignedWord(system));
    const unsigned user = ReadWord(self, firstPlayerFlags) | userBit;
    ParameterTextEditor::PutInteger(text, 128, Text(NFS_AT_INT(rdata_008B6E90)),
        SessionSignedWord(user));
    const unsigned second = arguments[1];
    const unsigned first = arguments[0];
    const int reply = QueueProgress(text, first, second,
        reinterpret_cast<unsigned>(&LobbyCore::CompletePendingRequest));
    LeaveProgressGuard();
    return reply;
}
}

int RosterOwnerPrefix::RequestClearRaceProgress(RosterOwnerPrefix* self,
                                               unsigned first, unsigned second) {
    volatile unsigned arguments[]{first, second};
    alignas(8) char text[0x80];
    return ClearProgressIncoming(self, arguments, text);
}
int NFS_THISCALL RosterOwnerPrefix::RequestClearRaceProgressEntry(
    RosterOwnerPrefix*, unsigned, unsigned) {
    // Preserve native A=align8(E-4), text=A-80, actualS4/S8 and savedEBP E-4.
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tandl $-8,%%esp\n\tsubl $128,%%esp\n\t"
        "movl %%esp,%%edx\n\tleal 8(%%ebp),%%eax\n\tandl $-16,%%esp\n\tsubl $4,%%esp\n\t"
        "pushl %%edx\n\tpushl %%eax\n\tpushl %%ecx\n\tcall %P[body]\n\t"
        "movl %%ebp,%%esp\n\tpopl %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret $8"
        : : [body] "i"(&ClearProgressIncoming) : "memory", "cc");
}

int NFS_THISCALL RosterOwnerPrefix::RequestRaiseRaceProgress(
    RosterOwnerPrefix*, unsigned, unsigned) {
    // A=align8(E-4). Text=A-128 and the saved ESI/EDI are at A-132/A-136.
    // The CFI expressions locate each saved register from aligned EBP.
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tandl $-8,%%esp\n\t"
        "subl $128,%%esp\n\tpushl %%esi\n\tmovl %%ecx,%%esi\n\t"
        ".cfi_escape 0x10,6,9,0x75,0,0x09,0xf8,0x1a,0x0b,0x7c,0xff,0x22\n\t"
        "pushl %%edi\n\t"
        ".cfi_escape 0x10,7,9,0x75,0,0x09,0xf8,0x1a,0x0b,0x78,0xff,0x22\n\t"
        "leal 8(%%esp),%%edx\n\tleal 8(%%ebp),%%eax\n\t"
        "andl $-16,%%esp\n\tsubl $4,%%esp\n\t"
        "pushl %%edx\n\tpushl %%eax\n\tpushl %%esi\n\tcall %P[body]\n\t"
        "leal -136(%%ebp),%%esp\n\tandl $-8,%%esp\n\t"
        "popl %%edi\n\t.cfi_restore 7\n\tpopl %%esi\n\t.cfi_restore 6\n\t"
        "movl %%ebp,%%esp\n\tpopl %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret $8"
        : : [body] "i"(&RaiseProgressIncoming) : "memory", "cc");
}
}
NFS_BIND_CODE(0x00795eb0, nfs::net::RosterOwnerPrefix::RequestClearRaceProgressEntry);
NFS_DIAGNOSTIC_CODE(0x00795eb0, nfs::net::RosterOwnerPrefix::RequestClearRaceProgressEntry);
NFS_BIND_CODE(0x00795d50, nfs::net::RosterOwnerPrefix::RequestRaiseRaceProgress);
NFS_DIAGNOSTIC_CODE(0x00795d50, nfs::net::RosterOwnerPrefix::RequestRaiseRaceProgress);
