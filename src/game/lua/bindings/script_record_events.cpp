#include "game/message/original_data/objects.h"
#include "game/message/events/event_record_storage.h"
#include "game/lua/bindings/script_record_events.h"
#include "game/lua/values/scalar_text_conversion.h"
#include "game/lua/values/object_access.h"
#include "game/race/activities/gameplay_activity.h"
#include "game/message/events/arena.h"
#include "platform/runtime_cleanup.h"
#include "core/original.h"

namespace nfs::lua {
namespace {
struct Construction {
    race::GameplayActivity* activity;
    race::GameplayObject* record;
    void* volatile storage;
    volatile bool armed;
};
void AccountFailedEvent(void* payload) {
    auto& operation = *static_cast<Construction*>(payload);
    if (operation.armed) {
        operation.armed = false;
        // Native funclet875550 accounts the arena allocation; it never frees it.
        message::EventArena::Account(operation.storage);
    }
}
void ConstructEvent(void* payload) {
    auto& operation = *static_cast<Construction*>(payload);
    operation.storage = message::EventArena::Allocate(0x10);
    operation.armed = true;
    if (operation.storage != nullptr) {
        const unsigned childKey = operation.record->attributes.Key();
        const unsigned ownerKey = operation.activity->object.attributes.Key();
        ::nfs::message::EventRecordStorage::InitializeTwo(
            operation.storage,
            NFS_AT_INT(rdata_008A6930, __builtin_offsetof(::nfs::copy::Rdata_008A6930, field_10)),
            reinterpret_cast<void*>(ownerKey),
            reinterpret_cast<void*>(childKey));
    }
    operation.armed = false;
}
}

int ScriptRecordEvents::QueueFromState(ValueStack* state) {
    auto* const activity = static_cast<race::GameplayActivity*>(
        ObjectAccess::UserDataPointer(state, -10002));
    const char* const name = ScalarTextConversion::Text(state, 1);
    auto* const record = static_cast<race::GameplayObject*>(activity->FindRecordByName(name));
    Construction operation{activity, record, nullptr, false};
    platform::RunWithRuntimeCleanup(ConstructEvent, AccountFailedEvent, &operation);
    return 0;
}

int ScriptRecordEvents::Queue(ValueStack* state) {
    // The private call owns the held state value through the lookup callbacks.
    return QueueFromState(state);
}

} // namespace nfs::lua
