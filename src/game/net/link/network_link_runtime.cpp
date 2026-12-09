#include "game/net/sessions/online_manager_storage.h"
#include "game/net/sessions/runtime_storage.h"
#include "game/net/link/reporting_runtime.h"
#include "game/net/sessions/session_ring_owner.h"
#include "game/net/transport/callback_registry.h"
#include "game/net/rooms/lobbycore.h"
#include "game/net/link/network_link_runtime.h"
#include "game/net/transport/socket_subsystem.h"
#include "game/thread/event.h"
#include "game/thread/periodic_timer.h"
#include "game/net/legacy/reportingprefix.h"
#include "game/thread/thread_handle.h"
#include "game/thread/thread_launcher.h"
#include "game/thread/system_mutex.h"
#include "game/memory/runtime_memory.h"
#include "platform/threads.h"
#include "platform/clock.h"
#include "core/hook.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend { void NFS_THISCALL Push_56e300(void* self, void* value); }
namespace nfs::world {
void Unload_7361a0();
void NFS_THISCALL Update_761b30(void* self, unsigned char flush);
}
namespace nfs::sweep13 {
}
namespace nfs::sweep04 { void NFS_THISCALL ReleaseLocked_78fdd0(void* self); }
namespace nfs::net {
void* OnceObject_794790();

namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

struct __attribute__((may_alias)) PendingCheck {
    containers::RingLinks links;
    int (*check)(void* context);
    void* context;
};
static_assert(sizeof(PendingCheck) == 0x10 && offsetof(PendingCheck, check) == 0x8);
}  // namespace

// Failure leaves previously created objects in place, exactly as the source.
// The worker's provider context is passed unchanged; its entry reads no words.
bool NetworkLinkRuntime::CreateWorker(void* context) {
    if (::nfs::thread::Event::Create(
            reinterpret_cast<void*>(::nfs::net::kNetworkWorkerStopEvent.Address())) == 0u ||
        ::nfs::thread::Event::Create(
            reinterpret_cast<void*>(::nfs::net::kNetworkWorkerWakeEvent.Address())) == 0u ||
        ::nfs::thread::ThreadLauncher::Launch(
            reinterpret_cast<void*>(NFS_AT(bss_009B40EC)),
            &NetworkLinkRuntime::WorkerEntry, context,
            reinterpret_cast<void*>(NFS_AT(bss_009B5AA8, 0x8)), 0x3800u, 1) == 0u) {
        return false;
    }
    return true;
}

bool NFS_THISCALL NetworkLinkRuntime::Start(OnlineSessionRuntimePrefix* self) {

    auto* const session = static_cast<OnlineSessionRuntimePrefix*>(self);
    if (session->field_04 == 1u) {
        return true;
    }
    session->field_10 = 0u;
    session->field_11 = 0u;
    session->field_12 = 0u;
    SocketSubsystem::Start();
    CallbackRegistry::Poll();
    if (!CreateWorker(self)) {
        return false;
    }
    ::nfs::thread::SystemMutex::Initialize(
        reinterpret_cast<void*>(NFS_AT(bss_009B42B8)));
    ::nfs::net::LobbyCore::Global();
    NFS_OBJ(networkClockEpoch, .ticks) =
        ::nfs::platform::MillisecondTicks();
    ::nfs::thread::PeriodicTimer::AddCallback(&NetworkLinkRuntime::WakeWorker);
    session->field_04 = 1u;
    return true;
}

int NetworkLinkRuntime::WorkerEntry(unsigned) {
    return RunWorker();
}

void NetworkLinkRuntime::WakeWorker() {
    ::nfs::thread::Event::Signal(reinterpret_cast<void*>(::nfs::net::kNetworkWorkerWakeEvent.Address()));
}

void NetworkLinkRuntime::StopWorker() {
    ::nfs::thread::Event::Signal(
        reinterpret_cast<void*>(::nfs::net::kNetworkWorkerStopEvent.Address()));
    ::nfs::thread::Event::Signal(
        reinterpret_cast<void*>(::nfs::net::kNetworkWorkerWakeEvent.Address()));
    ::nfs::thread::ThreadHandle::WaitStopped(
        reinterpret_cast<void*>(NFS_AT(bss_009B40EC)), 0);
    ::nfs::thread::ThreadHandle::TerminateAndClose(
        reinterpret_cast<void*>(NFS_AT(bss_009B40EC)));
    ::nfs::thread::Event::Close(
        reinterpret_cast<void*>(::nfs::net::kNetworkWorkerWakeEvent.Address()));
    ::nfs::thread::Event::Close(
        reinterpret_cast<void*>(::nfs::net::kNetworkWorkerStopEvent.Address()));
}

void NetworkLinkRuntime::ReleaseSessionLinks(OnlineSessionRuntimePrefix* session) {
    unsigned char* const head = reinterpret_cast<unsigned char*>(&session->links_08);
    unsigned char* node = static_cast<unsigned char*>(session->links_08.next);
    while (node != head) {
        unsigned char* const next = At<unsigned char*>(node, 0x0);
        unsigned char* const prev = At<unsigned char*>(node, 0x4);
        At<unsigned char*>(prev, 0x0) = next;
        At<unsigned char*>(next, 0x4) = prev;
        if (node != nullptr) {
            ::nfs::memory::runtime::Release(node);
        }
        node = static_cast<unsigned char*>(session->links_08.next);
    }
}

void NFS_THISCALL NetworkLinkRuntime::Shutdown(OnlineSessionRuntimePrefix* self) {

    auto* const session = static_cast<OnlineSessionRuntimePrefix*>(self);
    if (session->field_04 == 1) {
        ::nfs::thread::PeriodicTimer::RemoveCallback(&NetworkLinkRuntime::WakeWorker);
        StopWorker();
        ResetOnlineState();
        ReleaseSessionLinks(session);
        ::nfs::thread::SystemMutex::Destroy(
            reinterpret_cast<void*>(NFS_AT(bss_009B42B8)));
        SocketSubsystem::Stop();
    }
    session->field_04 = 0;
    ::nfs::frontend::Push_56e300(
        Global<unsigned char*>(NFS_AT(bss_0091CF90)) + 0x134, nullptr);
}

// Tests stop before the first wait; a wake always performs one whole pass,
// without adding a second stop test between the wait and service.
int NetworkLinkRuntime::RunWorker() {

    while (!::nfs::thread::Event::IsSignalled(
        reinterpret_cast<void*>(::nfs::net::kNetworkWorkerStopEvent.Address()))) {
        ::nfs::thread::Event::Wait(
            reinterpret_cast<void*>(::nfs::net::kNetworkWorkerWakeEvent.Address()));
        Service();
    }
    return 0;
}

// Called under the held service mutex/counter, after Dispatch. Read links
// after callbacks and resume from the held predecessor after releasing a node.
void NetworkLinkRuntime::DrainPendingChecks() {
    auto* const ring = reinterpret_cast<containers::RingLinks*>(
        ::nfs::net::SessionRingOwner::GlobalAddress() + offsetof(SessionRingOwner, head));
    for (auto* link = static_cast<containers::RingLinks*>(ring->next); link != ring;
         link = static_cast<containers::RingLinks*>(link->next)) {
        const auto* const node = reinterpret_cast<const volatile PendingCheck*>(link);
        void* const context = node->context;
        if (node->check(context) < 0) {
            auto* const previous = static_cast<containers::RingLinks*>(node->links.previous);
            auto* const next = static_cast<containers::RingLinks*>(node->links.next);
            previous->next = next;
            next->previous = previous;
            ::nfs::memory::runtime::Release(link);
            link = previous;
        }
    }
}

void NetworkLinkRuntime::Service() {

    if (Global<unsigned char>(::nfs::net::SessionRingOwner::GlobalAddress() + offsetof(SessionRingOwner, unk_04)) == 0u) {
        return;
    }
    void* const mutex = reinterpret_cast<void*>(NFS_AT(bss_009B42B8));
    long* const counter = reinterpret_cast<long*>(NFS_AT(bss_009B42D4));
    ::nfs::thread::SystemMutex::Lock(mutex);
    ::nfs::platform::InterlockedIncrement(counter);
    CallbackRegistry::Poll();
    DrainPendingChecks();
    ::nfs::platform::InterlockedDecrement(counter);
    ::nfs::thread::SystemMutex::Unlock(mutex);
    ::nfs::world::Update_761b30(reinterpret_cast<void*>(NFS_AT(onlineManagerStorage)), 1);
    if (Global<int>(NFS_AT(networkUseLobbies)) != 0) {
        LobbyCore::ServiceRequests(::nfs::net::LobbyCore::Global());
    }
}

namespace {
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
// The singleton getters: cdecl, no arguments.
using SingletonFn = void*();
// 0x0078FDD0 -- thiscall, no stack words. Ours:
// nfs::sweep04::ReleaseLocked_78fdd0.
using ReleaseFn = void NFS_THISCALL(void* self);
// 0x0056E300 -- thiscall, one stack word, `ret 0x4`. Ours:
// nfs::frontend::Push_56e300.
using PushFn = void NFS_THISCALL(void* self, void* value);

constexpr auto kGuard = NFS_DATA_LOCATION(bss_009B42B8);
constexpr auto kCounter = NFS_DATA_LOCATION(bss_009B42D4);
constexpr auto kOwner = NFS_DATA_LOCATION(bss_0091CF90);
constexpr auto kLive = NFS_DATA_LOCATION(networkUseLobbies);

}  // namespace

void NetworkLinkRuntime::ClearReportingState() {
    // 0x0079F090 is ours: nfs::net::ReportingRuntime::Global.
    void* const reporter = ::nfs::net::ReportingRuntime::Global();

    bool guarded = false;
    if (static_cast<ReportingRuntimePrefix*>(reporter)->field_00 != nullptr) {
        ::nfs::thread::SystemMutex::Lock(reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kGuard)));
        CountIn(NFS_LOCATION_ADDRESS(kCounter));
        guarded = true;
    }

    static_cast<ReportingRuntimePrefix*>(reporter)->field_04 = nullptr;
    static_cast<ReportingRuntimePrefix*>(reporter)->field_08 = nullptr;

    if (guarded) {
        CountOut(NFS_LOCATION_ADDRESS(kCounter));
        ::nfs::thread::SystemMutex::Unlock(reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kGuard)));
    }

    StopReporting(static_cast<ReportingRuntimePrefix*>(
        ::nfs::net::ReportingRuntime::Global()));

}

void NetworkLinkRuntime::ReleaseLiveSession() {
    if (Global<void*>(NFS_LOCATION_ADDRESS(kLive)) != nullptr) {
        // 0x00794790 is ours: nfs::net::OnceObject_794790.
        ::nfs::Named<ReleaseFn>(&::nfs::sweep04::ReleaseLocked_78fdd0)(
            ::nfs::Named<SingletonFn>(&::nfs::net::OnceObject_794790)());

        // 0x00794F80 is ours: ::nfs::net::LobbyCore::Global.
        void* const device = ::nfs::net::LobbyCore::Global();
        At<void*>(device, 0x44) = nullptr;
        At<void*>(device, 0x48) = nullptr;

        ::nfs::net::NetworkLinkRuntime::StopLobbyServices();
    }

}

void NetworkLinkRuntime::ResetOnlineState() {
    ClearReportingState();

    void* owner = Global<void*>(NFS_LOCATION_ADDRESS(kOwner));
    if (At<int>(owner, 0x19c) >= 1 &&
        ((At<unsigned>(owner, 0x12c) >> 6) & 1u) != 0u &&
        At<unsigned char>(owner, 0x172) != 0) {
        ::nfs::world::Unload_7361a0();
    }

    ReleaseLiveSession();

    ::nfs::net::CallbackRegistry::Poll();

    owner = Global<void*>(NFS_LOCATION_ADDRESS(kOwner));
    if (At<int>(owner, 0x19c) > 1) {
        ::nfs::Named<PushFn>(&::nfs::frontend::Push_56e300)(
            static_cast<unsigned char*>(owner) + 0x134,
            reinterpret_cast<void*>(1));
    }
}


}  // namespace nfs::net

NFS_BIND_CODE(0x00799eb0, nfs::net::NetworkLinkRuntime::Start);
NFS_DIAGNOSTIC_CODE(0x00799eb0, nfs::net::NetworkLinkRuntime::Start);
NFS_BIND_CODE(0x007a0f50, nfs::net::NetworkLinkRuntime::Shutdown);
NFS_DIAGNOSTIC_CODE(0x007a0f50, nfs::net::NetworkLinkRuntime::Shutdown);
NFS_BIND_CODE(0x007976b0, nfs::net::NetworkLinkRuntime::RunWorker);
NFS_DIAGNOSTIC_CODE(0x007976b0, nfs::net::NetworkLinkRuntime::RunWorker);
NFS_BIND_CODE(0x00797610, nfs::net::NetworkLinkRuntime::Service);
NFS_DIAGNOSTIC_CODE(0x00797610, nfs::net::NetworkLinkRuntime::Service);

NFS_BIND_CODE(0x007a00f0, nfs::net::NetworkLinkRuntime::ResetOnlineState);
NFS_DIAGNOSTIC_CODE(0x007a00f0, nfs::net::NetworkLinkRuntime::ResetOnlineState);
