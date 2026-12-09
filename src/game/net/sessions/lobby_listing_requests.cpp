#include "core/original_data/shared/text_tokens.h"
#include "game/frontend/online/lobbygamesessions.h"

#include "core/hook.h"
#include "game/frontend/online/selected_identity_storage.h"
#include "game/net/parameters/escaped_parameter.h"
#include "game/net/parameters/parameter_text_editor.h"
#include "game/net/rooms/lobbycore.h"
#include "game/net/sessions/pending_request_list.h"
#include "game/string/string.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {
void AnswerListing_7961b0(int, void*, void*);
void AnswerJoin_796380(int, void*, void*);
}

namespace nfs {
namespace {
constexpr unsigned kListingSame = 0x6764656cu;
constexpr unsigned kListingOther = 0x676c6561u;
constexpr unsigned kTaggedSame = 0x7564656cu;
constexpr unsigned kTaggedOther = 0x756c6561u;
constexpr unsigned kSelectIdentity = 0x73656c65u;
constexpr unsigned kUnavailable = ~0u;

template<class T>
using RawCell __attribute__((may_alias, aligned(1))) = T;

template<class T>
T Read(const void* base, unsigned offset = 0) {
    return *reinterpret_cast<const volatile RawCell<T>*>(
        reinterpret_cast<unsigned>(base) + offset);
}

const char* Text(unsigned address) { return reinterpret_cast<const char*>(address); }

bool HasPendingTag(unsigned tag) {
    net::LobbyCore* const root = net::LobbyCore::Global();
    void* const cached = Read<void*>(root, 0x40);
    if (cached && Read<unsigned>(cached, 8) == tag)
        return Read<unsigned>(cached, 0x20) != kUnavailable;

    const void* const head = &root->links_30;
    for (void* node = Read<void*>(head); node != head; node = Read<void*>(node)) {
        if (Read<unsigned>(node, 8) == tag)
            return Read<unsigned>(node, 0x20) != kUnavailable;
    }
    return false;
}

template<unsigned Capacity>
__attribute__((noipa)) void WriteName(char* text, const char* name) {
    volatile char* const bytes = text;
    bytes[0] = 0;
    for (unsigned offset = 1; offset < Capacity - 3; offset += 4)
        *reinterpret_cast<volatile RawCell<unsigned>*>(bytes + offset) = 0;
    *reinterpret_cast<volatile RawCell<unsigned short>*>(bytes + Capacity - 3) = 0;
    bytes[Capacity - 1] = 0;
    net::PutEscapedParameter(text, Capacity, Text(NFS_AT_INT(nameFieldToken)), name);
}

// Compare's second word is already pending when the TC0 identity getter runs.
__attribute__((naked, noipa)) int CompareSelectedIdentity(void*, const char*) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tandl $-16,%%esp\n\t"
        "subl $8,%%esp\n\tpushl 12(%%ebp)\n\tsubl $4,%%esp\n\t"
        "movl 8(%%ebp),%%ecx\n\tcall %P[identity]\n\taddl $4,%%esp\n\t"
        "pushl %%eax\n\tcall %P[compare]\n\t"
        "movl %%ebp,%%esp\n\tpopl %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [identity] "i"(&frontend::SelectedIdentityStorage),
            [compare] "i"(&str::Compare) : "memory", "cc");
}

int CompareWithProfile(const char* heldName) {
    const unsigned profile = Read<unsigned>(Text(NFS_AT_INT(bss_0091CF90)));
    return CompareSelectedIdentity(reinterpret_cast<void*>(profile + 0x134), heldName);
}

// These seven words belong to AllocateAndLink, not to the lazy Global call.
__attribute__((naked, noipa)) int QueueRequest(
    unsigned, const char*, unsigned, void*, unsigned, unsigned) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tandl $-16,%%esp\n\tsubl $4,%%esp\n\t"
        "pushl $0\n\tpushl 28(%%ebp)\n\tpushl 24(%%ebp)\n\tpushl 20(%%ebp)\n\t"
        "pushl 16(%%ebp)\n\tpushl 12(%%ebp)\n\tpushl 8(%%ebp)\n\t"
        "call %P[root]\n\tmovl %%eax,%%ecx\n\tcall %P[queue]\n\t"
        "movl %%ebp,%%esp\n\tpopl %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [root] "i"(&net::LobbyCore::Global),
            [queue] "i"(&net::PendingRequestList::AllocateAndLink) : "memory", "cc");
}

// The matching-name path reads S4 before the first push, and S8 after it.
__attribute__((naked, noipa)) int QueueMatchingTag(
    const char*, frontend::LobbyGameSessions*, const volatile unsigned*, unsigned) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tandl $-16,%%esp\n\tsubl $4,%%esp\n\t"
        "movl 16(%%ebp),%%edx\n\tmovl (%%edx),%%ecx\n\t"
        "pushl $0\n\tpushl 4(%%edx)\n\tpushl %%ecx\n\tpushl 12(%%ebp)\n\t"
        "pushl 20(%%ebp)\n\tpushl 8(%%ebp)\n\tpushl %[tag]\n\t"
        "call %P[root]\n\tmovl %%eax,%%ecx\n\tcall %P[queue]\n\t"
        "movl %%ebp,%%esp\n\tpopl %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [tag] "i"(kTaggedSame), [root] "i"(&net::LobbyCore::Global),
            [queue] "i"(&net::PendingRequestList::AllocateAndLink) : "memory", "cc");
}

__attribute__((naked, noipa)) void RefreshListing() {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tandl $-16,%%esp\n\tsubl $4,%%esp\n\t"
        "pushl $1\n\tpushl $0\n\tpushl $0\n\t"
        "call %P[instance]\n\tmovl %%eax,%%ecx\n\tcall %P[publish]\n\t"
        "movl %%ebp,%%esp\n\tpopl %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [instance] "i"(&net::RosterOwnerPrefix::Instance),
            [publish] "i"(&net::RosterOwnerPrefix::PublishListingEntry) : "memory", "cc");
}

// The formatter packet is formed between the last unaligned clear stores.
__attribute__((naked, noipa)) void WriteIdentitySelection(char*) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tandl $-16,%%esp\n\t"
        "movl 8(%%ebp),%%edx\n\txorl %%eax,%%eax\n\t"
        "movl %%eax,1(%%edx)\n\tmovl %%eax,5(%%edx)\n\tmovl %%eax,9(%%edx)\n\t"
        "movl %%eax,13(%%edx)\n\tmovl %%eax,17(%%edx)\n\t"
        "pushl %[empty]\n\tmovl %%eax,21(%%edx)\n\tpushl %[key]\n\t"
        "movl %%eax,25(%%edx)\n\tmovw %%ax,29(%%edx)\n\t"
        "pushl $32\n\tpushl %%edx\n\tmovb %%al,(%%edx)\n\tmovb %%al,31(%%edx)\n\t"
        "call %P[write]\n\tmovl %%ebp,%%esp\n\tpopl %%ebp\n\t"
        ".cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [empty] "i"(NFS_AT_INT(sharedZeroSentinel)), [key] "i"(NFS_AT_INT(rdata_008B6FEC)),
            [write] "i"(&net::PutEscapedParameter) : "memory", "cc");
}
} // namespace

bool net::RosterOwnerPrefix::CanPublishListing(RosterOwnerPrefix* self) {
    return Read<unsigned>(self, 8) != kUnavailable
        && !HasPendingTag(kListingSame) && !HasPendingTag(kListingOther);
}

int net::RosterOwnerPrefix::PublishListingIncoming(
    RosterOwnerPrefix* self, char* text, const volatile unsigned* incoming, unsigned force) {
    if (force == 1)
        ParameterTextEditor::PutInteger(text, 96, Text(NFS_AT_INT(rdata_008B6F78)), 1);

    const unsigned tag = CompareWithProfile(&self->member_08.field_38)
        ? kListingOther : kListingSame;
    const unsigned second = incoming[1];
    const unsigned first = incoming[0];
    return QueueRequest(tag, text, reinterpret_cast<unsigned>(&AnswerListing_7961b0),
                        self, first, second);
}

int NFS_THISCALL net::RosterOwnerPrefix::PublishListingEntry(
    RosterOwnerPrefix*, unsigned, unsigned, unsigned) {
    // Actual E-96 text, E-100 saved ESI, conditional E-104 saved EDI.
    // The additional EBP anchor sits below those homes.
    asm volatile(
        "subl $104,%%esp\n\t.cfi_def_cfa_offset 108\n\t"
        "pushl %%ebp\n\t.cfi_def_cfa_offset 112\n\t.cfi_offset 5,-112\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "movl %%esi,8(%%ebp)\n\t.cfi_offset 6,-104\n\tmovl %%ecx,%%esi\n\t"
        "andl $-16,%%esp\n\tsubl $12,%%esp\n\tpushl %%esi\n\tcall %P[begin]\n\t"
        "testb %%al,%%al\n\tjz 1f\n\t"
        "movl %%edi,4(%%ebp)\n\t.cfi_offset 7,-108\n\t"
        "andl $-16,%%esp\n\tsubl $8,%%esp\n\t"
        "leal 12(%%esi),%%edx\n\tpushl %%edx\n\t"
        "leal 12(%%ebp),%%edx\n\tpushl %%edx\n\tcall %P[name]\n\t"
        "movzbl 120(%%ebp),%%eax\n\tmovl 4(%%ebp),%%edi\n\t.cfi_restore 7\n\t"
        "andl $-16,%%esp\n\tpushl %%eax\n\tleal 112(%%ebp),%%edx\n\tpushl %%edx\n\t"
        "leal 12(%%ebp),%%edx\n\tpushl %%edx\n\tpushl %%esi\n\tcall %P[publish]\n\tjmp 2f\n\t"
        "1: movl $-1,%%eax\n\t"
        "2: movl 8(%%ebp),%%esi\n\t.cfi_restore 6\n\t"
        "movl %%ebp,%%esp\n\tpopl %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,108\n\t"
        "addl $104,%%esp\n\t.cfi_def_cfa_offset 4\n\tret $12"
        : : [begin] "i"(&CanPublishListing), [name] "i"(&WriteName<96>),
            [publish] "i"(&PublishListingIncoming) : "memory", "cc");
}

int frontend::LobbyGameSessions::PostTaggedRequestIncoming(
    LobbyGameSessions* self, char* name, char* identitySelection, const volatile unsigned* incoming) {
    if (HasPendingTag(kTaggedSame) || HasPendingTag(kTaggedOther))
        return -1;

    net::RosterOwnerPrefix* const holder = net::RosterOwnerPrefix::Instance();
    if (Read<unsigned>(holder, 8) != kUnavailable
        && reinterpret_cast<unsigned>(holder) + 8u != 0u)
        RefreshListing();

    WriteName<64>(name, &self->member_1c.field_28);
    const unsigned answer = reinterpret_cast<unsigned>(&net::AnswerJoin_796380);
    if (!CompareWithProfile(Text(reinterpret_cast<unsigned>(self) + 0x2c)))
        return QueueMatchingTag(name, self, incoming, answer);

    WriteIdentitySelection(identitySelection);
    QueueRequest(kSelectIdentity, identitySelection, 0u, nullptr, 0u, 0u);
    const unsigned second = incoming[1];
    const unsigned first = incoming[0];
    return QueueRequest(kTaggedOther, name, answer, self, first, second);
}

int NFS_THISCALL frontend::LobbyGameSessions::PostTaggedRequestEntry(
    LobbyGameSessions*, unsigned, unsigned) {
    // Actual E-96/E-64 text, E-100 saved ESI and E-104 saved EDI.
    asm volatile(
        "subl $96,%%esp\n\t.cfi_def_cfa_offset 100\n\t"
        "pushl %%esi\n\t.cfi_def_cfa_offset 104\n\t.cfi_offset 6,-104\n\t"
        "movl %%ecx,%%esi\n\tcmpl $-1,28(%%esi)\n\t"
        "pushl %%edi\n\t.cfi_def_cfa_offset 108\n\t.cfi_offset 7,-108\n\t"
        "jne 1f\n\tmovl $-1,%%eax\n\tjmp 2f\n\t"
        "1: pushl %%ebp\n\t.cfi_def_cfa_offset 112\n\t.cfi_offset 5,-112\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tandl $-16,%%esp\n\t"
        "leal 112(%%ebp),%%edx\n\tpushl %%edx\n\t"
        "leal 12(%%ebp),%%edx\n\tpushl %%edx\n\t"
        "leal 44(%%ebp),%%edx\n\tpushl %%edx\n\tpushl %%esi\n\tcall %P[request]\n\t"
        "movl %%ebp,%%esp\n\tpopl %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,108\n\t"
        "2: popl %%edi\n\t.cfi_restore 7\n\t.cfi_def_cfa_offset 104\n\t"
        "popl %%esi\n\t.cfi_restore 6\n\t.cfi_def_cfa_offset 100\n\t"
        "addl $96,%%esp\n\t.cfi_def_cfa_offset 4\n\tret $8"
        : : [request] "i"(&PostTaggedRequestIncoming) : "memory", "cc");
}
} // namespace nfs

NFS_BIND_CODE(0x00798630, nfs::net::RosterOwnerPrefix::PublishListingEntry);
NFS_DIAGNOSTIC_CODE(0x00798630, nfs::net::RosterOwnerPrefix::PublishListingEntry);
NFS_BIND_CODE(0x0079cf20, nfs::frontend::LobbyGameSessions::PostTaggedRequestEntry);
NFS_DIAGNOSTIC_CODE(0x0079cf20, nfs::frontend::LobbyGameSessions::PostTaggedRequestEntry);
