#include "game/world/events/world_event_queue.h"
#include "core/opaque.h"
#include "game/containers/linked_list.h"
#include "game/runtime/exit_registry.h"
#include "game/memory/pools/slotpool_manager.h"
#include "game/memory/pools/objpool.h"
#include "game/time/clock.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/world/original_data/objects.h"

#include <cstddef>

namespace nfs::memory {
void* OpenNamedPool_4662e0(unsigned stride, unsigned count, const char* name, unsigned flags);
}
namespace nfs::world {
namespace {
struct __attribute__((may_alias)) EventLinks {
    EventLinks* next;
    EventLinks* previous;
};
struct __attribute__((may_alias)) PendingEvent {
    EventLinks links;
    unsigned references;
    unsigned mask;
};
using ListenerCallback = void(PendingEvent*);
struct __attribute__((may_alias)) EventListener {
    EventLinks links;
    ListenerCallback* callback;
    unsigned mask;
    unsigned unk_10;
    float elapsedSeconds;
};
static_assert(sizeof(EventLinks) == 8);
static_assert(offsetof(PendingEvent, references) == 8);
static_assert(offsetof(PendingEvent, mask) == 0xc);
static_assert(offsetof(EventListener, callback) == 8);
static_assert(offsetof(EventListener, mask) == 0xc);
static_assert(offsetof(EventListener, elapsedSeconds) == 0x14);
static_assert(sizeof(EventListener) == 0x18);

template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
volatile EventLinks& Links(EventLinks* link) { return *link; }
EventLinks* PendingHead() {
    return reinterpret_cast<EventLinks*>(NFS_AT_INT(bss_009AA4AC));
}
EventLinks* ListenerHead() {
    return reinterpret_cast<EventLinks*>(NFS_AT_INT(bss_009A3B30));
}
// The pending entry is also used with the two native stack-local rings.
containers::RingLinks* NFS_THISCALL ReleasePendingEvents(void* storage) {
    auto* const ring = static_cast<containers::RingLinks*>(storage);
    ring->ClearPooled(OpaqueAt<memory::ObjPool*>(NFS_AT(bss_009A3AC4)));
    return ring;
}

containers::RingLinks* NFS_THISCALL ReleaseEventListeners(void* storage) {
    auto* const ring = static_cast<containers::RingLinks*>(storage);
    ring->ClearPooled(OpaqueAt<memory::ObjPool*>(NFS_AT(bss_009A3AC8)));
    return ring;
}

void ReleasePendingEventQueue() { ReleasePendingEvents(PendingHead()); }
void ReleaseWorldEventListeners() { ReleaseEventListeners(ListenerHead()); }

int InitializeWorldEventListeners() {
    containers::RingLinks::InitializeSentinel(
        reinterpret_cast<containers::RingLinks*>(ListenerHead()));
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseWorldEventListeners);
}

int InitializePendingEventQueue() {
    containers::RingLinks::InitializeSentinel(
        reinterpret_cast<containers::RingLinks*>(PendingHead()));
    return runtime::ExitRegistry::RegisterAtExit(&ReleasePendingEventQueue);
}

void Unlink(EventLinks* node) {
    auto* const next = Links(node).next;
    auto* const previous = Links(node).previous;
    Links(previous).next = next;
    Links(next).previous = previous;
}
void FreeEvent(EventLinks* event) {
    memory::ObjPool::ReleaseObjectTo(Global<memory::ObjPool*>(NFS_AT_INT(bss_009A3AC4)), event);
}

// The two local sentinels own any nodes still attached at their cleanup credit.
class EventRing {
public:
    EventRing() { head_.next = &head_; head_.previous = &head_; }
    EventLinks* Head() { return &head_; }
    void Append(EventLinks* node) {
        auto* const tail = Links(&head_).previous;
        Links(tail).next = node;
        Links(&head_).previous = node;
        Links(node).previous = tail;
        Links(node).next = &head_;
    }
    void MoveToPending(bool spawned) {
        auto* const pending = PendingHead();
        for (auto* node = Links(&head_).next; node != &head_;
             node = Links(&head_).next) {
            Unlink(node);
            auto* const tail = Links(pending).previous;
            Links(tail).next = node;
            Links(pending).previous = node;
            // The two native splice loops publish these last two words in
            // opposite orders. Preserve them without assuming disjoint links.
            if (spawned) {
                Links(node).next = pending;
                Links(node).previous = tail;
            } else {
                Links(node).previous = tail;
                Links(node).next = pending;
            }
        }
    }
    void Clear() {
        for (auto* node = Links(&head_).next; node != &head_;
             node = Links(&head_).next) {
            Unlink(node);
            FreeEvent(node);
        }
    }
private:
    EventLinks head_;
};

struct DeliveryPass {
    EventRing spawned;  // Native first construction: cleanup state 0.
    EventRing deferred; // Native second construction: cleanup state 1.

    static void ClearDeferred(void* payload) {
        static_cast<DeliveryPass*>(payload)->deferred.Clear();
    }
    static void ClearSpawned(void* payload) {
        static_cast<DeliveryPass*>(payload)->spawned.Clear();
    }
    static void ReleaseHeads(void* payload) {
        // RunWithRuntimeCleanup also cleans on success. Empty normal-path rings
        // are intentional; if deferred cleanup throws, spawned still unwinds.
        platform::RunWithRuntimeCleanup(ClearDeferred, ClearSpawned, payload);
    }
    static void Deliver(void* payload) {
        static_cast<DeliveryPass*>(payload)->Run();
    }
    void Run() {
        EventLinks* node = Links(PendingHead()).next;
        Global<EventLinks*>(NFS_AT_INT(data_009031F4)) = spawned.Head();
        while (node != PendingHead()) {
            auto* const event = reinterpret_cast<PendingEvent*>(node);
            EventLinks* successor = Links(node).next;
            EventLinks* listener = Links(ListenerHead()).next;
            unsigned mask = static_cast<volatile PendingEvent&>(*event).mask;
            // All three are native held values across listener callbacks.
            __asm__ volatile("" : "+r"(node), "+r"(successor), "+r"(mask) : : "memory");
            Global<PendingEvent*>(NFS_AT_INT(bss_009A3ACC)) = event;
            while (listener != ListenerHead()) {
                auto& fields = *reinterpret_cast<volatile EventListener*>(listener);
                if ((fields.mask & mask) != 0) {
                    __asm__ volatile("" : "+r"(listener) : : "memory");
                    const unsigned started = time::ReadTicker();
                    fields.callback(event);
                    const unsigned finished = time::ReadTicker();
                    const long double spent = time::TickerDifference_45ce70(started, finished);
                    fields.elapsedSeconds = static_cast<float>(spent + fields.elapsedSeconds);
                }
                listener = Links(listener).next;
            }
            Global<PendingEvent*>(NFS_AT_INT(bss_009A3ACC)) = nullptr;
            Unlink(node);
            if (static_cast<volatile PendingEvent&>(*event).references == 0)
                FreeEvent(node);
            else
                deferred.Append(node);
            node = successor;
        }
        deferred.MoveToPending(false);
        spawned.MoveToPending(true);
        // Like native, restore the destination only on successful delivery.
        Global<EventLinks*>(NFS_AT_INT(data_009031F4)) = PendingHead();
    }
};
}  // namespace

void WorldEventQueue::InitializePools() {
    Global<void*>(NFS_AT_INT(bss_009A3AC4)) = memory::OpenNamedPool_4662e0(
        0x24, 0x3c, reinterpret_cast<const char*>(NFS_AT_INT(rdata_008B2A8C)), 0);
    Global<void*>(NFS_AT_INT(bss_009A3AC8)) = memory::OpenNamedPool_4662e0(
        0x18, 0x14, reinterpret_cast<const char*>(NFS_AT_INT(rdata_008B2A74)), 0);
}
void WorldEventQueue::ShutdownPools() {
    void* const events = Global<void*>(NFS_AT_INT(bss_009A3AC4));
    if (events) ::nfs::memory::SlotPoolManager::DestroyCurrent(events);
    // This second pool is loaded after releasing the first, not snapshotted.
    void* const listeners = Global<void*>(NFS_AT_INT(bss_009A3AC8));
    if (listeners) ::nfs::memory::SlotPoolManager::DestroyCurrent(listeners);
    // Native leaves both globals unchanged, including their stale values.
}
void WorldEventQueue::DispatchPending() {
    DeliveryPass pass;
    platform::RunWithRuntimeCleanup(DeliveryPass::Deliver, DeliveryPass::ReleaseHeads, &pass);
}
}  // namespace nfs::world

NFS_BIND_CODE(0x00725700, nfs::world::WorldEventQueue::InitializePools);
NFS_DIAGNOSTIC_CODE(0x00725700, nfs::world::WorldEventQueue::InitializePools);
NFS_BIND_CODE(0x00725730, nfs::world::WorldEventQueue::ShutdownPools);
NFS_DIAGNOSTIC_CODE(0x00725730, nfs::world::WorldEventQueue::ShutdownPools);
NFS_BIND_CODE(0x0072e0c0, nfs::world::WorldEventQueue::DispatchPending);
NFS_DIAGNOSTIC_CODE(0x0072e0c0, nfs::world::WorldEventQueue::DispatchPending);
NFS_BIND_CODE(0x0072d040, nfs::world::ReleaseEventListeners);
NFS_DIAGNOSTIC_CODE(0x0072d040, nfs::world::ReleaseEventListeners);
NFS_BIND_CODE(0x0072d080, nfs::world::ReleasePendingEvents);
NFS_DIAGNOSTIC_CODE(0x0072d080, nfs::world::ReleasePendingEvents);
NFS_BIND_CODE(0x0088b350, nfs::world::InitializeWorldEventListeners);
NFS_DIAGNOSTIC_CODE(0x0088b350, nfs::world::InitializeWorldEventListeners);
NFS_BIND_CODE(0x0088b370, nfs::world::InitializePendingEventQueue);
NFS_DIAGNOSTIC_CODE(0x0088b370, nfs::world::InitializePendingEventQueue);
