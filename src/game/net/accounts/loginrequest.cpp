#include "core/original_data/shared/text_tokens.h"
#include "game/net/rooms/request_storage.h"
#include "game/net/parameters/escaped_parameter.h"
#include "game/net/rooms/lobbycore.h"
#include "game/net/sessions/pending_request_list.h"
#include "game/thread/system_mutex.h"
#include "platform/threads.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
void NFS_THISCALL DrainList_793b50(void* self);
}  // namespace nfs::net
namespace nfs::sweep13 {
void* GetSingleton_796d30();
}  // namespace nfs::sweep13
namespace nfs::sweep49 {
void* Take_844a50(void* session, int index, void* function, void* context);
}  // namespace nfs::sweep49



// 0x0079EE50, 488 bytes, thiscall, `ret 0x10` at 0x0079F015 and 0x0079F035 --
// four stack arguments, `this` in ecx.
//
// The login post of the request family src/game/net/legacy/taggedrequest.cpp
// describes: the list owner the singleton 0x00794F80 answers, the ring at
// owner+0x30 with its one-entry cache at +0x40, the tag at node+0x08 and the
// standing handle at node+0x20, and 0x00793340 (thiscall, `ret 0x1C`, seven
// stack words) to post. The whole body runs between one take of the guard four
// bytes into 0x009B441C (0x007EC1BD) and one drop of it (0x007EC1C8), with
// InterlockedIncrement/Decrement on 0x009B4438 inside; both exits drop both.
//
// It refuses three ways, and all three answer -1:
//
//   * self+0x1C is not -1 -- something is already in flight on this object.
//     The three words at self+0x100, +0x104 and +0x108 and the two bytes at
//     +0x10C and +0x10D are cleared before the test all the same: the compare
//     at 0x0079EE75 stands above them and the branch at 0x0079EE95 below.
//   * a request tagged 0x756A6F69 is standing with a handle that is not -1;
//   * a request tagged 0x75637265 is standing with a handle that is not -1.
//
// A tag that is not on the list at all is not standing, and the walk that runs
// off the end of the ring falls straight through to the work -- the original
// jumps past its own compare in that case.
//
// The work is two posts built in one 0x60-byte local:
//
//   * 'USERSET0' (0x008B6FEC) carrying the first argument, posted under the
//     tag 0x73656C65 with no callback and no context;
//   * 'NAME' (0x008B4CBC) carrying the first argument again and, when the
//     second argument is a string that is neither null nor empty, 'PASS'
//     (0x008B6D24) carrying it, posted under the tag 0x756A6F69 with the
//     callback 0x0079E080, this object as the context and the third and fourth
//     arguments carried along. That post's answer is what the body answers.
//
// The buffer is emptied twice: once by hand before the first line, and once by
// the single byte 0x0079EF9F writes before the 'NAME' line -- which is what
// makes the second post a fresh text rather than the first one extended.
//
// Before posting, keep the session entry at self+0x10 if that slot is empty
// and drain the pending list.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

unsigned char* Offset(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

// The game's own string, not a copy of it.
const char* Text(unsigned address) {
    const char* place = reinterpret_cast<const char*>(address);
    __asm__("" : "+r"(place));
    return place;
}

using SectionFn = void NFS_THISCALL(void* guard);
using InterlockedFn = long NFS_STDCALL(long* counter);

// 0x00844A50 -- cdecl, four stack words.
using TakeEntryFn = void*(void* session, int index, void* function,
                          void* context);
// 0x0083C880 -- cdecl, (buffer, room, key, value).
// 0x00793340 -- thiscall, seven stack words, `ret 0x1C`.
// 0x00796D30 -- cdecl, no arguments, bare `ret`; answers an object.
using SingletonFn = void*();
// 0x00793B50 -- thiscall, no stack arguments, bare `ret`.
using DrainFn = void NFS_THISCALL(void* self);

constexpr auto kGuard = NFS_DATA_LOCATION(lobbyRequestMutex);
constexpr auto kCounter = NFS_DATA_LOCATION(lobbyRequestCounter);

void Take() {
    ::nfs::thread::SystemMutex::Lock(reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kGuard)));
    ((&::nfs::platform::InterlockedIncrement))(
        reinterpret_cast<long*>(NFS_LOCATION_ADDRESS(kCounter)));
}

void Drop() {
    ((&::nfs::platform::InterlockedDecrement))(
        reinterpret_cast<long*>(NFS_LOCATION_ADDRESS(kCounter)));
    ::nfs::thread::SystemMutex::Unlock(reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kGuard)));
}

void* RequestOwner() { return ::nfs::net::LobbyCore::Global(); }

// The handle of a standing request under this tag, and -1 when there is none.
// A tag that is absent and a tag whose request has no handle yet answer the
// same thing, and the original does not tell them apart either.
int StandingHandle(unsigned tag) {
    void* const owner = RequestOwner();

    void* const cached = At<void*>(owner, 0x40);
    if (cached != nullptr && At<unsigned>(cached, 0x08) == tag) {
        return At<int>(cached, 0x20);
    }

    unsigned char* const head = Offset(owner, 0x30);
    void* node = At<void*>(head, 0x00);
    while (node != head) {
        if (At<unsigned>(node, 0x08) == tag) {
            return At<int>(node, 0x20);
        }
        node = At<void*>(node, 0x00);
    }
    return -1;
}

// One byte, twenty-three words, a word and a byte -- the 0x60 bytes the
// original clears in one `rep stos`. A loop would become a call to memset,
// which the original does not make.
void ClearText(char* text) {
    text[0] = '\0';
    void* to = text + 1;
    unsigned count = 0x17u;
    unsigned value = 0;
    __asm__ __volatile__("rep stosl\n\tstosw\n\tstosb"
                         : "+D"(to), "+c"(count), "+a"(value)
                         :
                         : "memory");
}

}  // namespace

int NFS_THISCALL RequestLogin_79ee50(void* self, const char* name,
                                     const char* password, unsigned first,
                                     unsigned second) {
    Take();

    const int busy = At<int>(self, 0x1c);
    At<int>(self, 0x100) = -1;
    At<int>(self, 0x104) = -1;
    At<int>(self, 0x108) = -1;
    At<unsigned char>(self, 0x10c) = 0u;
    At<unsigned char>(self, 0x10d) = 0u;
    if (busy != -1) {
        Drop();
        return -1;
    }

    if (StandingHandle(0x756a6f69u) != -1) {
        Drop();
        return -1;
    }
    if (StandingHandle(0x75637265u) != -1) {
        Drop();
        return -1;
    }

    if (At<void*>(self, 0x10) == nullptr) {
        void* const session = At<void*>(RequestOwner(), 0x38);
        At<void*>(self, 0x10) = ::nfs::Named<TakeEntryFn>(&::nfs::sweep49::Take_844a50)(session,
            0x18, CodeAddress<void*>(0x0078c110u), self);
    }

    void* const list = ::nfs::Named<SingletonFn>(&::nfs::sweep13::GetSingleton_796d30)();
    ::nfs::Named<DrainFn>(&::nfs::net::DrainList_793b50)(list);

    char text[0x60];
    ClearText(text);

    ::nfs::net::PutEscapedParameter(text, __builtin_bit_cast(int, static_cast<unsigned>(0x60u)), Text(NFS_AT(rdata_008B6FEC)), name);
    ::nfs::net::PendingRequestList::AllocateAndLink(
        RequestOwner(), 0x73656c65u, text, 0u, nullptr, 0u, 0u, 0u);

    text[0] = '\0';
    ::nfs::net::PutEscapedParameter(text, __builtin_bit_cast(int, static_cast<unsigned>(0x60u)), Text(NFS_AT(nameFieldToken)), name);
    if (password != nullptr && password[0] != '\0') {
        ::nfs::net::PutEscapedParameter(text, __builtin_bit_cast(int, static_cast<unsigned>(0x60u)), Text(NFS_AT(rdata_008B6D24)), password);
    }

    const int answer = ::nfs::net::PendingRequestList::AllocateAndLink(
        RequestOwner(), 0x756a6f69u, text, CodeAddress(0x0079e080u), self, first, second, 0u);
    Drop();
    return answer;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0079ee50, nfs::net::RequestLogin_79ee50);
NFS_DIAGNOSTIC_CODE(0x0079ee50, nfs::net::RequestLogin_79ee50);
