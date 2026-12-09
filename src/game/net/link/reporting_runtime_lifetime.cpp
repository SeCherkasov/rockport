#include "game/init/build_identity.h"
#include "game/net/accounts/persona_record_cache.h"
#include "game/net/link/network_link_runtime.h"
#include "game/net/sessions/reporting_sessions.h"
#include "game/net/sessions/reporting_session.h"
#include "game/thread/system_mutex.h"
#include "platform/threads.h"
#include "game/net/legacy/reportingprefix.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
}  // namespace nfs::net
namespace nfs::str {
int Format(char* destination, const char* format, ...);
}  // namespace nfs::str



// 0x0079F590 -- build the reporting service once and give it its four
// settings.
//
// thiscall, three stack words, `ret 0xC`. The object arrives in ecx
// (`mov esi,ecx` at 0x0079F594) and the three words are read at [esp+0x5C],
// [esp+0x60] and [esp+0x64] behind the frame and the five words of the
// `bSPrintf` call still standing there.
//
// Everything is done under the lock at 0x009B42B8 with the counter at
// 0x009B42D4 held up, and the whole of it is skipped when the object's first
// word is already set (`cmp DWORD PTR [esi],0x0; jne` at 0x0079F5AB) -- the
// lock is still taken and dropped on that path, which is why the guard is
// written inside rather than around it.
//
// The name is built as `%s-%s-%s` from `nfs`, `pc` and `2006` -- the three
// pushes at 0x0079F5B4..0x0079F5BE run backwards -- so it comes out
// `nfs-pc-2006`. It is built in the whole 0x40 bytes of locals, which start
// at [esp+0x4] once esi is saved -- that is what `lea eax,[esp+0x10]` points
// at with three words already pushed.
//
// The service is then created with that name, 0xE4A as its owner word, the
// first stack argument as its count and 0x0079F0E0 as its callback, and kept
// at +0x00. The other two stack words go to +0x04 and +0x08, and +0x0C and
// the byte at +0x10 are cleared.
//
// Four settings follow, each a call to 0x0085CF40 with a four-letter key.
// `time` is the only conditional one: it is set when the word at 0x00926114
// is not zero.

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

inline const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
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
// 0x004647C0 -- bSPrintf. cdecl, variadic. Ours: nfs::str::Format.
using FormatFn = int(char* destination, const char* format, ...);

constexpr auto kGuard = NFS_DATA_LOCATION(bss_009B42B8);
constexpr auto kCounter = NFS_DATA_LOCATION(bss_009B42D4);
constexpr auto kFormat = NFS_DATA_LOCATION(rdata_008B6DC8);   // "%s-%s-%s"
constexpr auto kWithTime = NFS_DATA_LOCATION(bss_00926114);

// The four keys, each four letters read from the top byte down.
constexpr unsigned kTypeKey = 0x74797065u;  // `type`
constexpr unsigned kTimeKey = 0x74696d65u;  // `time`
constexpr unsigned kMwidKey = 0x6d776964u;  // `mwid`
constexpr unsigned kMoutKey = 0x6d6f7574u;  // `mout`

inline void Set(void* service, unsigned key, int value) {
    ReportingSession::SetProperty(static_cast<ReportingSession*>(service), key, value, 0, nullptr);
}

}  // namespace

void NFS_THISCALL NetworkLinkRuntime::StartReporting(ReportingRuntimePrefix* self, int count, int second,
                                                     int third) {
    ::nfs::thread::SystemMutex::Lock(reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kGuard)));
    CountIn(NFS_LOCATION_ADDRESS(kCounter));

    if (At<int>(&static_cast<ReportingRuntimePrefix*>(self)->field_00, 0u) == 0) {
        char name[0x40];
        ::nfs::Named<FormatFn>(&::nfs::str::Format)(name, Text(NFS_LOCATION_ADDRESS(kFormat)),
            ::nfs::init::BuildIdentity::OnlineProductName(),
            ::nfs::init::BuildIdentity::OnlinePlatformName(),
            ::nfs::init::BuildIdentity::OnlineReleaseYear());

        At<int>(&static_cast<ReportingRuntimePrefix*>(self)->field_04, 0u) = second;
        At<int>(&static_cast<ReportingRuntimePrefix*>(self)->field_08, 0u) = third;
        At<int>(&static_cast<ReportingRuntimePrefix*>(self)->field_0c, 0u) = 0;
        static_cast<ReportingRuntimePrefix*>(self)->field_10 = 0;

        void* const service = ReportingSessions::Create(
            name, reinterpret_cast<void*>(0xe4au), count,
            CodeAddress<void*>(0x0079f0e0u), nullptr);
        static_cast<ReportingRuntimePrefix*>(self)->field_00 = service;

        Set(service, kTypeKey, 1);
        if (Global<int>(NFS_LOCATION_ADDRESS(kWithTime)) != 0) {
            Set(static_cast<ReportingRuntimePrefix*>(self)->field_00, kTimeKey, 0x36ee80);
        }
        Set(static_cast<ReportingRuntimePrefix*>(self)->field_00, kMwidKey, 0xf3);
        Set(static_cast<ReportingRuntimePrefix*>(self)->field_00, kMoutKey, 0x10);
    }

    CountOut(NFS_LOCATION_ADDRESS(kCounter));
    ::nfs::thread::SystemMutex::Unlock(reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kGuard)));
}

}  // namespace nfs::net

namespace nfs::net {
}
namespace nfs::sweep13 { void* GetSingleton_796d30(); }
namespace nfs::net {
namespace {
using Shut79d750GetFn = void*();
using Shut79d750PlainFn = void NFS_THISCALL(void* self);
}  // namespace

// 0x0079E100, 93 bytes. Drops the pending request block: under the mutex
// 0x009B42B8 and the counter 0x009B42D4, a set first word is detached from
// the object of 0x00796D30 (0x0079D3F0, thiscall, no words) and freed
// (0x0085D320, cdecl, one word); then the four words and the byte at +0x10
// are cleared. Unlock is a tail `jmp`; callers 0x0079F46F and 0x007A0140
// do not read eax. Thiscall, `ret`.

void NFS_THISCALL NetworkLinkRuntime::StopReporting(ReportingRuntimePrefix* self) {
    void* const guard = reinterpret_cast<void*>(NFS_AT(bss_009B42B8));
    long* const counter = reinterpret_cast<long*>(NFS_AT(bss_009B42D4));
    ::nfs::thread::SystemMutex::Lock(guard);
    ::nfs::platform::InterlockedIncrement(counter);
    if (static_cast<ReportingRuntimePrefix*>(self)->field_00 != nullptr) {
        ::nfs::net::PersonaRecordCache::PublishCeField(static_cast<::nfs::net::PersonaRecordCache::Storage*>(
            ::nfs::Named<Shut79d750GetFn>(&::nfs::sweep13::GetSingleton_796d30)()));
        ReportingSessions::Destroy(static_cast<ReportingRuntimePrefix*>(self)->field_00);
    }
    static_cast<ReportingRuntimePrefix*>(self)->field_00 = nullptr;
    static_cast<ReportingRuntimePrefix*>(self)->field_04 = nullptr;
    static_cast<ReportingRuntimePrefix*>(self)->field_08 = nullptr;
    static_cast<ReportingRuntimePrefix*>(self)->field_0c = 0;
    static_cast<ReportingRuntimePrefix*>(self)->field_10 = 0;
    ::nfs::platform::InterlockedDecrement(counter);
    ::nfs::thread::SystemMutex::Unlock(guard);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0079f590, nfs::net::NetworkLinkRuntime::StartReporting);
NFS_DIAGNOSTIC_CODE(0x0079f590, nfs::net::NetworkLinkRuntime::StartReporting);
NFS_BIND_CODE(0x0079e100, nfs::net::NetworkLinkRuntime::StopReporting);
NFS_DIAGNOSTIC_CODE(0x0079e100, nfs::net::NetworkLinkRuntime::StopReporting);
