#include "game/net/rooms/request_storage.h"
#include "game/frontend/online/online_contact_ui_state.h"
#include "game/frontend/online/session_status.h"
#include "game/net/sessions/document_pending_entries.h"
#include "game/net/sessions/request_completion_session.h"
#include "game/thread/system_mutex.h"
#include "platform/threads.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void* NFS_THISCALL Dispatch_4ae8f0(void* self, int code);
}  // namespace nfs::frontend
namespace nfs::net {
int NFS_THISCALL RemoveNamedEntry_798270(void* self, const char* name);
unsigned Bit9_8371a0(const void* holder);
void* At_8376d0(void* self, int index);
void* Lookup_837690(void* self, void* key);
}  // namespace nfs::net
namespace nfs::sweep04 {
void* GetSingleton_79a9e0();
}  // namespace nfs::sweep04



// 0x0079ACC0 -- 388 bytes, thiscall (`mov ebx,ecx` at 0x0079ACC5), two stack
// words, `ret 0x8` at 0x0079AE41. Neither stack word is ever read; the frame
// is the eight bytes of `sub esp,0x8`, and the `add esp,0x10` at 0x0079AE3E
// takes them off together with the last two pushes.
//
// Caller: 0x0079AE50.
//
// Two passes, and a byte in the frame at [esp+0x14] that says whether the
// first one did anything.
//
// The first walks the holder at this->+0xF8. 0x00838260 answers how many
// entries it has -- zero when the holder itself is absent -- and every index
// goes through five questions before anything happens (0x0079ACF0..0x0079AD3E):
// the holder is still there, [ds:0x91CF90]+0x19C is at least 2, 0x008376D0
// answers an entry for the index, 0x00837240 answers zero on it, 0x008371C0
// answers non-zero and 0x008371A0 answers zero. Only then the byte goes to 1
// and 0x00839770 is told about the entry -- with the 1 that was pushed for
// 0x00837190 still on the stack behind it, which is why the cleanup at
// 0x0079AD5D is 0xC and not 0x8.
//
// The second pass takes at most ten of the singleton 0x0079A9E0 keeps a list
// on. The list sentinel is at singleton+8, and the walk to the n-th link runs
// under the guard at 0x009B441C with the counter at 0x009B4438 stepped around
// it (0x0079AD7F..0x0079ADB3). `sete`/`dec`/`and` at 0x0079ADB8..0x0079ADC0 is
// how the original spells "the sentinel means nothing", and reaching it ends
// the pass, not just the step.
//
// For a link it has, the payload at link+0xC is looked up in the holder by
// 0x00837690; a record that answers zero to 0x00837270 is dropped -- from us
// by 0x0078CBF0 and from the singleton by 0x00798270, which is asked for its
// own copy of the singleton rather than reusing the one already in hand.
//
// The tail: with the byte set, [ds:0x911FA8] is told 0x56; either way bit 3 of
// the word 0x00572E80 keeps goes to the byte's value -- the callee reads it as
// `BYTE PTR [esp+0xc]`, so only the low eight bits of that word matter -- and
// ds:0x91CA90 becomes 1.

namespace nfs::net {
namespace {

// Every one of these but 0x00572E80 is ours already, so they are reached by
// the address the original called, spelled `CodeAt`.
//
// 0x008376D0 -- cdecl, two stack words. nfs::net::At_8376d0.
using EntryAtFn = void*(void* holder, int index);
// 0x00837240 -- cdecl, one stack word. nfs::net::Bit2Of_837240.
// 0x008371A0 -- cdecl, one stack word. nfs::net::Bit9_8371a0.
using Bit9Fn = unsigned(const void* entry);
// 0x00839770 -- cdecl, three stack words. nfs::net::RequestCompletionSession::SendPayloadRequest.
// 0x0079A9E0 -- cdecl, no arguments. nfs::sweep04::GetSingleton_79a9e0.
using SingletonFn = void*();
// 0x007EC1BD / 0x007EC1C8 -- thiscall, no stack words.
// SystemMutex::Lock and SystemMutex::Unlock.
using LockFn = void NFS_THISCALL(void* guard);
// 0x00837690 -- cdecl, two stack words. nfs::net::Lookup_837690.
using LookupFn = void*(void* holder, void* key);
// 0x00837270 -- cdecl, one stack word. nfs::net::ClassOf_837270.
// 0x0078CBF0 -- thiscall, one stack word, `ret 0x4`.
// nfs::net::ShowClearedLine.
using DropHereFn = void NFS_THISCALL(void* self, const char* name);
// 0x00798270 -- thiscall, one stack word, `ret 0x4`.
// nfs::net::RemoveNamedEntry_798270.
using DropThereFn = int NFS_THISCALL(void* self, const char* name);
// 0x004AE8F0 -- thiscall, one stack word, `ret 0x4`.
// nfs::frontend::Dispatch_4ae8f0.
using DispatchFn = void* NFS_THISCALL(void* self, int code);
// 0x00572E80 -- cdecl, two stack words, bare `ret`. Still the game's.

using InterlockedFn = long NFS_STDCALL(long*);

constexpr auto kGuard = NFS_DATA_LOCATION(lobbyRequestMutex);
constexpr auto kCounter = NFS_DATA_LOCATION(lobbyRequestCounter);
constexpr auto kStage = NFS_DATA_LOCATION(bss_0091CF90);
constexpr auto kOwner = NFS_DATA_LOCATION(bss_00911FA8);

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline T Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

void NFS_THISCALL SweepPeerEntries_79acc0(void* self, void*, void*) {
    auto* const holder = At<RequestCompletionSession*>(self, 0xf8);
    const int count =
        holder != nullptr
            ? RequestCompletionSession::CountFlaggedPeers(holder)
            : 0;

    unsigned char touched = 0;

    for (int index = 0; index < count; ++index) {
        void* const held = At<void*>(self, 0xf8);
        if (held == nullptr) { continue; }
        if (At<int>(Global<void*>(NFS_LOCATION_ADDRESS(kStage)), 0x19c) < 2) { continue; }

        auto* const entry = static_cast<DocumentPendingEntries*>(
            ::nfs::Named<EntryAtFn>(&::nfs::net::At_8376d0)(held, index));
        if (entry == nullptr) { continue; }
        if (DocumentPendingEntries::HasHeaderBitTwo(entry) != 0) { continue; }
        if (DocumentPendingEntries::HasRosterFlag18(entry) == 0) { continue; }
        if (::nfs::Named<Bit9Fn>(&::nfs::net::Bit9_8371a0)(entry) != 0) { continue; }

        touched = 1;
        void* const key = const_cast<char*>(DocumentPendingEntries::Name(entry));
        ::nfs::net::RequestCompletionSession::SendPayloadRequest(static_cast<::nfs::net::RequestCompletionSession*>(At<void*>(self, 0xf8)), key,
                                           reinterpret_cast<void*>(1));
    }

    for (int wanted = 0; wanted < 10; ++wanted) {
        void* const singleton = ::nfs::Named<SingletonFn>(&::nfs::sweep04::GetSingleton_79a9e0)();

        ::nfs::thread::SystemMutex::Lock(reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kGuard)));
        ((&::nfs::platform::InterlockedIncrement))(
            reinterpret_cast<long*>(NFS_LOCATION_ADDRESS(kCounter)));

        void* const sentinel = static_cast<unsigned char*>(singleton) + 8;
        void* walk = At<void*>(sentinel, 0);
        if (walk != sentinel) {
            int seen = 0;
            for (;;) {
                if (seen == wanted) { break; }
                walk = At<void*>(walk, 0);
                ++seen;
                if (walk == sentinel) { break; }
            }
        }

        ((&::nfs::platform::InterlockedDecrement))(
            reinterpret_cast<long*>(NFS_LOCATION_ADDRESS(kCounter)));
        ::nfs::thread::SystemMutex::Unlock(reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kGuard)));

        if (walk == sentinel) { break; }

        char* const name = static_cast<char*>(walk) + 0xc;
        void* const record =
            ::nfs::Named<LookupFn>(&::nfs::net::Lookup_837690)(At<void*>(self, 0xf8), name);
        if (record != nullptr &&
            ::nfs::net::DocumentPendingEntries::ReadHeaderClass(static_cast<::nfs::net::DocumentPendingEntries*>(record)) == 0) {
            ::nfs::CodeAt<DropHereFn>(0x0078cbf0u)(self, name);
            ::nfs::Named<DropThereFn>(&::nfs::net::RemoveNamedEntry_798270)(
                ::nfs::Named<SingletonFn>(&::nfs::sweep04::GetSingleton_79a9e0)(), name);
        }
    }

    if (touched != 0) {
        ::nfs::Named<DispatchFn>(&::nfs::frontend::Dispatch_4ae8f0)(Global<void*>(NFS_LOCATION_ADDRESS(kOwner)), 0x56);
    }
    ::nfs::frontend::session_status::SetBit(3, touched);
    ::nfs::frontend::OnlineContactUiState::RefreshPending() = 1;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0079acc0, nfs::net::SweepPeerEntries_79acc0);
NFS_DIAGNOSTIC_CODE(0x0079acc0, nfs::net::SweepPeerEntries_79acc0);
