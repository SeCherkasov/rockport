#include "game/net/sessions/online_manager_storage.h"
#include "game/net/sessions/state_publication.h"
#include "game/time/clock.h"
#include "game/net/rooms/lobbycore.h"
#include "game/net/legacy/bitstreamrecord.h"
#include "game/net/legacy/onlinemanager.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
int SessionNumber_840aa0(const void* session, unsigned key);
void NFS_THISCALL Signal_7412d0(void* self);
}  // namespace nfs::net
namespace nfs::race {
void NFS_THISCALL StartClock_735960(void* self, unsigned first, float lead, float limit, unsigned tag);
}  // namespace nfs::race
namespace nfs::time {
}  // namespace nfs::time


// 0x007974F0 -- read one thirty-two bit code out of a packet and act on it.
//
// cdecl, one stack word, plain `ret`. The opening `push ecx` reserves the
// four-byte slot the code is read into, so the argument sits at [esp+0x8]
// (0x007974F1) rather than [esp+0x4]; the slot itself is cleared at
// 0x007974FC before the read. The only caller, 0x0079F720 at 0x0079F866,
// pushes the address of its own stack buffer and does `add esp,0x4` with no
// look at eax, so the body answers nothing.
//
// The code is published to 0x009B420C as it stands (0x0079750C) and then
// dispatched by the subtract chain at 0x00797511: three, six, seven, and
// anything else does nothing at all.
//
//   3 -- the collector at 0x009B0FA0 is asked for its byte at +0x111. With
//        that byte clear and the counter at 0x009B41FC still under four, the
//        collector is advanced (0x007412D0) and code four is announced;
//        otherwise 0x00735750 runs on it, which does nothing. The `jne` at
//        0x0079756C and the `jge` at 0x00797575 both land on the same arm, so
//        the two refusals are one branch.
//
//   6 -- the session record at +0x38 of the singleton is asked for its `mits`
//        number, and the collector's clock is started with that number plus
//        two as its tag. Both float words pushed at 0x00797544 and 0x00797549
//        are 0x40000000, which is 2.0f.
//
//   7 -- code seven is announced and nothing else happens.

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

// 0x00794F80 -- cdecl, no arguments. Ours: ::nfs::net::LobbyCore::Global.
// 0x00840AA0 -- cdecl, two stack words. Ours, in net/sessionnumber.cpp.
using SessionNumberFn = int(const void* session, unsigned key);
// 0x0045CE40 -- Timer_Read, cdecl, no arguments. Ours, in
// time/perfcounter.cpp. The two words pushed above the `call` at 0x0079754E
// belong to 0x00735960, not to it.
// 0x00735960 -- thiscall, four stack words, `ret 0x10`. Ours, in
// race/session.cpp.
using StartClockFn = void NFS_THISCALL(void* self, unsigned first, float lead,
                                       float limit, unsigned tag);
// 0x007357A0 -- thiscall, no stack words: the byte at +0x111. Ours.
// 0x007412D0 -- thiscall, no stack words. Ours, in net/stagesignal.cpp; the
// original ends in a tail jump and its own `add esp,0x4` takes back the slot
// its `push ecx` made.
using AdvanceFn = void NFS_THISCALL(void* self);
// 0x00735750 -- thiscall, no stack words, and it does nothing. Ours.

constexpr auto kCollector = NFS_DATA_LOCATION(onlineManagerStorage);
constexpr auto kLastCode = NFS_DATA_LOCATION(bss_009B420C);
constexpr auto kCounter = NFS_DATA_LOCATION(bss_009B41FC);
// The four letters of the key pushed at 0x00797532, spelled `stim` from the
// top byte down.
constexpr unsigned kMitsKey = 0x7374696du;

}  // namespace

void DispatchStreamCode_7974f0(void* stream) {
    unsigned code = 0u;
    ::nfs::net::BitStreamRecord::Read(stream, &code, 0x20);
    Global<unsigned>(NFS_LOCATION_ADDRESS(kLastCode)) = code;

    if (code == 3u) {
        auto* const collector = reinterpret_cast<OnlineManager*>(NFS_LOCATION_ADDRESS(kCollector));
        if (OnlineManager::ReadEntriesFlag(collector) == 0u &&
            Global<int>(NFS_LOCATION_ADDRESS(kCounter)) < 4) {
            ::nfs::Named<AdvanceFn>(&::nfs::net::Signal_7412d0)(collector);
            PublishBrowserState(4);
        }
        return;
    }

    if (code == 6u) {
        void* const session =
            At<void*>(::nfs::net::LobbyCore::Global(), 0x38);
        const int number =
            ::nfs::Named<SessionNumberFn>(&::nfs::net::SessionNumber_840aa0)(session, kMitsKey);
        ::nfs::Named<StartClockFn>(&::nfs::race::StartClock_735960)(
            reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kCollector)),
            ::nfs::time::ReadTicker(), 2.0f, 2.0f,
            static_cast<unsigned>(number + 2));
        return;
    }

    if (code == 7u) {
        PublishBrowserState(7);
    }
}

}  // namespace nfs::net

NFS_BIND_CODE(0x007974f0, nfs::net::DispatchStreamCode_7974f0);
NFS_DIAGNOSTIC_CODE(0x007974f0, nfs::net::DispatchStreamCode_7974f0);
