#include "core/original_data/shared/text_tokens.h"
#include "game/net/rooms/request_storage.h"
#include "game/net/platform/registryruntimeprefix.h"
#include "game/net/containers/filtered_list.h"
#include "game/net/parameters/escaped_parameter.h"
#include "game/net/parameters/parameter_text_editor.h"
#include "game/net/rooms/lobbycore.h"
#include "game/net/sessions/pending_request_list.h"
#include "game/net/sessions/session_channel_slots.h"
#include "game/thread/system_mutex.h"
#include "platform/threads.h"
#include "core/fill.h"
#include "core/hook.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <bit>

namespace nfs::stl { void NFS_THISCALL EraseSubtree_794ef0(void*, void*); }
namespace nfs::sweep49 { void* Take_844a50(void*, int, void*, void*); }

namespace nfs::net {
namespace {
// Borrowed fields only: no descriptor constructor or ownership is introduced.
struct __attribute__((may_alias)) SearchDescriptor {
    int wanted;
    int choice;
    int switchA;
    int switchB;
    int switchC;
    int switchD;
    char name[0x14];
    int level;
    unsigned char everything;
};
struct __attribute__((may_alias)) AnswerLinks { void* first; void* root; void* last; };
struct __attribute__((may_alias)) QueuedSearch {
    void* next;
    unsigned unk04;
    unsigned tag;
    unsigned char unk0c[0x14];
    int identifier;
};
static_assert(offsetof(SearchDescriptor, name) == 0x18);
static_assert(offsetof(SearchDescriptor, level) == 0x2c);
static_assert(offsetof(SearchDescriptor, everything) == 0x30);
static_assert(offsetof(QueuedSearch, tag) == 8);
static_assert(offsetof(QueuedSearch, identifier) == 0x20);
constexpr unsigned searchTag = 0x75736561u;

const char* Text(unsigned address) { return reinterpret_cast<const char*>(address); }
void TakeSwitch(int value, unsigned bit, unsigned& mask, unsigned& flags) {
    if (value != 2) {
        mask |= bit;
        if (value == 0) flags |= bit;
    }
}

int QueuedSearchIdentifier() {
    auto* const core = LobbyCore::Global();
    auto& state = *static_cast<volatile LobbyCore*>(core);
    auto* const cached = static_cast<volatile QueuedSearch*>(state.field_40);
    if (cached != nullptr && cached->tag == searchTag)
        return cached->identifier;
    const void* const sentinel = &core->links_30;
    auto* node = static_cast<volatile QueuedSearch*>(state.links_30.next);
    while (node != sentinel) {
        if (node->tag == searchTag) return node->identifier;
        node = static_cast<volatile QueuedSearch*>(node->next);
    }
    return -1;
}
}

// The original three argument homes remain live across locks/formatters and
// filter callbacks. Only this small ABI front borrows them; the algorithm is C++.
int NFS_THISCALL RegistryRuntimePrefix::SendRoomSearch(
    RegistryRuntimePrefix*, void*, void*, void*) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "andl $-16,%%esp\n\tsubl $8,%%esp\n\tleal 8(%%ebp),%%eax\n\t"
        "pushl %%eax\n\tpushl %%ecx\n\tcall %P[operation]\n\t"
        "movl %%ebp,%%esp\n\t.cfi_def_cfa_register 4\n\t"
        "popl %%ebp\n\t.cfi_def_cfa_offset 4\n\t.cfi_restore 5\n\tret $12"
        : : [operation] "i"(&SendRoomSearchIncoming) : "eax", "ecx", "edx", "cc", "memory");
}

// Native loads S12 then S8 and leaves all seven request words pending before
// the fresh Global getter. Both calls see an aligned ESP; EBP anchors the CFA.
int RegistryRuntimePrefix::SubmitRoomSearch(
    RegistryRuntimePrefix*, char*, const volatile unsigned*) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "andl $-16,%%esp\n\tsubl $4,%%esp\n\t"
        "movl 16(%%ebp),%%ecx\n\tmovl 8(%%ecx),%%edx\n\tmovl 4(%%ecx),%%eax\n\t"
        "pushl $0\n\tpushl %%edx\n\tpushl %%eax\n\tpushl 8(%%ebp)\n\t"
        "pushl $" NFS_ASM_CODE(7955472) "\n\tpushl 12(%%ebp)\n\tpushl $0x75736561\n\t"
        "call %P[global]\n\tmovl %%eax,%%ecx\n\tcall %P[submit]\n\t"
        "movl %%ebp,%%esp\n\t.cfi_def_cfa_register 4\n\t"
        "popl %%ebp\n\t.cfi_def_cfa_offset 4\n\t.cfi_restore 5\n\tret"
        : : [global] "i"(&LobbyCore::Global), [submit] "i"(&PendingRequestList::AllocateAndLink)
        : "eax", "ecx", "edx", "cc", "memory");
}

int RegistryRuntimePrefix::SendRoomSearchIncoming(
    RegistryRuntimePrefix* self, const volatile unsigned* arguments) {
    void* const section = reinterpret_cast<void*>(NFS_AT(lobbyRequestMutex));
    auto* const counter = reinterpret_cast<volatile long*>(NFS_AT(lobbyRequestCounter));
    thread::SystemMutex::Lock(section);
    platform::InterlockedIncrement(counter);
    if (QueuedSearchIdentifier() != -1) {
        platform::InterlockedDecrement(counter);
        thread::SystemMutex::Unlock(section);
        return -1;
    }

    alignas(8) char text[0x200];
    ZeroWordsBlock(text, 0x80);
    const auto* const descriptor = reinterpret_cast<const volatile SearchDescriptor*>(arguments[0]);
    const char* const name = const_cast<const char*>(descriptor->name);
    unsigned flags = 0;
    unsigned mask = 1;
    if (descriptor->name[0] != 0) {
        PutEscapedParameter(text, sizeof text, Text(NFS_AT(nameFieldToken)), name);
    } else {
        TakeSwitch(descriptor->switchB, 0x400u, mask, flags);
        TakeSwitch(descriptor->switchC, 0x2000u, mask, flags);
        const int choice = descriptor->choice;
        if (choice != 11) {
            unsigned bit = 0;
            if (choice == 1) bit = 0x80000000u;
            else if (choice == 0) bit = 0x40000000u;
            else if (choice == 2) bit = 0x20000000u;
            mask |= bit;
            flags |= bit;
        }
        TakeSwitch(descriptor->switchA, 0x200u, mask, flags);
        TakeSwitch(descriptor->switchD, 0x4000u, mask, flags);
        const int level = descriptor->level;
        if (level >= 1) { mask |= 0x100000u; flags &= ~0x100000u; }
        if (level >= 2) { mask |= 0x200000u; flags &= ~0x200000u; }
        if (level >= 3) { mask |= 0x400000u; flags &= ~0x400000u; }
        if (level >= 4) { mask |= 0x800000u; flags &= ~0x800000u; }
        if (level >= 5) { mask |= 0x1000000u; flags &= ~0x1000000u; }
        if (level == 6) { mask |= 0x2000000u; flags &= ~0x2000000u; }
    }
    if (descriptor->everything != 0) { flags = 0; mask = 0; }
    ParameterTextEditor::PutInteger(text, sizeof text, Text(NFS_AT(rdata_008B6E18)), 0);
    ParameterTextEditor::PutInteger(text, sizeof text, Text(NFS_AT(rdata_008B6EB8)), descriptor->wanted);
    ParameterTextEditor::PutInteger(text, sizeof text, Text(NFS_AT(rdata_008B6F9C)), std::bit_cast<int>(flags));
    ParameterTextEditor::PutInteger(text, sizeof text, Text(NFS_AT(rdata_008B7048)), std::bit_cast<int>(mask));

    auto& state = *static_cast<volatile RegistryRuntimePrefix*>(self);
    void* const previous = state.field_0c;
    if (previous != nullptr) {
        void* const session = static_cast<volatile LobbyCore*>(LobbyCore::Global())->field_38;
        SessionChannelSlots::Drain(session, 0x17, previous);
        state.field_0c = nullptr;
    }
    void* const session = static_cast<volatile LobbyCore*>(LobbyCore::Global())->field_38;
    state.field_0c = sweep49::Take_844a50(session, 0x17, CodeAddress<void*>(0x007962e0u), self);

    auto* const beforeErase = static_cast<volatile AnswerLinks*>(state.field_04);
    stl::EraseSubtree_794ef0(self, beforeErase->root);
    void* const head = state.field_04;
    static_cast<volatile AnswerLinks*>(head)->root = head;
    void* const again = state.field_04;
    state.field_08 = 0;
    static_cast<volatile AnswerLinks*>(again)->first = again;
    void* const last = state.field_04;
    static_cast<volatile AnswerLinks*>(last)->last = last;

    const unsigned setting = state.field_f0;
    void* const sortChannel = state.field_0c;
    FilteredList::SetSort(sortChannel, nullptr, reinterpret_cast<void*>(setting),
        reinterpret_cast<FilteredList::ValueCompare*>(CodeAddress(0x0079bb20u)));
    FilteredList::SetFilter(state.field_0c, nullptr, nullptr,
        reinterpret_cast<FilteredList::Filter*>(CodeAddress(0x0079c260u)));
    const int answer = SubmitRoomSearch(self, text, arguments);
    platform::InterlockedDecrement(counter);
    thread::SystemMutex::Unlock(section);
    return answer;
}
}

NFS_BIND_CODE(0x0079c470, nfs::net::RegistryRuntimePrefix::SendRoomSearch);
NFS_DIAGNOSTIC_CODE(0x0079c470, nfs::net::RegistryRuntimePrefix::SendRoomSearch);
