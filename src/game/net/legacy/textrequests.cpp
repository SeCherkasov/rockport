#include "game/net/rooms/request_storage.h"
#include "game/net/accounts/persona_record_cache.h"
#include "game/frontend/online/selected_identity_storage.h"
#include "game/net/rooms/lobbycore.h"
#include "game/net/sessions/pending_request_list.h"
#include "game/net/parameters/parameter_text_editor.h"
#include "game/net/parameters/escaped_parameter.h"
#include "game/init/build_identity.h"
#include "game/thread/system_mutex.h"
#include "platform/threads.h"
#include "core/hook.h"
#include "core/fill.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
void* OnceObject_794790();
}  // namespace nfs::net
namespace nfs::str {
int Compare(const char* left, const char* right);
}  // namespace nfs::str



// Four request builders from the 0x00796000 band.
//
// Both do the same four things: take the lock at 0x009B441C and raise the
// counter at 0x009B4438, build a 0x40-byte key/value text, hand it to
// 0x00793340 on the owner 0x00794F80 answers with, and put both back. The
// request is named by a four-byte tag, and the tags here read as MSVC
// multi-character literals: 0x72657074 is 'rept' and 0x64706572 is 'dper'.
// 0x0083D010 in this tree pushes 0x6D657367 the same way, which is 'mesg' --
// three of three, so the reading is not a coincidence. The two added later
// post 'user' (0x75736572) and 'onln' (0x6F6E6C6E) the same way.
//
// The text is built by the two field writers the whole band shares:
// 0x0083C880 puts a string under a key, 0x0083A980 puts a number. Both take
// the buffer and its size first and are cdecl; MSVC defers the cleanup of
// several of them into one `add esp`, which is why the disassembly looks as if
// they do not take their arguments back.
//
// The buffer is filled the way MSVC filled it: a byte of zero, then 0x3F more
// through `rep stosd; stosw; stosb`. Written as a loop that would become a
// call to the runtime's memset, where the original makes no call -- see
// src/core/fill.h. The shape here is the inline asm because the count is not a
// whole number of dwords.

namespace nfs::net {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
T* Global(unsigned address) {
    return reinterpret_cast<T*>(address);
}

// 0x007EC1BD and 0x007EC1C8 -- `add ecx,4; push ecx; call <import>; ret`.
// thiscall, no stack arguments; the critical section is four bytes into the
// object they are given.
using SectionFn = void NFS_THISCALL(void* guard);
// KERNEL32 InterlockedIncrement / InterlockedDecrement through their own slots.
using InterlockedFn = long NFS_STDCALL(long* counter);
// 0x0083C880 -- cdecl, four arguments, plain `ret`.
using PutStringFn = int(char* text, int size, const char* key,
                         const char* value);
// 0x0083A980 -- cdecl, four arguments, plain `ret`.
// 0x00794F80 -- cdecl, no arguments; the lazily built owner of the request
// list, guarded by its own SEH frame.
// 0x00793340 -- thiscall, seven stack arguments, `ret 0x1C`. Answers the
// request's own identifier, or -2 when it could not be built.
// 0x00649FA0 -- cdecl, no arguments; the region code, restored as
// nfs::init::RegionCode_649fa0.
// 0x00794790 -- cdecl, no arguments; the lazily built persona table.
// 0x00460D20 -- bStrCmp, cdecl, two arguments.
using StrCmpFn = int(const char* left, const char* right);
// 0x00460C70 -- bStrCpy, cdecl, two arguments.
using StrCpyFn = char*(char* destination, const char* source);

void TakeLock() {
    ::nfs::thread::SystemMutex::Lock(
        reinterpret_cast<void*>(NFS_AT(lobbyRequestMutex)));
    ::nfs::platform::InterlockedIncrement(
        reinterpret_cast<long*>(NFS_AT(lobbyRequestCounter)));
}

void DropLock() {
    ::nfs::platform::InterlockedDecrement(
        reinterpret_cast<long*>(NFS_AT(lobbyRequestCounter)));
    ::nfs::thread::SystemMutex::Unlock(
        reinterpret_cast<void*>(NFS_AT(lobbyRequestMutex)));
}

void ClearText(char* text, unsigned words = 0xf) {
    text[0] = '\0';
    void* tail = text + 1;
    __asm__ volatile("rep stosl\n\t"
                     "stosw\n\t"
                     "stosb"
                     : "+D"(tail), "+c"(words)
                     : "a"(0)
                     : "memory");
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x00799C10 -- post the 'user' request for the local persona, unless the
// answer is already held.
//
// thiscall, three stack arguments, `ret 0xC`. With the byte at +0x22C equal to
// one the 0x224 bytes from +0x08 are the answer: they are copied to `out`
// (`rep movsd` of 0x89 words) under the lock and the call answers zero.
// Otherwise the text is 0x80 bytes with the one PERS field, the name
// 0x0056E340 reads from +0x134 of the object behind 0x0091CF90, and the post
// carries the callback 0x00797220, the object itself and the two other
// arguments; the answer is the post's.
// ---------------------------------------------------------------------------
struct PersonaRecordCache::SelfReplyRequest {
    void* self;

    bool CopyCachedReply(void* out) {
        if (At<unsigned char>(self, 0x22c) == 1) {
            ::nfs::CopyWords(out, static_cast<unsigned char*>(self) + 0x8, 0x89);
            return true;
        }
        return false;
    }

    int Post(char* text, void* first, void* second) {
        ClearText(text, 0x1f);
        ::nfs::net::PutEscapedParameter(
            text, 0x80, reinterpret_cast<const char*>(NFS_AT(rdata_008B6D40)),
            ::nfs::frontend::SelectedIdentityStorage(
                static_cast<unsigned char*>(*Global<void*>(NFS_AT(bss_0091CF90))) +
                0x134));

        void* const owner = ::nfs::net::LobbyCore::Global();
        const int answer = ::nfs::net::PendingRequestList::AllocateAndLink(owner, 0x75736572u,
            text, reinterpret_cast<unsigned>(&PersonaRecordCache::HandleSelfReply), self,
            reinterpret_cast<unsigned>(first), reinterpret_cast<unsigned>(second), 0);
        return answer;
    }
};

__attribute__((force_align_arg_pointer))
int NFS_THISCALL PersonaRecordCache::RequestSelfReply(
    Storage* self, void* out, void* first, void* second) {
    TakeLock();
    SelfReplyRequest request{self};
    if (request.CopyCachedReply(out)) {
        DropLock();
        return 0;
    }

    char text[0x80];
    const int answer = request.Post(text, first, second);
    DropLock();
    return answer;
}

// 0x007994F0: the matched node (or sentinel) receives the posted identifier.
// Its word at +0x24C is reread only after the lock has been dropped.
struct PersonaRecordCache::NamedReplyRequest {
    void* self;
    const char* name;
    void* entry;

    void FindEntry() {
        entry = At<void*>(self, 0x0);
        while (entry != self &&
               ::nfs::Named<StrCmpFn>(&::nfs::str::Compare)(
                   static_cast<const char*>(entry) + 0x10, name) != 0) {
            entry = At<void*>(entry, 0x0);
        }
    }

    int Post(char* text, void* first, void* second) {
        ClearText(text);
        ::nfs::net::PutEscapedParameter(
            text, 0x40, reinterpret_cast<const char*>(NFS_AT(rdata_008B6D40)), name);

        void* const owner = ::nfs::net::LobbyCore::Global();
        const int answer = ::nfs::net::PendingRequestList::AllocateAndLink(owner, 0x6f6e6c6eu,
            text, reinterpret_cast<unsigned>(&PersonaRecordCache::HandleMemberReply), self,
            reinterpret_cast<unsigned>(first), reinterpret_cast<unsigned>(second), 0);
        At<int>(entry, 0x24c) = answer;
        return answer;
    }
};

__attribute__((force_align_arg_pointer))
int NFS_THISCALL PersonaRecordCache::RefreshMember(
    Storage* self, const char* name, void* first, void* second) {
    TakeLock();
    NamedReplyRequest request{self, name, nullptr};
    request.FindEntry();
    char text[0x40];
    const int answer = request.Post(text, first, second);

    DropLock();
    if (answer == -1) {
        return -1;
    }
    return At<int>(request.entry, 0x24c);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x007994f0, nfs::net::PersonaRecordCache::RefreshMember);
NFS_DIAGNOSTIC_CODE(0x007994f0, nfs::net::PersonaRecordCache::RefreshMember);
NFS_BIND_CODE(0x00799c10, nfs::net::PersonaRecordCache::RequestSelfReply);
NFS_DIAGNOSTIC_CODE(0x00799c10, nfs::net::PersonaRecordCache::RequestSelfReply);
