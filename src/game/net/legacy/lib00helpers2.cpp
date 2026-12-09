#include "game/net/rooms/request_storage.h"
#include "game/string/string.h"
#include "game/net/sessions/session_ring_owner.h"
#include "game/net/rooms/lobbycore.h"
#include "game/net/parameters/parameter_lookup.h"
#include "game/thread/system_mutex.h"
#include "platform/threads.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {
unsigned SelectedWord_835b40(const void* self);;
using SelectedWord_835b40Fn = unsigned(const void* self);;
}  // namespace nfs::net

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
int NFS_THISCALL Availability_78b260(void* self);
}  // namespace nfs::net
namespace nfs::str {
}  // namespace nfs::str



// Disconnect, Flag, Number, Poll, EA library unit 00.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// A thiscall body with no stack words and a bare `ret`.
using Plain7906b0Fn = void NFS_THISCALL(void* self);

}  // namespace

// 0x00835B40: cdecl, one word -- the session's state.
using State792af0Fn = unsigned (void* session);
// 0x00835B20: cdecl, two words.
using Query792af0Fn = int(void* session, int state);
// 0x0078FE30: thiscall, `ret 0x8`.
using Send792af0Fn = unsigned char NFS_THISCALL(void* self, int state,
                                                void* block);

int StateOf_792af0(void* self) {
    void* const session = At<void*>(self, 0x00);
    if (session == nullptr) {
        return -1;
    }
    return ::nfs::Named<::nfs::net::SelectedWord_835b40Fn>(&::nfs::net::SelectedWord_835b40)(session);
}

// 0x00792AF0, 248 bytes. Polls the session at +0x00: state 6 answers 1;
// 0x00835B20 on the state (-1 without a session) answering 2 answers -1,
// answering non-zero on a second ask answers 0. Otherwise, under the lock
// at 0x009B4234, states 1..5 send the block at +0x88, +0xD0, +0x130,
// +0x138 or +0x144 through 0x0078FE30; answers 0 when that said exactly 1
// (or for no send at all: bl starts at 1), else -1 (`dec; neg; sbb` at
// 0x00792BDC). Thiscall, bare `ret`.
int NFS_THISCALL Poll_792af0(void* self) {
    if (::nfs::Named<::nfs::net::SelectedWord_835b40Fn>(&::nfs::net::SelectedWord_835b40)(At<void*>(self, 0x00)) ==
        6) {
        return 1;
    }
    if (::nfs::CodeAt<Query792af0Fn>(0x00835b20u)(
            At<void*>(self, 0x00), StateOf_792af0(self)) == 2) {
        return -1;
    }
    if (::nfs::CodeAt<Query792af0Fn>(0x00835b20u)(
            At<void*>(self, 0x00), StateOf_792af0(self)) != 0) {
        return 0;
    }
    const int state = StateOf_792af0(self);
    void* const mutex = reinterpret_cast<void*>(NFS_AT(bss_009B4234));
    ::nfs::thread::SystemMutex::Lock(mutex);
    unsigned char sent = 1u;
    unsigned offset = 0u;
    switch (state) {
    case 1:
        offset = 0x88u;
        break;
    case 2:
        offset = 0xd0u;
        break;
    case 3:
        offset = 0x130u;
        break;
    case 4:
        offset = 0x138u;
        break;
    case 5:
        offset = 0x144u;
        break;
    default:
        break;
    }
    if (offset != 0u) {
        sent = ::nfs::CodeAt<Send792af0Fn>(0x0078fe30u)(
            self, state, static_cast<char*>(self) + offset);
    }
    ::nfs::thread::SystemMutex::Unlock(mutex);
    return sent == 1u ? 0 : -1;
}

}  // namespace nfs::net

namespace nfs::net {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
// KERNEL32 InterlockedIncrement / InterlockedDecrement import slots.
using Interlocked7906b0Fn = long NFS_STDCALL(long* counter);

}  // namespace

// 0x0078B260: thiscall on 0x009B42A4, no words -- the link availability.
using Availability793510Fn = int NFS_THISCALL(void* self);
// The callback at +0x44 of the owner: cdecl, three words.
using Notify793510Fn = void(int kind, void* message, void* context);

// 0x00793510, 148 bytes. Takes the pair 0x009B441C / 0x009B4438 only when
// the counter is not positive (`jg` at 0x0079351B). A 'disc' message
// (+0x08) clears the owner (0x007932C0) and reports through the owner's
// callback at +0x44 with context +0x48: kind 5 when the link (0x0078B260
// on 0x009B42A4) answers 1, 6 when it answers 3, else whether +0x0C is
// 'down'. Releases what it took. Cdecl, bare `ret`.
void Disconnect_793510(void* message, void* owner) {
    long* const counter = reinterpret_cast<long*>(NFS_AT(lobbyRequestCounter));
    void* const mutex = reinterpret_cast<void*>(NFS_AT(lobbyRequestMutex));
    bool held = false;
    if (Global<int>(NFS_AT(lobbyRequestCounter)) <= 0) {
        ::nfs::thread::SystemMutex::Lock(mutex);
        ::nfs::platform::InterlockedIncrement(counter);
        held = true;
    }
    if (At<unsigned>(message, 0x08) == 0x64697363u) {
        ::nfs::net::LobbyCore::ClearRequests(static_cast<::nfs::net::LobbyCore*>(owner));
        const int link = ::nfs::Named<Availability793510Fn>(&::nfs::net::Availability_78b260)(
            reinterpret_cast<void*>(::nfs::net::SessionRingOwner::GlobalAddress()));
        int kind = At<unsigned>(message, 0x0c) == 0x646f776eu ? 1 : 0;
        if (link == 1) {
            kind = 5;
        } else if (link == 3) {
            kind = 6;
        }
        At<Notify793510Fn*>(owner, 0x44)(kind, message,
                                         At<void*>(owner, 0x48));
    }
    if (held) {
        ::nfs::platform::InterlockedDecrement(counter);
        ::nfs::thread::SystemMutex::Unlock(mutex);
    }
}

}  // namespace nfs::net

namespace nfs::net {
// 0x0078BE70: thiscall, `ret 0x4` -- the record of a name, or null.
using Find7937e0Fn = char* NFS_THISCALL(void* self, const char* name);

// Under the pair 0x009B441C / 0x009B4438: the numeric field `field` of the
// named record's text (+0x1C), or `fallback` when there is no record.
[[gnu::always_inline]] inline int FieldOf_7937e0(
    void* self, const char* name, unsigned field,
    int fallback, int missing) {
    void* const mutex = reinterpret_cast<void*>(NFS_AT(lobbyRequestMutex));
    long* const counter = reinterpret_cast<long*>(NFS_AT(lobbyRequestCounter));
    ::nfs::thread::SystemMutex::Lock(mutex);
    ::nfs::platform::InterlockedIncrement(counter);
    char* const record =
        ::nfs::CodeAt<Find7937e0Fn>(0x0078be70u)(self, name);
    int answer = missing;
    if (record != nullptr) {
        const char* const pulled =
            ::nfs::net::ParameterLookup::Find(record + 0x1c, reinterpret_cast<const char*>(field));
        answer = ::nfs::str::ParseInt(pulled, fallback);
    }
    ::nfs::platform::InterlockedDecrement(counter);
    ::nfs::thread::SystemMutex::Unlock(mutex);
    return answer;
}

// 0x007937E0, 104 bytes. Whether the named record's field 0x008B6CB4 is
// non-zero (fallback 0; no record -- false). Thiscall, `ret 0x4`.
bool NFS_THISCALL Flag_7937e0(void* self, const char* name) {
    return FieldOf_7937e0(self, name, NFS_AT(rdata_008B6CAC, 0x8), 0, 0) != 0;
}

// 0x007938A0, 100 bytes. The named record's field 0x008B6CBC (fallback
// -1; no record -- -1). Thiscall, `ret 0x4`.
int NFS_THISCALL Number_7938a0(void* self, const char* name) {
    return FieldOf_7937e0(self, name, NFS_AT(rdata_008B6CAC, 0x10), -1, -1);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00792af0, nfs::net::Poll_792af0);
NFS_DIAGNOSTIC_CODE(0x00792af0, nfs::net::Poll_792af0);
NFS_BIND_CODE(0x00793510, nfs::net::Disconnect_793510);
NFS_DIAGNOSTIC_CODE(0x00793510, nfs::net::Disconnect_793510);
NFS_BIND_CODE(0x007937e0, nfs::net::Flag_7937e0);
NFS_DIAGNOSTIC_CODE(0x007937e0, nfs::net::Flag_7937e0);
NFS_BIND_CODE(0x007938a0, nfs::net::Number_7938a0);
NFS_DIAGNOSTIC_CODE(0x007938a0, nfs::net::Number_7938a0);
