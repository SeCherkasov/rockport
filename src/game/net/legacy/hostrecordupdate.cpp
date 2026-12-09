#include "game/net/sessions/reporting_session_roster.h"
#include "game/net/accounts/persona_record_cache.h"
#include "game/net/sessions/reporting_sessions.h"
#include "game/frontend/online/selected_identity_storage.h"
#include "game/thread/system_mutex.h"
#include "platform/threads.h"
#include "game/net/legacy/reportingprefix.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
void NFS_THISCALL CountThrees_78c490(void* self);
void NFS_THISCALL DrainIfFilled_78c580(void* self);
}  // namespace nfs::net
namespace nfs::str {
int Compare(const char* left, const char* right);
}  // namespace nfs::str
namespace nfs::sweep13 {
void* GetSingleton_796d30();
}  // namespace nfs::sweep13



// One body: 0x0079E160, the notice that a name has changed and the table has
// to be brought back in line with it.
//
// thiscall, one stack word, `ret 0x4`. The body opens on `mov esi,ecx` and
// refuses outright when the object it hangs on -- the word at +0x00 -- is not
// there yet; that refusal is taken *before* the guard, which is why it is
// written first here too.
//
// The guard is the pair the peer table shares: the critical section four bytes
// into 0x009B42B8 and the counter at 0x009B42D4. Both are dropped on all three
// ways out below the refusal.
//
// The table is 0x190 bytes into the owner, which is what 0x0085CE00 answers,
// and the name it carries for itself sits another 0x50 on. Two comparisons
// decide what happens:
//
//   * the name is the one the global at 0x0091CF90 + 0x134 answers for -- that
//     is, ours -- or it is the table's own name: the object at +0x00 is left
//     alone and only 0x0078C580 runs;
//   * anything else: the record of that name is taken out of the owner's table
//     by 0x0085CD00, the browser singleton is refreshed through 0x0079D3F0,
//     and 0x0078C490 runs instead.
//
// Both comparisons put the argument first and the other name second, which is
// the order of the pushes at 0x0079E1C4 and 0x0079E1DE.
//
// 0x0085CD00 and 0x0079D3F0 are still the game's; the rest of the calls are
// ours and go through CodeAt.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

void* Offset(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

// 0x007EC1BD and 0x007EC1C8 -- thiscall, no stack words. Ours:
// SystemMutex::Lock / SystemMutex::Unlock.
using LockFn = void NFS_THISCALL(void* guard);
// KERNEL32 InterlockedIncrement / InterlockedDecrement through the game's own
// import slots.
using InterlockedFn = long NFS_STDCALL(long* counter);

// 0x00460D20 -- bStrCmp, cdecl, two stack words. Ours: nfs::str::Compare.
using StrCmpFn = int(const char* left, const char* right);
// 0x0078C580 -- thiscall, no stack words, `ret`. Ours:
// nfs::net::DrainIfFilled_78c580.
using DrainFn = void NFS_THISCALL(void* self);
// 0x0078C490 -- thiscall, no stack words, `ret`. Ours:
// nfs::net::CountThrees_78c490.
using CountFn = void NFS_THISCALL(void* self);
// 0x0079D3F0 -- thiscall, no stack words, `ret`. Still the game's.
using RefreshFn = void NFS_THISCALL(void* self);
// 0x00796D30 -- cdecl, no arguments. Ours: nfs::sweep13::GetSingleton_796d30.
using SingletonFn = void*();

constexpr auto kGlobalState = NFS_DATA_LOCATION(bss_0091CF90);
constexpr auto kGuard = NFS_DATA_LOCATION(bss_009B42B8);
constexpr auto kCounter = NFS_DATA_LOCATION(bss_009B42D4);

}  // namespace

// 0x0079E160. thiscall, one stack word, `ret 0x4`.
void NFS_THISCALL RefreshForName_79e160(void* self, const char* name) {
    void* const owner = static_cast<ReportingRuntimePrefix*>(self)->field_00;
    if (owner == nullptr) {
        return;
    }

    ::nfs::thread::SystemMutex::Lock(reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kGuard)));
    ((&::nfs::platform::InterlockedIncrement))(
        reinterpret_cast<long*>(NFS_LOCATION_ADDRESS(kCounter)));

    unsigned char* const table = reinterpret_cast<unsigned char*>(
        ReportingSessionRoster::LocateTable(static_cast<ReportingRuntimePrefix*>(self)->field_00));
    if (table != nullptr) {
        const char* const member = ::nfs::frontend::SelectedIdentityStorage(
            Offset(Global<void*>(NFS_LOCATION_ADDRESS(kGlobalState)), 0x134));

        if (::nfs::Named<StrCmpFn>(&::nfs::str::Compare)(name, member) == 0 ||
            ::nfs::Named<StrCmpFn>(&::nfs::str::Compare)(
                name, reinterpret_cast<const char*>(table + 0x50)) == 0) {
            ::nfs::Named<DrainFn>(&::nfs::net::DrainIfFilled_78c580)(self);
        } else {
            ReportingSessions::DropPeer(
                static_cast<unsigned char*>(static_cast<ReportingRuntimePrefix*>(self)->field_00),
                name, 0);
            ::nfs::net::PersonaRecordCache::PublishCeField(static_cast<::nfs::net::PersonaRecordCache::Storage*>(
                ::nfs::Named<SingletonFn>(&::nfs::sweep13::GetSingleton_796d30)()));
            ::nfs::Named<CountFn>(&::nfs::net::CountThrees_78c490)(self);
        }
    }

    ((&::nfs::platform::InterlockedDecrement))(
        reinterpret_cast<long*>(NFS_LOCATION_ADDRESS(kCounter)));
    ::nfs::thread::SystemMutex::Unlock(reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kGuard)));
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0079e160, nfs::net::RefreshForName_79e160);
NFS_DIAGNOSTIC_CODE(0x0079e160, nfs::net::RefreshForName_79e160);
