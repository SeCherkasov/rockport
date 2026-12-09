#include "core/original_data/shared/text_tokens.h"
#include "game/net/rooms/request_storage.h"
#include "game/net/rooms/lobbycore.h"

#include "core/hook.h"
#include "game/net/parameters/escaped_parameter.h"
#include "game/net/parameters/parameter_text_editor.h"
#include "game/net/sessions/pending_request_list.h"
#include "game/thread/system_mutex.h"
#include "platform/threads.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {

struct __attribute__((may_alias)) RoomRequestDescription {
    char name[0x24];
    volatile unsigned char ignoreExistingDisabled;
    char password[0x17];
    volatile unsigned capacity;
    volatile int flags;
};
static_assert(offsetof(RoomRequestDescription, ignoreExistingDisabled) == 0x24);
static_assert(offsetof(RoomRequestDescription, password) == 0x25);
static_assert(offsetof(RoomRequestDescription, capacity) == 0x3c);
static_assert(offsetof(RoomRequestDescription, flags) == 0x40);

void AnswerProfile_7965e0(int, void*, char*);

namespace {

constexpr int kRoomTextCapacity = 0x80;
const char* Text(unsigned address) { return reinterpret_cast<const char*>(address); }

// The first parameter's name and key are pending when the last byte is cleared.
void __attribute__((naked, noipa)) WriteRoomName(char*, const char*) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "pushl %%edi\n\t.cfi_offset 7,-12\n\tandl $-16,%%esp\n\t"
        "movl 8(%%ebp),%%edi\n\tmovb $0,(%%edi)\n\tincl %%edi\n\t"
        "xorl %%eax,%%eax\n\tmovl $31,%%ecx\n\trep stosl\n\tstosw\n\t"
        "pushl 12(%%ebp)\n\tpushl %[key]\n\tstosb\n\t"
        "pushl $128\n\tpushl 8(%%ebp)\n\tcall %P[put]\n\t"
        "movl -4(%%ebp),%%edi\n\t.cfi_restore 7\n\tmovl %%ebp,%%esp\n\t"
        "popl %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [key] "i"(NFS_AT_INT(nameFieldToken)), [put] "i"(&PutEscapedParameter)
        : "memory", "cc");
}

// The queue's full packet is already on the stack during Global().
int __attribute__((naked, noipa)) QueueRoomRequest(char*, void*, unsigned, unsigned) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tandl $-16,%%esp\n\tsubl $4,%%esp\n\t"
        "pushl $0\n\tpushl 20(%%ebp)\n\tpushl 16(%%ebp)\n\tpushl 12(%%ebp)\n\t"
        "pushl $%P[reply]\n\tpushl 8(%%ebp)\n\tpushl $0x726f6f6d\n\t"
        "call %P[global]\n\tmovl %%eax,%%ecx\n\tcall %P[queue]\n\t"
        "movl %%ebp,%%esp\n\tpopl %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [reply] "i"(&AnswerProfile_7965e0), [global] "i"(&LobbyCore::Global),
            [queue] "i"(&PendingRequestList::AllocateAndLink)
        : "memory", "cc");
}

}  // namespace

int LobbyCore::PostRoomRequestIncoming(void* replyContext, const volatile unsigned* actual) {
    void* const guard = reinterpret_cast<void*>(NFS_AT(lobbyRequestMutex));
    auto* const counter = reinterpret_cast<volatile long*>(NFS_AT(lobbyRequestCounter));
    thread::SystemMutex::Lock(guard);
    platform::InterlockedIncrement(counter);

    const auto* const room = reinterpret_cast<const RoomRequestDescription*>(actual[0]);
    int reply = -1;
    if (*static_cast<const volatile char*>(room->name) != 0) {
        char text[kRoomTextCapacity];
        WriteRoomName(text, room->name);
        ParameterTextEditor::PutInteger(text, kRoomTextCapacity,
            Text(NFS_AT(rdata_008B6FC4)), room->ignoreExistingDisabled == 0);
        if (*static_cast<const volatile char*>(room->password) != 0)
            PutEscapedParameter(text, kRoomTextCapacity, Text(NFS_AT(rdata_008B6D24)), room->password);
        const unsigned capacity = room->capacity;
        if (capacity != 0)
            ParameterTextEditor::PutInteger(text, kRoomTextCapacity,
                Text(NFS_AT(rdata_008B6FB8, 8)), static_cast<int>(capacity));
        const int flags = room->flags;
        if (flags != 0)
            ParameterTextEditor::PutInteger(text, kRoomTextCapacity, Text(NFS_AT(rdata_008B6FB8)), flags);

        const unsigned second = actual[2];
        const unsigned first = actual[1];
        reply = QueueRoomRequest(text, replyContext, first, second);
    }
    platform::InterlockedDecrement(counter);
    thread::SystemMutex::Unlock(guard);
    return reply;
}

int NFS_THISCALL LobbyCore::PostRoomRequest(void*, const RoomRequestDescription*, unsigned, unsigned) {
    asm volatile(
        "lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $12"
        : : [body] "i"(&PostRoomRequestIncoming) : "memory");
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00798cb0, nfs::net::LobbyCore::PostRoomRequest);
NFS_DIAGNOSTIC_CODE(0x00798cb0, nfs::net::LobbyCore::PostRoomRequest);
