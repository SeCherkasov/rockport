#include "core/original_data/shared/angular_and_sample_constants.h"
#include "core/original_data/shared/text_tokens.h"
#include "game/net/rooms/request_storage.h"
#include "game/frontend/online/lobbygamesessions.h"
#include "game/net/rooms/lobbycore.h"
#include "game/net/sessions/pending_request_list.h"
#include "game/net/parameters/binary_parameter.h"
#include "game/net/parameters/escaped_parameter.h"
#include "game/net/parameters/parameter_text_editor.h"
#include "game/thread/system_mutex.h"
#include "platform/threads.h"
#include "core/fill.h"
#include "core/hook.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <bit>

namespace nfs::math { unsigned RandomBelow(unsigned); }
namespace nfs::net { void NFS_STDCALL SyncFlags_78bf10(unsigned*); }
namespace nfs::str { int Format(char*, const char*, ...); }
namespace nfs::sweep49 { void* Take_844a50(void*, int, void*, void*); }

namespace nfs::frontend {
namespace {
struct __attribute__((may_alias)) QueuedRoomRequest {
    void* next;
    unsigned unk04;
    unsigned tag;
    unsigned char unk0c[0x14];
    int identifier;
};
static_assert(offsetof(QueuedRoomRequest, tag) == 8);
static_assert(offsetof(QueuedRoomRequest, identifier) == 0x20);
const char* Text(unsigned address) { return reinterpret_cast<const char*>(address); }
int QueuedIdentifier(unsigned tag) {
    auto* const core = net::LobbyCore::Global();
    auto& state = *static_cast<volatile net::LobbyCore*>(core);
    auto* const cached = static_cast<volatile QueuedRoomRequest*>(state.field_40);
    if (cached != nullptr && cached->tag == tag) return cached->identifier;
    const void* const sentinel = &core->links_30;
    auto* node = static_cast<volatile QueuedRoomRequest*>(state.links_30.next);
    while (node != sentinel) {
        if (node->tag == tag) return node->identifier;
        node = static_cast<volatile QueuedRoomRequest*>(node->next);
    }
    return -1;
}
}

// Borrow the three actual public homes; the name is read twice, while the
// callback/context words stay untouched until the final request packet.
int NFS_THISCALL LobbyGameSessions::SendRoomCreate(
    LobbyGameSessions*, const char*, void*, void*) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "andl $-16,%%esp\n\tsubl $8,%%esp\n\tleal 8(%%ebp),%%eax\n\t"
        "pushl %%eax\n\tpushl %%ecx\n\tcall %P[operation]\n\t"
        "movl %%ebp,%%esp\n\t.cfi_def_cfa_register 4\n\t"
        "popl %%ebp\n\t.cfi_def_cfa_offset 4\n\t.cfi_restore 5\n\tret $12"
        : : [operation] "i"(&SendRoomCreateIncoming) : "eax", "ecx", "edx", "cc", "memory");
}

// S4 is reread and remains pending while RandomBelow runs. The three-argument
// helper only owns alignment padding; both provider calls see aligned ESP.
void LobbyGameSessions::FormatGeneratedRoomName(char*, const volatile unsigned*, unsigned) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "andl $-16,%%esp\n\tsubl $12,%%esp\n\t"
        "movl 12(%%ebp),%%eax\n\tpushl (%%eax)\n\t"
        "subl $12,%%esp\n\tpushl $99\n\tcall %P[random]\n\taddl $16,%%esp\n\t"
        "pushl %%eax\n\tpushl 16(%%ebp)\n\t"
        "pushl $" NFS_ASM_AT(rdata_008B7118, +0x0, 0x008b7118) "\n\tpushl 8(%%ebp)\n\tcall %P[format]\n\t"
        "movl %%ebp,%%esp\n\t.cfi_def_cfa_register 4\n\t"
        "popl %%ebp\n\t.cfi_def_cfa_offset 4\n\t.cfi_restore 5\n\tret"
        : : [random] "i"(&math::RandomBelow), [format] "i"(&str::Format)
        : "eax", "ecx", "edx", "cc", "memory");
}

// The context/function/slot packet precedes Global; temporary alignment
// padding is removed before the returned session becomes its fourth word.
void* LobbyGameSessions::TakeCreationChannel(LobbyGameSessions*) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tandl $-16,%%esp\n\t"
        "pushl 8(%%ebp)\n\tpushl $" NFS_ASM_CODE(7913744) "\n\tpushl $24\n\t"
        "subl $4,%%esp\n\tcall %P[global]\n\taddl $4,%%esp\n\t"
        "pushl 56(%%eax)\n\tcall %P[take]\n\t"
        "movl %%ebp,%%esp\n\t.cfi_def_cfa_register 4\n\t"
        "popl %%ebp\n\t.cfi_def_cfa_offset 4\n\t.cfi_restore 5\n\tret"
        : : [global] "i"(&net::LobbyCore::Global), [take] "i"(&sweep49::Take_844a50)
        : "eax", "ecx", "edx", "cc", "memory");
}

int LobbyGameSessions::SubmitRoomCreate(
    LobbyGameSessions*, char*, const volatile unsigned*) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "andl $-16,%%esp\n\tsubl $4,%%esp\n\t"
        "movl 16(%%ebp),%%eax\n\tmovl 8(%%eax),%%ecx\n\tmovl 4(%%eax),%%edx\n\t"
        "pushl $0\n\tpushl %%ecx\n\tpushl %%edx\n\tpushl 8(%%ebp)\n\t"
        "pushl $" NFS_ASM_CODE(7987136) "\n\tpushl 12(%%ebp)\n\tpushl $0x75637265\n\t"
        "call %P[global]\n\tmovl %%eax,%%ecx\n\tcall %P[submit]\n\t"
        "movl %%ebp,%%esp\n\t.cfi_def_cfa_register 4\n\t"
        "popl %%ebp\n\t.cfi_def_cfa_offset 4\n\t.cfi_restore 5\n\tret"
        : : [global] "i"(&net::LobbyCore::Global), [submit] "i"(&net::PendingRequestList::AllocateAndLink)
        : "eax", "ecx", "edx", "cc", "memory");
}

int LobbyGameSessions::SendRoomCreateIncoming(
    LobbyGameSessions* self, const volatile unsigned* arguments) {
    void* const section = reinterpret_cast<void*>(NFS_AT(lobbyRequestMutex));
    auto* const counter = reinterpret_cast<volatile long*>(NFS_AT(lobbyRequestCounter));
    thread::SystemMutex::Lock(section);
    platform::InterlockedIncrement(counter);
    const auto* const initialName = reinterpret_cast<const volatile char*>(arguments[0]);
    auto& state = *static_cast<volatile LobbyGameSessions*>(self);
    state.field_100 = -1;
    state.field_104 = -1;
    state.field_108 = -1;
    state.field_10c = 0;
    state.field_10d = 0;
    if (initialName == nullptr || *initialName == 0 || state.field_1c != 0xffffffffu ||
        QueuedIdentifier(0x756a6f69u) != -1 || QueuedIdentifier(0x75637265u) != -1) {
        platform::InterlockedDecrement(counter);
        thread::SystemMutex::Unlock(section);
        return -1;
    }

    alignas(8) char generated[0x44];
    ZeroWordsBlock(generated, sizeof generated / 4);
    auto& serial = *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009B9D10));
    const unsigned heldSerial = serial;
    serial = heldSerial + 1u;
    FormatGeneratedRoomName(generated, arguments, heldSerial);

    alignas(8) char text[0x400];
    ZeroWordsBlock(text, sizeof text / 4);
    reinterpret_cast<volatile char*>(generated)[0x20] = 0;
    net::PutEscapedParameter(text, sizeof text, Text(NFS_AT(nameFieldToken)), generated);
    const unsigned partySize = *reinterpret_cast<const volatile unsigned char*>(NFS_AT(lobbySharedLimits));
    net::ParameterTextEditor::PutInteger(text, sizeof text, Text(NFS_AT(sizeFieldToken)), partySize);
    net::ParameterTextEditor::PutInteger(text, sizeof text, Text(NFS_AT(rdata_008B6F04)), 0);
    net::ParameterTextEditor::PutInteger(text, sizeof text, Text(NFS_AT(rdata_008B7110)), 0);
    net::BinaryParameter::WriteFlagLetters(text, sizeof text, Text(NFS_AT(rdata_008B6E9C)), 0x400800);
    unsigned flags = 0;
    net::SyncFlags_78bf10(&flags);
    net::BinaryParameter::WriteFlagLetters(text, sizeof text, Text(NFS_AT(rdata_008B6F9C)), std::bit_cast<int>(flags));

    alignas(8) char params[0x44];
    ZeroWordsBlock(params, sizeof params / 4);
    net::LobbyCore::FormatPresence(self, params, 0x40);
    net::PutEscapedParameter(text, sizeof text, Text(NFS_AT(rdata_008B6FA8)), params);
    if (state.field_10 == nullptr)
        state.field_10 = TakeCreationChannel(self);
    const int answer = SubmitRoomCreate(self, text, arguments);
    platform::InterlockedDecrement(counter);
    thread::SystemMutex::Unlock(section);
    return answer;
}
}

NFS_BIND_CODE(0x0079eb70, nfs::frontend::LobbyGameSessions::SendRoomCreate);
NFS_DIAGNOSTIC_CODE(0x0079eb70, nfs::frontend::LobbyGameSessions::SendRoomCreate);
