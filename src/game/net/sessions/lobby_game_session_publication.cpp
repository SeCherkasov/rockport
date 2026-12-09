#include "core/original_data/shared/text_tokens.h"
#include "game/frontend/online/lobbygamesessions.h"
#include "game/net/rooms/lobbycore.h"
#include "game/net/sessions/pending_request_list.h"
#include "game/net/parameters/escaped_parameter.h"
#include "game/net/parameters/binary_parameter.h"
#include "core/hook.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {
void NFS_STDCALL SyncFlags_78bf10(unsigned*);
void* FieldForTag_840c60(void*, unsigned);
}
namespace nfs::str {
char* CopyN(char*, const char*, unsigned);
char* FindChar(char*, int);
int Compare(const char*, const char*);
}
namespace nfs::sweep13 { void* GetSingleton_796d30(); }

namespace nfs::frontend {
struct __attribute__((may_alias)) LobbyGameSessions::DetailsPublication {
    unsigned savedEdi;
    unsigned savedEsi;
    unsigned savedEbx;
    volatile unsigned flags;
    char description[0x44];
    unsigned unk_54;
    char parameters[0x44];
    unsigned unk_9c;
    char text[0x200];
};

namespace {
using Word = unsigned __attribute__((may_alias, aligned(1)));
unsigned ReadWord(const void* base, unsigned offset) {
    return *reinterpret_cast<const volatile Word*>(reinterpret_cast<unsigned>(base) + offset);
}
const char* Text(unsigned address) { return reinterpret_cast<const char*>(address); }
void ClearPublicationField(char* destination) {
    unsigned words = 16;
    asm volatile("movb $0,(%0)\n\tincl %0\n\trep stosl\n\tstosw\n\tstosb"
        : "+D"(destination), "+c"(words) : "a"(0u) : "memory", "cc");
}

// The self tag stays pending while the second Global call refreshes +38.
// Four padding bytes below that pending tag align Global; they are removed
// before the registry word is pushed to form FieldForTag's adjacent pair.
__attribute__((naked, noipa)) void* FindPublicationRecord() {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tandl $-16,%%esp\n\tsubl $8,%%esp\n\t"
        "pushl $0x73656c66\n\tsubl $4,%%esp\n\tcall %P[root]\n\taddl $4,%%esp\n\t"
        "movl 0x38(%%eax),%%eax\n\tpushl %%eax\n\tcall %P[find]\n\t"
        "movl %%ebp,%%esp\n\tpopl %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [root] "i"(&net::LobbyCore::Global), [find] "i"(&net::FieldForTag_840c60));
}

// Copy's three outgoing words remain resident through the terminator and
// late originalS4 BYTE / actual flags DWORD reads. Capture order is native.
__attribute__((naked, noipa)) void FinishPublicationDescription(
    char*, const char*, unsigned, const volatile unsigned*, const volatile unsigned*, unsigned*) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "pushl %%esi\n\t.cfi_offset 6,-12\n\tpushl %%edi\n\t.cfi_offset 7,-16\n\t"
        "movl 8(%%ebp),%%edi\n\tmovl 16(%%ebp),%%esi\n\tandl $-16,%%esp\n\tsubl $4,%%esp\n\t"
        "pushl %%esi\n\tpushl 12(%%ebp)\n\tpushl %%edi\n\tcall %P[copy]\n\t"
        "movb $0,(%%edi,%%esi)\n\tmovl 20(%%ebp),%%eax\n\tmovzbl (%%eax),%%edx\n\t"
        "movl 24(%%ebp),%%eax\n\tmovl (%%eax),%%eax\n\tmovl 28(%%ebp),%%ecx\n\t"
        "movl %%eax,(%%ecx)\n\tmovl %%edx,4(%%ecx)\n\t"
        "movl -8(%%ebp),%%edi\n\t.cfi_restore 7\n\tmovl -4(%%ebp),%%esi\n\t.cfi_restore 6\n\t"
        "movl %%ebp,%%esp\n\tpopl %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [copy] "i"(&str::CopyN));
}

__attribute__((naked, noipa)) void WritePublicationName(char*, const char*) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tpushl %%edi\n\t.cfi_offset 7,-12\n\t"
        "andl $-16,%%esp\n\tmovl 8(%%ebp),%%edi\n\tmovb $0,(%%edi)\n\tincl %%edi\n\t"
        "xorl %%eax,%%eax\n\tmovl $127,%%ecx\n\trep stosl\n\t"
        "pushl 12(%%ebp)\n\tpushl %[name]\n\tstosw\n\tpushl $512\n\tpushl 8(%%ebp)\n\tstosb\n\t"
        "call %P[write]\n\tmovl -4(%%ebp),%%edi\n\t.cfi_restore 7\n\tmovl %%ebp,%%esp\n\t"
        "popl %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [name] "i"(NFS_AT_INT(nameFieldToken)), [write] "i"(&net::PutEscapedParameter));
}

__attribute__((naked, noipa)) void QueuePublicationText(char*, LobbyGameSessions*, unsigned) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tandl $-16,%%esp\n\tsubl $4,%%esp\n\t"
        "pushl $0\n\tpushl $0\n\tpushl $0\n\tpushl 12(%%ebp)\n\tpushl 16(%%ebp)\n\t"
        "pushl 8(%%ebp)\n\tpushl $0x7561646d\n\tcall %P[root]\n\tmovl %%eax,%%ecx\n\tcall %P[queue]\n\t"
        "movl %%ebp,%%esp\n\tpopl %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [root] "i"(&net::LobbyCore::Global), [queue] "i"(&net::PendingRequestList::AllocateAndLink));
}


}

void LobbyGameSessions::CollectPublication(DetailsPublication& frame,
                                          const volatile unsigned* forced, unsigned* captured) {
    ClearPublicationField(frame.parameters);
    net::LobbyCore::FormatPresence(this, frame.parameters, 0x40);
    frame.flags = ReadWord(this, 0x28);
    net::SyncFlags_78bf10(const_cast<unsigned*>(&frame.flags));
    ClearPublicationField(frame.description);
    sweep13::GetSingleton_796d30();
    void* record = nullptr;
    if (ReadWord(net::LobbyCore::Global(), 0x38) != 0u)
        record = FindPublicationRecord();
    // Native adds 1E0 even to a null record. No new null/scan-bound policy.
    char* const source = reinterpret_cast<char*>(reinterpret_cast<unsigned>(record) + 0x1e0u);
    char* const caret = str::FindChar(source, '^');
    const unsigned count = caret != nullptr
        ? reinterpret_cast<unsigned>(caret) - reinterpret_cast<unsigned>(source) : 0x43u;
    FinishPublicationDescription(frame.description, source, count, forced, &frame.flags, captured);
}

bool LobbyGameSessions::PublicationChanged(const DetailsPublication& frame,
                                          unsigned flags, unsigned forced) {
    if (forced != 0u || flags != ReadWord(this, 0x28)) return true;
    if (str::Compare(frame.parameters, &member_1c.field_90) != 0) return true;
    return str::Compare(frame.description, &member_1c.field_4c) != 0;
}

void LobbyGameSessions::QueuePublication(DetailsPublication& frame, unsigned flags) {
    WritePublicationName(frame.text, &member_1c.field_28);
    net::PutEscapedParameter(frame.text, 512, Text(NFS_AT_INT(rdata_008B6FB0)), frame.description);
    net::PutEscapedParameter(frame.text, 512, Text(NFS_AT_INT(rdata_008B6FA8)), frame.parameters);
    net::BinaryParameter::WriteFlagLetters(frame.text, 512, Text(NFS_AT_INT(rdata_008B6F9C)),
                                         net::SessionSignedWord(flags));
    QueuePublicationText(frame.text, this, CodeAddress(0x007964d0u));
}

unsigned LobbyGameSessions::PublishDetailsIncoming(LobbyGameSessions* self,
    DetailsPublication* frame, const volatile unsigned* forced) {
    static_assert(sizeof(DetailsPublication) == 0x2a0);
    static_assert(offsetof(DetailsPublication, flags) == 0xc);
    static_assert(offsetof(DetailsPublication, description) == 0x10);
    static_assert(offsetof(DetailsPublication, parameters) == 0x58);
    static_assert(offsetof(DetailsPublication, text) == 0xa0);
    unsigned captured[2];
    self->CollectPublication(*frame, forced, captured);
    const unsigned flags = captured[0];
    const unsigned forceByte = captured[1];
    if (self->PublicationChanged(*frame, flags, forceByte)) self->QueuePublication(*frame, flags);
    net::RosterOwnerPrefix::RequestMinimumSize(
        net::RosterOwnerPrefix::Instance(), 0u, 0u);
    return 0u;
}

unsigned LobbyGameSessions::PublishDetails(unsigned forced) {
    if (ReadWord(this, 0x1c) == ~0u) return 0u;
    alignas(8) DetailsPublication frame;
    volatile unsigned argument = forced;
    return PublishDetailsIncoming(this, &frame, &argument);
}

unsigned NFS_THISCALL LobbyGameSessions::PublishDetailsEntry(LobbyGameSessions*, unsigned) {
    // A=align8(E-4), frame=A-2A0, flags=A-294, description=A-290,
    // parameters=A-248, text=A-200. EBP describes CFA; ESI holds the aligned
    // savecell base, so DWARF expressions also cover the possible align gap.
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\tmovl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "andl $-8,%%esp\n\tsubl $0x294,%%esp\n\tpushl %%ebx\n\t.cfi_escape 0x10,3,2,0x74,0\n\t"
        "movl %%ecx,%%ebx\n\tcmpl $-1,0x1c(%%ebx)\n\tpushl %%esi\n\t"
        ".cfi_escape 0x10,3,2,0x74,4\n\t.cfi_escape 0x10,6,2,0x74,0\n\tpushl %%edi\n\t"
        ".cfi_escape 0x10,3,2,0x74,8\n\t.cfi_escape 0x10,6,2,0x74,4\n\t.cfi_escape 0x10,7,2,0x74,0\n\t"
        "movl %%esp,%%esi\n\t.cfi_escape 0x10,3,2,0x76,8\n\t.cfi_escape 0x10,6,2,0x76,4\n\t.cfi_escape 0x10,7,2,0x76,0\n\tje 1f\n\t"
        "leal 8(%%ebp),%%eax\n\tandl $-16,%%esp\n\tsubl $4,%%esp\n\tpushl %%eax\n\tpushl %%esi\n\tpushl %%ebx\n\tcall %P[body]\n\t"
        "1:\n\tmovl %%esi,%%esp\n\t.cfi_escape 0x10,3,2,0x74,8\n\t.cfi_escape 0x10,6,2,0x74,4\n\t.cfi_escape 0x10,7,2,0x74,0\n\t"
        "popl %%edi\n\t.cfi_restore 7\n\t.cfi_escape 0x10,3,2,0x74,4\n\t.cfi_escape 0x10,6,2,0x74,0\n\t"
        "popl %%esi\n\t.cfi_restore 6\n\t.cfi_escape 0x10,3,2,0x74,0\n\txorl %%eax,%%eax\n\tpopl %%ebx\n\t.cfi_restore 3\n\t"
        "movl %%ebp,%%esp\n\tpopl %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret $4"
        : : [body] "i"(&LobbyGameSessions::PublishDetailsIncoming) : "memory", "cc");
}
}

NFS_BIND_CODE(0x00798800, nfs::frontend::LobbyGameSessions::PublishDetailsEntry);
NFS_DIAGNOSTIC_CODE(0x00798800, nfs::frontend::LobbyGameSessions::PublishDetailsEntry);
