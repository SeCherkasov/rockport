#include "game/net/rooms/request_storage.h"
#include "game/net/rooms/lobbycore.h"

#include "core/hook.h"
#include "game/init/build_identity.h"
#include "game/net/parameters/escaped_parameter.h"
#include "game/net/sessions/pending_request_list.h"
#include "game/thread/system_mutex.h"
#include "platform/threads.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {
namespace {
using Word = unsigned __attribute__((may_alias, aligned(1)));
using Half = unsigned short __attribute__((may_alias, aligned(1)));
const char* Text(unsigned address) { return reinterpret_cast<const char*>(address); }
void Enter() {
    thread::SystemMutex::Lock(reinterpret_cast<void*>(NFS_AT_INT(lobbyRequestMutex)));
    platform::InterlockedIncrement(reinterpret_cast<volatile long*>(NFS_AT_INT(lobbyRequestCounter)));
}
void Leave() {
    platform::InterlockedDecrement(reinterpret_cast<volatile long*>(NFS_AT_INT(lobbyRequestCounter)));
    thread::SystemMutex::Unlock(reinterpret_cast<void*>(NFS_AT_INT(lobbyRequestMutex)));
}
void ClearText(char* text) {
    *reinterpret_cast<volatile unsigned char*>(text) = 0;
    char* next = text + 1;
    for (unsigned index = 0; index != 0xf; ++index, next += 4)
        *reinterpret_cast<volatile Word*>(next) = 0;
    *reinterpret_cast<volatile Half*>(next) = 0;
    *reinterpret_cast<volatile unsigned char*>(next + 2) = 0;
}
int PersonaIncoming(const volatile unsigned*, char*)
    __attribute__((noipa, force_align_arg_pointer));
int PersonaIncoming(const volatile unsigned* arguments, char* text) {
    Enter();
    const char* const name = Text(arguments[0]);
    if (name == nullptr || *reinterpret_cast<const volatile unsigned char*>(name) == 0) {
        Leave();
        return -1;
    }
    ClearText(text);
    PutEscapedParameter(text, 0x40, Text(NFS_AT_INT(rdata_008B6D40)), name);
    const char* const language = init::BuildIdentity::RegionCode();
    PutEscapedParameter(text, 0x40, Text(NFS_AT_INT(rdata_008B6DD8)), language);
    const char* const type = Text(arguments[1]);
    if (type != nullptr && *reinterpret_cast<const volatile unsigned char*>(type) != 0)
        PutEscapedParameter(text, 0x40, Text(NFS_AT_INT(rdata_008B6F04)), type);
    const unsigned second = arguments[3];
    const unsigned first = arguments[2];
    auto* const root = LobbyCore::Global();
    const int answer = PendingRequestList::AllocateAndLink(root, 0x72657074u, text,
        reinterpret_cast<unsigned>(&::nfs::net::LobbyCore::CompletePendingRequest), nullptr, first, second, 0);
    Leave();
    return answer;
}
}  // namespace

int LobbyCore::RequestPersona(void*, const char* name, const char* type,
                               unsigned first, unsigned second) {
    volatile unsigned arguments[]{reinterpret_cast<unsigned>(name),
        reinterpret_cast<unsigned>(type), first, second};
    char text[0x40];
    return PersonaIncoming(arguments, text);
}
int NFS_THISCALL LobbyCore::RequestPersonaEntry(void*, unsigned, unsigned, unsigned, unsigned) {
    // Native scratch is E-0x40; save EBP below it, outside all formatter stores.
    asm volatile("sub $0x40,%%esp\n\t.cfi_adjust_cfa_offset 64\n\t"
                 "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-72\n\t"
                 "mov %%esp,%%ebp\n\t.cfi_def_cfa 5,72\n\t"
                 "lea 4(%%ebp),%%edx\n\tlea 0x48(%%ebp),%%eax\n\t"
                 "push %%edx\n\tpush %%eax\n\tcall %P[body]\n\t"
                 "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,68\n\t"
                 "add $0x40,%%esp\n\t.cfi_adjust_cfa_offset -64\n\tret $16"
        : : [body] "i"(&PersonaIncoming) : "memory");
}
}  // namespace nfs::net

NFS_BIND_CODE(0x00796e60, nfs::net::LobbyCore::RequestPersonaEntry);
NFS_DIAGNOSTIC_CODE(0x00796e60, nfs::net::LobbyCore::RequestPersonaEntry);
