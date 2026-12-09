#include "game/lua/bindings/speed_trap_bindings.h"
#include "game/lua/bindings/script_race_notifications.h"
#include "game/lua/bindings/binding_event_messages.h"
#include "core/original.h"

#include <cstddef>

namespace nfs::message {
void* NFS_THISCALL Post_654af0(void* message, unsigned channel);
}
namespace nfs::lua {

namespace {
struct __attribute__((may_alias)) RacerReference {
    unsigned unk_00[2];
    unsigned volatile key;
};
static_assert(offsetof(RacerReference, key) == 8);
struct FinishedStorage { unsigned words[5]; };
struct PlacementStorage { unsigned words[7]; };
static_assert(sizeof(FinishedStorage) == 0x14);
static_assert(sizeof(PlacementStorage) == 0x1c);
constexpr unsigned gameplayChannel = 0x20d60dbfu;

void Post(void* built) {
    message::Post_654af0(built, gameplayChannel);
}
} // namespace

void ScriptRaceNotifications::Finished(void* instance) {
    unsigned collection;
    ScriptSpeedTrap::StoreCollection(&collection, instance);
    FinishedStorage storage;
    void* const built = BindingEventMessages::FinishedBorrowed(&storage, &collection);
    Post(built);
}

void ScriptRaceNotifications::PlacementIncoming(volatile unsigned* arguments) {
    // Native60AA03..60AA20 holds all three payload inputs before collection.
    void* const instance = reinterpret_cast<void*>(arguments[0]);
    const unsigned place = arguments[2];
    auto* const racer = reinterpret_cast<RacerReference*>(arguments[1]);
    const unsigned racerKey = racer->key;
    struct Payload { unsigned words[3]; };
    static_assert(sizeof(Payload) == 12);
    Payload payload;
    payload.words[2] = place;
    payload.words[1] = racerKey;
    // Native60AA24 publishes the collection-output address into the original
    // second formal. It is not a late reload of that now-overwritten racer.
    arguments[1] = reinterpret_cast<unsigned>(&payload.words[0]);
    ScriptSpeedTrap::StoreCollection(&payload.words[0], instance);
    PlacementStorage storage;
    void* const built = BindingEventMessages::RacePlacementBorrowed(&storage, &payload.words[0]);
    Post(built);
}
} // namespace nfs::lua
