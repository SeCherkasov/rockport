#include "game/net/rooms/request_storage.h"
#include "game/net/rooms/lobbycore.h"
#include "game/net/sessions/session_ring_owner.h"
#include "game/net/rooms/lobby_channel_subscription.h"
#include "game/thread/system_mutex.h"
#include "game/net/sessions/sessionrecords.h"
#include "platform/threads.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {
int NFS_THISCALL QueueSelect_79bd50(void* lobby);;
using QueueSelect_79bd50Fn = int NFS_THISCALL(void* lobby);;
}  // namespace nfs::net

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void* SingletonAt9b4c08();
}  // namespace nfs::frontend
namespace nfs::net {
int NFS_THISCALL Availability_78b260(void* self);
int NFS_THISCALL ResumePeerSession_79e230(void* self);
void NFS_THISCALL BindSearchChannels_79c840(void* self);
}  // namespace nfs::net
namespace nfs::sweep13 {
void* GetSingleton_79bac0();
}  // namespace nfs::sweep13
namespace nfs::sweep49 {
void* Create_844340(int slots);
}  // namespace nfs::sweep49



// 0x0079E610 -- tear the peer session down and, when asked, put the layer back
// the way it was before it started.
//
// thiscall, one stack word, `ret 0x4`. The object arrives in ecx
// (`mov esi,ecx` at 0x0079E611) and the word is read as a single byte at
// [esp+0x8] behind the saved esi (0x0079E646), compared against one; the three
// bytes above it are never looked at.
//
// All of it runs under the lock at 0x009B441C with the counter at 0x009B4438
// held up, and both ends of that pair run whatever the body decides to do.
//
// The byte at +0x71 is what says there is anything to take down. With it set:
//
//   * the session at +0x38, when there is one, is closed through 0x00841400
//     and the object is stepped by 0x0079BD50. The session word itself is not
//     cleared here;
//   * with the argument at one, five things follow in order -- a fresh table
//     of a thousand slots into +0x3C, and four singletons stepped back. The
//     last of them is conditional: the word at +0x12C of the object behind
//     0x0091CF90 is shifted right six and its low bit tested, and the step
//     runs only when that bit is clear;
//   * the byte at +0x71 is cleared either way.
//
// Whether or not any of that ran, the availability at 0x009B42A4 is asked, and
// a zero answer -- and only a zero answer -- sends a rank report with both of
// its words null. The original pushes the same register twice, and that
// register is the zero it just tested.

namespace nfs::net {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The two import slots the counter is stepped through.
using InterlockedFn = long NFS_STDCALL(long*);

inline void CountIn(unsigned cell) {
    ((&::nfs::platform::InterlockedIncrement))(
        reinterpret_cast<long*>(cell));
}

inline void CountOut(unsigned cell) {
    ((&::nfs::platform::InterlockedDecrement))(
        reinterpret_cast<long*>(cell));
}

// 0x007EC1BD / 0x007EC1C8 -- thiscall, no stack words. Ours:
// SystemMutex::Lock, SystemMutex::Unlock.
using LockFn = void NFS_THISCALL(void* guard);
// 0x00841400 -- cdecl, one stack word, plain `ret`. Ours:
// nfs::net::LeaveGame_841400.
using CloseSessionFn = void(void* session);
// 0x0079BD50 -- thiscall, no stack words, plain `ret`. Ours:
// nfs::net::QueueSelect_79bd50.
using StepFn = int NFS_THISCALL(void* self);
// 0x00844340 -- cdecl, one stack word. Ours: nfs::sweep49::Create_844340.
using CreateTableFn = void*(int slots);
// The singleton getters: cdecl, no arguments, plain `ret`.
using SingletonFn = void*();
// 0x0079C840 -- thiscall, no stack words. Ours:
// nfs::net::BindSearchChannels_79c840.
using BindFn = void NFS_THISCALL(void* self);
// 0x0079E230 -- thiscall, no stack words. Ours:
// nfs::net::ResumePeerSession_79e230.
using ResumeFn = int NFS_THISCALL(void* self);
// 0x0078B260 -- thiscall, no stack words. Ours:
// nfs::net::Availability_78b260.
using AvailabilityFn = int NFS_THISCALL(void* self);

constexpr auto kGuard = NFS_DATA_LOCATION(lobbyRequestMutex);
constexpr auto kCounter = NFS_DATA_LOCATION(lobbyRequestCounter);
constexpr auto kAvailability = [] { return ::nfs::net::SessionRingOwner::GlobalAddress(); };
constexpr auto kOwner = NFS_DATA_LOCATION(bss_0091CF90);

}  // namespace

void NFS_THISCALL TearDownPeerSession_79e610(void* self, int full) {
    ::nfs::thread::SystemMutex::Lock(reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kGuard)));
    CountIn(NFS_LOCATION_ADDRESS(kCounter));

    if (At<unsigned char>(self, 0x71) != 0) {
        void* const session = At<void*>(self, 0x38);
        if (session != nullptr) {
            ::nfs::CodeAt<CloseSessionFn>(0x00841400u)(session);
            ::nfs::Named<::nfs::net::QueueSelect_79bd50Fn>(&::nfs::net::QueueSelect_79bd50)(self);
        }

        if (static_cast<unsigned char>(full) == 1) {
            At<void*>(self, 0x3c) =
                ::nfs::Named<CreateTableFn>(&::nfs::sweep49::Create_844340)(0x3e8);

            // Restore roster, callback subscription, and search channels in order.
            ::nfs::net::RosterOwnerPrefix::Listen(
                ::nfs::net::RosterOwnerPrefix::Instance());
            ::nfs::net::LobbyChannelSubscription::Open(
                ::nfs::net::LobbyChannelSubscription::Global());
            ::nfs::Named<BindFn>(&::nfs::net::BindSearchChannels_79c840)(
                ::nfs::Named<SingletonFn>(&::nfs::sweep13::GetSingleton_79bac0)());

            void* const owner = Global<void*>(NFS_LOCATION_ADDRESS(kOwner));
            if (((At<unsigned>(owner, 0x12c) >> 6) & 1u) == 0u) {
                // 0x0078C730 is ours: nfs::frontend::SingletonAt9b4c08.
                ::nfs::Named<ResumeFn>(&::nfs::net::ResumePeerSession_79e230)(
                    ::nfs::Named<SingletonFn>(&::nfs::frontend::SingletonAt9b4c08)());
            }
        }

        At<unsigned char>(self, 0x71) = 0;
    }

    if (::nfs::Named<AvailabilityFn>(&::nfs::net::Availability_78b260)(
            reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kAvailability))) == 0) {
        LobbyCore::ReportRaceRank(static_cast<LobbyCore*>(self), 0, 0);
    }

    CountOut(NFS_LOCATION_ADDRESS(kCounter));
    ::nfs::thread::SystemMutex::Unlock(reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kGuard)));
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0079e610, nfs::net::TearDownPeerSession_79e610);
NFS_DIAGNOSTIC_CODE(0x0079e610, nfs::net::TearDownPeerSession_79e610);
