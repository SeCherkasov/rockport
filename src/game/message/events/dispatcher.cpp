#include "game/lua/runtime/lua_runtime.h"
#include "game/race/activities/gameplay_activity.h"
#include "game/message/events/dispatcher.h"

#include "game/message/events/event_object.h"
#include "game/memory/legacy/memory.h"
#include "game/stl/vectors/vector.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

#include <cstddef>
#include <cstdint>

namespace nfs::stl {
void* NFS_THISCALL Find_61fb40(void* self, const unsigned* key);
// These externally linked specializations are instantiated and registered by
// vectorreserve.cpp (619a70) and vectorinsert.cpp (61c9c0), respectively.
struct Res_619a70;
template <class T> void NFS_THISCALL Reserve(Vector* self, unsigned count);
struct Push_61c9c0;
template <class T> void NFS_THISCALL PushBack(Vector* self, const unsigned* value);
}
namespace nfs::race {

}

namespace nfs::message {
namespace {
// Subtraction and SAR follow the original DWORD arithmetic even when the
// distance wraps or has its sign bit set; no C++ signed subtraction overflow.
int WordDistance(const unsigned* first, const unsigned* last) {
    return static_cast<int>(reinterpret_cast<std::uintptr_t>(last) -
                            reinterpret_cast<std::uintptr_t>(first)) >> 2;
}

// No C++ destructor: native unwinding is handled by the operation's one
// RunWithRuntimeCleanup scope, not by host exception tables.
struct ListenerSnapshot {
    stl::Vector values;

    ListenerSnapshot() {
        // The empty allocator word is deliberately left untouched.
        values.first = nullptr;
        values.last = nullptr;
        values.end = nullptr;
    }

    void Reserve(unsigned count) {
        stl::Reserve<stl::Res_619a70>(&values, count);
    }

    void Append(const unsigned* listener) {
        stl::PushBack<stl::Push_61c9c0>(&values, listener);
    }

    void ReleaseBuffer(unsigned* first) {
        if (first != nullptr) {
            const unsigned bytes = static_cast<unsigned>(
                WordDistance(first, values.end)) << 2;
            // This path uses gFastMem itself, not the current allocator.
            memory::FastMemFree(memory::kFastMem, first, bytes, nullptr);
        }
    }

    void ReleaseOnUnwind() {
        // Funclet 876b20 calls 612f90: fetch the current buffer, free it,
        // then reset all three range pointers in that order.
        ReleaseBuffer(values.first);
        values.first = nullptr;
        values.last = nullptr;
        values.end = nullptr;
    }
};
static_assert(sizeof(ListenerSnapshot) == 0x10);
static_assert(sizeof(unsigned) == sizeof(void*));
static_assert(offsetof(stl::Vector, first) == 0x04);
static_assert(offsetof(stl::Vector, last) == 0x08);
static_assert(offsetof(stl::Vector, end) == 0x0c);
}  // namespace

void EventDispatcher::Deliver(EventObject& event) const {
    const unsigned kind = event.kind;
    auto* const listeners = static_cast<stl::Vector*>(
        stl::Find_61fb40(registry_, &kind));
    if (listeners->first == nullptr) return;
    const unsigned count = static_cast<unsigned>(
        WordDistance(listeners->first, listeners->last));
    if (count == 0) return;

    struct Delivery {
        ListenerSnapshot snapshot;
        stl::Vector* listeners;
        EventObject* event;
        unsigned count;
        volatile bool cleanup = true;
    } delivery;
    delivery.listeners = listeners;
    delivery.event = &event;
    delivery.count = count;
    platform::RunWithRuntimeCleanup(
        [](void* payload) {
            auto& delivery = *static_cast<Delivery*>(payload);
            auto& snapshot = delivery.snapshot;
            snapshot.Reserve(delivery.count);
            // Reserve may change the source. Fetch begin afterwards, and
            // fetch end again after every append, as 61fc8e does.
            for (unsigned* item = delivery.listeners->first;
                 item != delivery.listeners->last; ++item) {
                snapshot.Append(item);
            }
            lua::LuaRuntime* const runtime = lua::LuaRuntime::Current();
            unsigned* const first = snapshot.values.first;
            unsigned* const last = snapshot.values.last;
            EventObject& event = *delivery.event;
            event.luaState = runtime->Interpreter();
            for (unsigned* item = first; item != last; ++item) {
                void* const listener = reinterpret_cast<void*>(*item);
                event.listener = listener;
                static_cast<::nfs::race::GameplayActivity*>(listener)->HandleMessage(&event);
            }
            // Normal cleanup uses the cached begin and current capacity.
            // Disarm before free, matching the native state -1 at 61fcc4.
            delivery.cleanup = false;
            snapshot.ReleaseBuffer(first);
        },
        [](void* payload) {
            auto& delivery = *static_cast<Delivery*>(payload);
            if (delivery.cleanup) {
                delivery.cleanup = false;
                delivery.snapshot.ReleaseOnUnwind();
            }
        },
        &delivery);
}

// Binary entry for callers that still pass the registry and event as raw words.
void NFS_THISCALL Deliver_61fc10(void* self, void* message) {
    EventDispatcher(self).Deliver(*static_cast<EventObject*>(message));
}
}  // namespace nfs::message

NFS_BIND_CODE(0x0061fc10, nfs::message::Deliver_61fc10);
NFS_DIAGNOSTIC_CODE(0x0061fc10, nfs::message::Deliver_61fc10);
