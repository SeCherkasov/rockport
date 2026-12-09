#include "game/net/sessions/online_manager_storage.h"
#include "game/net/link/reporting_runtime.h"
#include "game/net/sessions/session_ring_owner.h"
#include "game/thread/system_mutex.h"
#include "platform/threads.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep13 {
}  // namespace nfs::sweep13



// One body: 0x0079F240, the pass that puts the server browser back to nothing.
//
// cdecl, no arguments, a bare `ret`, and it starts by refusing: the counter at
// 0x009B41FC standing at zero or below means there is nothing to take down and
// the body does not even reach the singleton. That refusal is the whole of the
// first four instructions and it is not scaffolding -- both callers
// (0x0079F3E0 and 0x007A12E0) reach it on paths where the browser may never
// have been opened.
//
// The guard is taken only when the singleton behind 0x0079F090 actually holds
// something at +0x00. The original keeps that decision in a byte and tests the
// byte again on the way out rather than re-reading the word, which matters:
// the two words at +0x04 and +0x08 are cleared in between, not the word the
// test looked at, so the two readings would still agree -- but the byte is
// what the original wrote and the shape is kept.
//
// The word at 0x00905DE0 is set to 0xBF800000, which is -1.0f as bits. It is
// written here as a word and read elsewhere as a float, so it goes through
// StoreWordAt rather than through a typed store: at -O3 a plain word store and
// a float load at one address are two accesses of unrelated types and the load
// is free not to see the store.
//
// 0x0078B190 and 0x00735C10 are still the game's and are reached with
// OriginalAt; both are thiscall with two stack words and `ret 0x8`, and both
// have their object put in ecx by the original (0x009B42A4 and 0x009B0FA0).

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

// 0x007EC1BD and 0x007EC1C8 -- thiscall, no stack words. Ours:
// SystemMutex::Lock / SystemMutex::Unlock.
using LockFn = void NFS_THISCALL(void* guard);
// KERNEL32 InterlockedIncrement / InterlockedDecrement through the game's own
// import slots.
using InterlockedFn = long NFS_STDCALL(long* counter);

// 0x0079F090 -- cdecl, no arguments. Ours: nfs::net::ReportingRuntime::Global.
using SingletonFn = void*();
// 0x007940F0 -- cdecl, one stack word. Ours:
// nfs::net::PublishWindow<0x007921D0>.
using PublishFn = void(unsigned kind);
// 0x0078B190 -- thiscall, two stack words, `ret 0x8`. Still the game's.
using ForgetFn = void NFS_THISCALL(void* self, void* record, int flag);
// 0x00735C10 -- thiscall, two stack words, `ret 0x8`. Still the game's.
using ReleaseFn = void NFS_THISCALL(void* self, int slot, int flag);

constexpr auto kGuard = NFS_DATA_LOCATION(bss_009B42B8);
constexpr auto kCounter = NFS_DATA_LOCATION(bss_009B42D4);

constexpr auto kOpenCount = NFS_DATA_LOCATION(bss_009B41FC);
constexpr auto kCurrent = NFS_DATA_LOCATION(bss_009B4218);
constexpr auto kHandleTable = [] { return ::nfs::net::SessionRingOwner::GlobalAddress(); };
constexpr auto kSlotOwner = NFS_DATA_LOCATION(onlineManagerStorage);
constexpr auto kHeldSlot = NFS_DATA_LOCATION(data_00905DE4);

}  // namespace

// 0x0079F240. cdecl, no arguments, plain `ret`.
void ResetBrowserState_79f240() {
    if (Global<int>(NFS_LOCATION_ADDRESS(kOpenCount)) <= 0) {
        return;
    }

    void* const browser = ::nfs::net::ReportingRuntime::Global();

    bool guarded = false;
    if (At<void*>(browser, 0x00) != nullptr) {
        ::nfs::thread::SystemMutex::Lock(reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kGuard)));
        ((&::nfs::platform::InterlockedIncrement))(
            reinterpret_cast<long*>(NFS_LOCATION_ADDRESS(kCounter)));
        guarded = true;
    }

    At<void*>(browser, 0x04) = nullptr;
    At<void*>(browser, 0x08) = nullptr;

    if (guarded) {
        ((&::nfs::platform::InterlockedDecrement))(
            reinterpret_cast<long*>(NFS_LOCATION_ADDRESS(kCounter)));
        ::nfs::thread::SystemMutex::Unlock(reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kGuard)));
    }

    void* const current = Global<void*>(NFS_LOCATION_ADDRESS(kCurrent));
    if (current != nullptr && At<int>(current, 0x88) == 3) {
        ::nfs::CodeAt<PublishFn>(0x007940f0u)(8u);
        ::nfs::CodeAt<ForgetFn>(0x0078b190u)(
            reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kHandleTable)),
            static_cast<unsigned char*>(Global<void*>(NFS_LOCATION_ADDRESS(kCurrent))) + 0x9c, 1);
    }

    const int held = Global<int>(NFS_LOCATION_ADDRESS(kHeldSlot));
    if (held != -1) {
        ::nfs::CodeAt<ReleaseFn>(0x00735c10u)(
            reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kSlotOwner)), held, 0);
    }

    Global<int>(NFS_AT(data_00905DD8)) = -1;
    Global<int>(NFS_AT(data_00905DDC)) = -1;
    Global<int>(NFS_LOCATION_ADDRESS(kHeldSlot)) = -1;
    Global<unsigned short>(NFS_AT(bss_009B41F8)) = 0;
    ::nfs::StoreWordAt(NFS_AT(data_00905DE0), 0xbf800000u);
    NFS_OBJ(bss_009B4210) = 0;
    NFS_OBJ(bss_009B4200) = 0;
    NFS_OBJ(bss_009B4204) = 0;
    NFS_OBJ(bss_009B4208) = 0;
    NFS_OBJ(bss_009B4214) = 0;
    Global<void*>(NFS_LOCATION_ADDRESS(kCurrent)) = nullptr;
    Global<unsigned>(NFS_LOCATION_ADDRESS(kOpenCount)) = 0;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0079f240, nfs::net::ResetBrowserState_79f240);
NFS_DIAGNOSTIC_CODE(0x0079f240, nfs::net::ResetBrowserState_79f240);
