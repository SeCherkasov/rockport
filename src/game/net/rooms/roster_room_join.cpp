#include "core/original_data/shared/text_tokens.h"
#include "game/net/sessions/runtime_storage.h"
#include "game/net/sessions/sessionrecords.h"

#include "core/hook.h"
#include "game/net/parameters/escaped_parameter.h"
#include "game/net/rooms/lobbycore.h"
#include "game/net/sessions/pending_request_list.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sweep13 {
void* GetSingleton_796d30();
}
namespace nfs::net {
void NFS_THISCALL DrainList_793b50(void*);

namespace {
using Word = unsigned __attribute__((may_alias, aligned(1)));
using Half = unsigned short __attribute__((may_alias, aligned(1)));
unsigned ReadWord(const void* base, unsigned offset = 0) {
    return *reinterpret_cast<const volatile Word*>(reinterpret_cast<unsigned>(base) + offset);
}
const char* Text(unsigned address) { return reinterpret_cast<const char*>(address); }

bool HasPendingRoomRequest(unsigned tag) {
    auto* const root = LobbyCore::Global();
    const unsigned cached = ReadWord(root, 0x40);
    if (cached != 0 && ReadWord(reinterpret_cast<void*>(cached), 8) == tag)
        return ReadWord(reinterpret_cast<void*>(cached), 0x20) != ~0u;
    const unsigned ring = reinterpret_cast<unsigned>(root) + 0x30u;
    unsigned node = ReadWord(reinterpret_cast<void*>(ring));
    while (node != ring) {
        if (ReadWord(reinterpret_cast<void*>(node), 8) == tag)
            return ReadWord(reinterpret_cast<void*>(node), 0x20) != ~0u;
        node = ReadWord(reinterpret_cast<void*>(node));
    }
    return false;
}

void ClearJoinText(char* text) {
    *reinterpret_cast<volatile unsigned char*>(text) = 0;
    char* next = text + 1;
    for (unsigned index = 0; index != 0x17; ++index, next += 4)
        *reinterpret_cast<volatile Word*>(next) = 0;
    *reinterpret_cast<volatile Half*>(next) = 0;
    *reinterpret_cast<volatile unsigned char*>(next + 2) = 0;
}

int JoinRoomIncoming(RosterOwnerPrefix*, const volatile unsigned*, char*)
    __attribute__((noipa, force_align_arg_pointer));
int JoinRoomIncoming(RosterOwnerPrefix* self, const volatile unsigned* arguments, char* text) {
    if (ReadWord(&self->member_08.field_00) != ~0u) return -1;
    if (HasPendingRoomRequest(0x676a6f69u)) return -1;
    if (HasPendingRoomRequest(0x67637265u)) return -1;

    DrainList_793b50(sweep13::GetSingleton_796d30());
    ClearJoinText(text);
    // Native captures NAME before resetting the shared join word.
    const char* const room = Text(arguments[0]);
    *reinterpret_cast<volatile Word*>(NFS_AT_INT(networkServerMode)) = 0;
    PutEscapedParameter(text, 0x60, Text(NFS_AT_INT(nameFieldToken)), room);
    const char* const password = Text(arguments[1]);
    if (password != nullptr && *reinterpret_cast<const volatile unsigned char*>(password) != 0)
        PutEscapedParameter(text, 0x60, Text(NFS_AT_INT(rdata_008B6D24)), password);

    const unsigned second = arguments[3];
    const unsigned first = arguments[2];
    auto* const root = LobbyCore::Global();
    return PendingRequestList::AllocateAndLink(root, 0x676a6f69u, text,
        reinterpret_cast<unsigned>(&RosterOwnerPrefix::RoomJoinReplyEntry), self, first, second, 0);
}
} // namespace

int RosterOwnerPrefix::RequestJoinRoom(RosterOwnerPrefix* self, const char* room,
                                      const char* password, unsigned first, unsigned second) {
    volatile unsigned arguments[]{reinterpret_cast<unsigned>(room),
        reinterpret_cast<unsigned>(password), first, second};
    char text[0x60];
    return JoinRoomIncoming(self, arguments, text);
}

int NFS_THISCALL RosterOwnerPrefix::RequestJoinRoomEntry(
    RosterOwnerPrefix*, unsigned, unsigned, unsigned, unsigned) {
    // Native text is E-0x60. Saved EBP stays below every formatter write.
    asm volatile("sub $0x60,%%esp\n\t.cfi_adjust_cfa_offset 96\n\t"
                 "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-104\n\t"
                 "mov %%esp,%%ebp\n\t.cfi_def_cfa 5,104\n\t"
                 "lea 4(%%ebp),%%edx\n\tlea 0x68(%%ebp),%%eax\n\t"
                 "push %%edx\n\tpush %%eax\n\tpush %%ecx\n\tcall %P[body]\n\t"
                 "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,100\n\t"
                 "add $0x60,%%esp\n\t.cfi_adjust_cfa_offset -96\n\tret $16"
        : : [body] "i"(&JoinRoomIncoming) : "memory");
}
} // namespace nfs::net

NFS_BIND_CODE(0x0079b260, nfs::net::RosterOwnerPrefix::RequestJoinRoomEntry);
NFS_DIAGNOSTIC_CODE(0x0079b260, nfs::net::RosterOwnerPrefix::RequestJoinRoomEntry);
