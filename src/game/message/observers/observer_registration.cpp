#include "game/message/observers/observer_registration.h"

#include "core/original.h"
#include "core/hook.h"
#include "game/memory/legacy/memory.h"
#include "game/message/observer_slots.h"
#include "game/message/observers/observer_list.h"

namespace nfs::sweep23 {
unsigned long long NFS_STDCALL InterleaveBits_654990(unsigned first,
                                                   unsigned second);
}

namespace nfs::message {

// 0x00665390. The handler is captured before any allocation or table mutation.
unsigned Subscribe(Subscription& entry, unsigned port) {
    const unsigned handler = entry.handler;
    if (handler == 0) return 0;

    struct Registration {
        ObserverSlotTable* owner;
        ObserverList* listeners = nullptr;
        void* allocation = nullptr;
    } registration{ObserverSlots()};
    const unsigned long long key = sweep23::InterleaveBits_654990(port, entry.eventId);
    const unsigned low = static_cast<unsigned>(key);
    const unsigned high = static_cast<unsigned>(key >> 32);
    registration.listeners = registration.owner->FindListeners(low, high);
    if (registration.listeners == nullptr) {
        // The old E+4 publication preceded construction. Its outer unwind
        // action, 0x00649e90, is empty; only Construct owns storage cleanup.
        registration.allocation = memory::PoolAlloc(sizeof(ObserverList), nullptr);
        if (registration.allocation != nullptr) {
            registration.listeners = ObserverList::Construct(registration.allocation);
        }
        registration.owner = ObserverSlots();
        registration.owner->InsertListeners(low, high, registration.listeners);
        registration.owner = ObserverSlots();
    }
    // The former stack word stored at node+0x24 has no owner consumer. Keep
    // the opaque field zero instead of reproducing an uninitialized read.
    registration.owner->PublishHandler(handler, low, high, registration.listeners, 0u);
    registration.listeners->Register(entry);
    return handler;
}

}  // namespace nfs::message

namespace nfs::message {

// 0x00665390: subscription in ECX, one port word, full handler result, ret 4.
unsigned NFS_THISCALL Subscribe_665390(void* self, unsigned port) {
    return Subscribe(*static_cast<Subscription*>(self), port);
}

}  // namespace nfs::message

NFS_BIND_CODE(0x00665390, nfs::message::Subscribe_665390);
NFS_DIAGNOSTIC_CODE(0x00665390, nfs::message::Subscribe_665390);
