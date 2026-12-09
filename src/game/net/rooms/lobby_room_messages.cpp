#include "game/net/rooms/request_storage.h"
#include "game/net/rooms/lobbychat.h"

#include <bit>
#include "core/hook.h"
#include "game/net/parameters/binary_parameter.h"
#include "game/net/parameters/escaped_parameter.h"
#include "game/net/parameters/parameter_text_editor.h"
#include "game/net/rooms/lobbycore.h"
#include "game/net/sessions/pending_request_list.h"
#include "game/string/string.h"
#include "game/thread/system_mutex.h"
#include "platform/threads.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {
namespace {
using Word = unsigned __attribute__((may_alias, aligned(1)));
using Half = unsigned short __attribute__((may_alias, aligned(1)));
const char* Text(unsigned address) { return reinterpret_cast<const char*>(address); }
int Signed(unsigned bits) { return std::bit_cast<int>(bits); }
void Enter() {
    thread::SystemMutex::Lock(reinterpret_cast<void*>(NFS_AT_INT(lobbyRequestMutex)));
    platform::InterlockedIncrement(reinterpret_cast<volatile long*>(NFS_AT_INT(lobbyRequestCounter)));
}
void Leave() {
    platform::InterlockedDecrement(reinterpret_cast<volatile long*>(NFS_AT_INT(lobbyRequestCounter)));
    thread::SystemMutex::Unlock(reinterpret_cast<void*>(NFS_AT_INT(lobbyRequestMutex)));
}
void ClearText(char* text, unsigned dwords) {
    *reinterpret_cast<volatile unsigned char*>(text) = 0;
    char* next = text + 1;
    for (unsigned index = 0; index != dwords; ++index, next += 4)
        *reinterpret_cast<volatile Word*>(next) = 0;
    *reinterpret_cast<volatile Half*>(next) = 0;
    *reinterpret_cast<volatile unsigned char*>(next + 2) = 0;
}
int Queue(char* text, unsigned first, unsigned second) {
    // Both payload words are already captured before the singleton callback.
    auto* const root = LobbyCore::Global();
    return PendingRequestList::AllocateAndLink(root, 0x6d657367u, text,
        reinterpret_cast<unsigned>(&::nfs::net::LobbyCore::CompletePendingRequest), nullptr, first, second, 0);
}
struct ClockFrame {
    char fields[0x30];
    char text[0x60];
};
static_assert(offsetof(ClockFrame, text) == 0x30);
static_assert(sizeof(ClockFrame) == 0x90);

int ChatIncoming(const volatile unsigned*, char*)
    __attribute__((noipa, force_align_arg_pointer));
int ChatIncoming(const volatile unsigned* arguments, char* text) {
    Enter();
    const char* const line = Text(arguments[0]);
    if (str::Length(line) == 0) {
        Leave();
        return -1;
    }
    ClearText(text, 0x7f);
    PutEscapedParameter(text, 0x200, Text(NFS_AT_INT(rdata_008B6E6C)), line);
    const unsigned recipient = arguments[1];
    if (recipient != 0) {
        PutEscapedParameter(text, 0x200, Text(NFS_AT_INT(rdata_0089E98C)), Text(recipient));
    } else {
        BinaryParameter::WriteFlagLetters(text, 0x200, Text(NFS_AT_INT(rdata_008B6E64)), 0x80);
    }
    const unsigned second = arguments[3];
    const unsigned first = arguments[2];
    const int answer = Queue(text, first, second);
    Leave();
    return answer;
}
int ClockIncoming(const volatile unsigned*, ClockFrame*)
    __attribute__((noipa, force_align_arg_pointer));
int ClockIncoming(const volatile unsigned* arguments, ClockFrame* frame) {
    Enter();
    ClearText(frame->fields, 0xb);
    const unsigned remaining = arguments[0];
    ParameterTextEditor::PutInteger(frame->fields, 0x30,
        Text(NFS_AT_INT(rdata_008B6D00)), Signed(remaining));
    const unsigned char stopped = *reinterpret_cast<const volatile unsigned char*>(arguments + 1);
    ParameterTextEditor::PutInteger(frame->fields, 0x30,
        Text(NFS_AT_INT(rdata_008B6E7C)), stopped != 0 ? 1 : 0);
    const unsigned grace = arguments[2];
    ParameterTextEditor::PutInteger(frame->fields, 0x30,
        Text(NFS_AT_INT(rdata_008B6E74)), Signed(grace));
    ClearText(frame->text, 0x17);
    PutEscapedParameter(frame->text, 0x60, Text(NFS_AT_INT(rdata_008B6E6C)), frame->fields);
    BinaryParameter::WriteFlagLetters(frame->text, 0x60,
        Text(NFS_AT_INT(rdata_008B6E64)), 0x1000a0);
    const int answer = Queue(frame->text, 0, 0);
    Leave();
    return answer;
}
int NumberedIncoming(const volatile unsigned*, char*)
    __attribute__((noipa, force_align_arg_pointer));
int NumberedIncoming(const volatile unsigned* arguments, char* text) {
    const char* const recipient = Text(arguments[0]);
    if (recipient == nullptr || *reinterpret_cast<const volatile unsigned char*>(recipient) == 0)
        return -20;
    const int kind = Signed(arguments[2]);
    if (kind < 0 || kind > 5) return -20;
    unsigned attributes = 0x10020u;
    if (kind == 0) attributes = 0x10010020u;
    else if (kind == 1) attributes = 0x20010020u;
    else if (kind == 2) attributes = 0x40010020u;
    else if (kind == 3) attributes = 0x10060u;
    else if (kind == 4) attributes = 0x4010020u;
    ClearText(text, 0x1f);
    const unsigned value = arguments[1];
    ParameterTextEditor::PutInteger(text, 0x80, Text(NFS_AT_INT(rdata_008B6E6C)), Signed(value));
    PutEscapedParameter(text, 0x80, Text(NFS_AT_INT(rdata_0089E98C)), recipient);
    BinaryParameter::WriteFlagLetters(text, 0x80, Text(NFS_AT_INT(rdata_008B6E64)), Signed(attributes));
    return Queue(text, 0, 0);
}
}  // namespace

int LobbyChat::SendChatLine(LobbyChat*, const char* line, const char* recipient,
                            unsigned first, unsigned second) {
    volatile unsigned arguments[]{reinterpret_cast<unsigned>(line),
        reinterpret_cast<unsigned>(recipient), first, second};
    alignas(8) char text[0x200];
    return ChatIncoming(arguments, text);
}
int NFS_THISCALL LobbyChat::SendChatLineEntry(LobbyChat*, unsigned, unsigned, unsigned, unsigned) {
    asm volatile("push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
                 "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-8,%%esp\n\t"
                 "sub $0x200,%%esp\n\tmov %%esp,%%edx\n\tlea 8(%%ebp),%%eax\n\t"
                 "push %%edx\n\tpush %%eax\n\tcall %P[body]\n\t"
                 "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret $16"
        : : [body] "i"(&ChatIncoming) : "memory");
}
int LobbyChat::SendRaceClock(LobbyChat*, int remaining, unsigned stopped, int grace) {
    volatile unsigned arguments[]{static_cast<unsigned>(remaining), stopped, static_cast<unsigned>(grace)};
    ClockFrame frame;
    return ClockIncoming(arguments, &frame);
}
int NFS_THISCALL LobbyChat::SendRaceClockEntry(LobbyChat*, unsigned, unsigned, unsigned) {
    // Put saved EBP below native scratch: fields=E-0x90, text=E-0x60.
    asm volatile("sub $0x90,%%esp\n\t.cfi_adjust_cfa_offset 144\n\t"
                 "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-152\n\t"
                 "mov %%esp,%%ebp\n\t.cfi_def_cfa 5,152\n\t"
                 "lea 4(%%ebp),%%edx\n\tlea 0x98(%%ebp),%%eax\n\t"
                 "push %%edx\n\tpush %%eax\n\tcall %P[body]\n\t"
                 "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,148\n\t"
                 "add $0x90,%%esp\n\t.cfi_adjust_cfa_offset -144\n\tret $12"
        : : [body] "i"(&ClockIncoming) : "memory");
}
int LobbyChat::SendNumberedMessage(LobbyChat*, const char* recipient, int value, int kind) {
    volatile unsigned arguments[]{reinterpret_cast<unsigned>(recipient),
        static_cast<unsigned>(value), static_cast<unsigned>(kind)};
    alignas(8) char text[0x80];
    return NumberedIncoming(arguments, text);
}
int NFS_THISCALL LobbyChat::SendNumberedMessageEntry(LobbyChat*, unsigned, unsigned, unsigned) {
    asm volatile("push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
                 "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-8,%%esp\n\t"
                 "sub $0x80,%%esp\n\tmov %%esp,%%edx\n\tlea 8(%%ebp),%%eax\n\t"
                 "push %%edx\n\tpush %%eax\n\tcall %P[body]\n\t"
                 "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret $12"
        : : [body] "i"(&NumberedIncoming) : "memory");
}
}  // namespace nfs::net

NFS_BIND_CODE(0x007953e0, nfs::net::LobbyChat::SendChatLineEntry);
NFS_DIAGNOSTIC_CODE(0x007953e0, nfs::net::LobbyChat::SendChatLineEntry);
NFS_BIND_CODE(0x007954f0, nfs::net::LobbyChat::SendRaceClockEntry);
NFS_DIAGNOSTIC_CODE(0x007954f0, nfs::net::LobbyChat::SendRaceClockEntry);
NFS_BIND_CODE(0x00795770, nfs::net::LobbyChat::SendNumberedMessageEntry);
NFS_DIAGNOSTIC_CODE(0x00795770, nfs::net::LobbyChat::SendNumberedMessageEntry);
