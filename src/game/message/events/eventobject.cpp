#include "game/lua/bindings/registry_lifecycle.h"
#include "game/lua/runtime/lua_runtime.h"
#include "game/memory/scalar_deleting_storage.h"
#include "game/sim/registered_interface.h"
#include "game/lua/state/value_stack.h"
#include "game/message/events/event_object.h"
#include "game/message/events/dispatcher.h"

#include "core/hook.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/message/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include <new>

namespace nfs::message {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

unsigned BaseVtable() {
    return NFS_AT(sharedUnitAndBaseInterface,
                  __builtin_offsetof(::nfs::copy::SharedUnitAndBaseInterface, deleteCallback));
}

unsigned EventVtable() {
    return NFS_AT(rdata_008A381C, 0x14);
}

void RemoveInterface(EventObject& event) {
    // Fetch the registry before changing the table, as 5daf0d/5daf16 do.
    sim::InterfaceRegistry* const interfaces = event.interfaces;
    event.vtable = BaseVtable();
    interfaces->Remove(&event);
}

enum class CleanupStage { None, Storage, Base };
struct EventCleanup {
    EventObject* event;
    // The native cleanup funclet reads this state outside C++ control flow.
    volatile CleanupStage stage = CleanupStage::None;
};

void CleanupEventBases(void* payload) {
    auto& cleanup = *static_cast<EventCleanup*>(payload);
    if (cleanup.stage == CleanupStage::Base) {
        cleanup.stage = CleanupStage::Storage;
        RemoveInterface(*cleanup.event);
    }
    if (cleanup.stage == CleanupStage::Storage) {
        cleanup.stage = CleanupStage::None;
        cleanup.event->interfaceStorage.Release();
    }
}
}  // namespace

EventObject* EventObject::Construct(void* storage, unsigned kind,
                                     unsigned payload, unsigned handler) {
    auto* const event = new (storage) EventObject;
    struct Construction {
        EventCleanup cleanup;
        unsigned kind;
        unsigned payload;
        unsigned handler;
    } construction{{event}, kind, payload, handler};
    platform::RunWithRuntimeCleanup(
        [](void* payload) {
            auto& operation = *static_cast<Construction*>(payload);
            EventObject& event = *operation.cleanup.event;
            sim::InterfaceRegistry::Initialize(&event.interfaceStorage, 1);
            // The map constructor owns failure until it has returned.
            operation.cleanup.stage = CleanupStage::Storage;
            event.vtable = BaseVtable();
            event.interfaces = &event.interfaceStorage;
            event.interfaces->Insert(
                sim::RegisteredInterface::Key<sim::RegisteredInterface::Kind::EventObject>(), &event);
            // Native state 1 owns the completed base as well as its map.
            operation.cleanup.stage = CleanupStage::Base;
            event.vtable = EventVtable();
            event.kind = operation.kind;
            event.payload = operation.payload;
            event.handler = operation.handler;
            event.luaStackUsed = 0;
            event.luaState = nullptr;
            event.listener = nullptr;
            event.unk_30 = 0;
            lua::LuaRuntime::Current()->Retain();
            operation.cleanup.stage = CleanupStage::None;
        },
        [](void* payload) {
            CleanupEventBases(&static_cast<Construction*>(payload)->cleanup);
        },
        &construction);
    return event;
}

void EventObject::Release() {
    EventCleanup cleanup{this, CleanupStage::Base};
    platform::RunWithRuntimeCleanup(
        [](void* payload) {
            auto& cleanup = *static_cast<EventCleanup*>(payload);
            EventObject& event = *cleanup.event;
            event.vtable = EventVtable();
            if (event.luaStackUsed != 0) {
                static_cast<::nfs::lua::ValueStack*>(event.luaState)->SetTop(-2);
            }
            // Re-read the global runtime after the preceding Lua call.
            lua::LuaRuntime::Current()->ReleaseReference();
            cleanup.stage = CleanupStage::Storage;
            RemoveInterface(event);
            // Neither normal return nor unwind may destroy the map twice.
            cleanup.stage = CleanupStage::None;
            event.interfaceStorage.Release();
        },
        CleanupEventBases, &cleanup);
}

void EventObject::Post() {
    // The dispatcher is fetched for each post, after construction completed.
    EventDispatcher(lua::SubscriptionRegistryStorage()).Deliver(*this);
}

void EventObject::Post(unsigned kind, unsigned payload, unsigned handler) {
    struct Posting {
        EventObject event;
        unsigned kind;
        unsigned payload;
        unsigned handler;
        volatile bool constructed = false;
    } posting;
    posting.kind = kind;
    posting.payload = payload;
    posting.handler = handler;
    platform::RunWithRuntimeCleanup(
        [](void* payload) {
            auto& operation = *static_cast<Posting*>(payload);
            Construct(&operation.event, operation.kind, operation.payload,
                      operation.handler);
            operation.constructed = true;
            operation.event.Post();
        },
        [](void* payload) {
            auto& operation = *static_cast<Posting*>(payload);
            if (operation.constructed) {
                // Disarm before entering Release's own native cleanup scope.
                operation.constructed = false;
                operation.event.Release();
            }
        },
        &posting);
}

// Preserve the two original public thiscall entries and their stack cleanup.
void* NFS_THISCALL Construct_5dae20(void* self, unsigned kind, unsigned payload,
                                    unsigned handler) {
    return EventObject::Construct(self, kind, payload, handler);
}

void NFS_THISCALL Destruct_5daec0(void* self) {
    static_cast<EventObject*>(self)->Release();
}

unsigned NFS_THISCALL EventLuaStateEntry(const EventObject* self) {
    static_assert(offsetof(EventObject, luaState) == 0x28);
    return reinterpret_cast<unsigned>(self->luaState);
}

unsigned NFS_THISCALL EventListenerEntry(const EventObject* self) {
    static_assert(offsetof(EventObject, listener) == 0x2c);
    return reinterpret_cast<unsigned>(self->listener);
}

unsigned NFS_THISCALL EventField30Entry(const EventObject* self) {
    static_assert(offsetof(EventObject, unk_30) == 0x30);
    return self->unk_30;
}

unsigned NFS_THISCALL EventPayloadEntry(const EventObject* self) {
    static_assert(offsetof(EventObject, payload) == 0x1c);
    return self->payload;
}
}  // namespace nfs::message

NFS_BIND_CODE(0x005dae20, nfs::message::Construct_5dae20);
NFS_DIAGNOSTIC_CODE(0x005dae20, nfs::message::Construct_5dae20);
NFS_BIND_CODE(0x005daec0, nfs::message::Destruct_5daec0);
NFS_DIAGNOSTIC_CODE(0x005daec0, nfs::message::Destruct_5daec0);

NFS_BIND_CODE(0x005daf90, nfs::message::EventLuaStateEntry);
NFS_DIAGNOSTIC_CODE(0x005daf90, nfs::message::EventLuaStateEntry);
NFS_BIND_CODE(0x005dafa0, nfs::message::EventListenerEntry);
NFS_DIAGNOSTIC_CODE(0x005dafa0, nfs::message::EventListenerEntry);
NFS_BIND_CODE(0x005dafb0, nfs::message::EventField30Entry);
NFS_DIAGNOSTIC_CODE(0x005dafb0, nfs::message::EventField30Entry);
NFS_BIND_CODE(0x005dafc0, nfs::message::EventPayloadEntry);
NFS_DIAGNOSTIC_CODE(0x005dafc0, nfs::message::EventPayloadEntry);

NFS_BIND_CODE(0x005dafd0,
    nfs::memory::DeleteOwnedStorage<0x005dafd0, &nfs::message::Destruct_5daec0>);
NFS_DIAGNOSTIC_CODE(0x005dafd0,
    nfs::memory::DeleteOwnedStorage<0x005dafd0, &nfs::message::Destruct_5daec0>);
