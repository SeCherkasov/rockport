#include "game/race/status/race_publication.h"
#include "game/attrib/keys/pursuit_stat_names.h"
#include "game/memory/runtime_memory.h"
#include "game/race/infractions/infraction_tracker.h"

#include "core/original.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/message/events/infraction_event.h"
#include "game/race/parameters/race_parameters.h"
#include "game/race/status/race_status.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

#include <new>

namespace nfs::race {
namespace {
constinit InfractionTracker* volatile currentTracker = nullptr;

unsigned CountBits(unsigned bits) {
    unsigned count = 0;
    while (bits != 0) {
        count += bits & 1u;
        bits >>= 1;
    }
    return count;
}

struct EventPublication {
    InfractionTracker* tracker;
    message::InfractionEvent* event;
    unsigned kind;
    unsigned occurredKinds;
    volatile bool armed;
};

void PublishEvent(void* payload) {
    auto& operation = *static_cast<EventPublication*>(payload);
    if (operation.event != nullptr) {
        operation.event->Initialize(operation.kind);
    }
    // Native 0x005FDE25 reads the mask before disarming event cleanup.
    operation.occurredKinds =
        static_cast<volatile InfractionTracker*>(operation.tracker)->occurredKinds;
    operation.armed = false;
}

void AccountFailedPublication(void* payload) {
    auto& operation = *static_cast<EventPublication*>(payload);
    if (operation.armed) {
        operation.armed = false;
        // Native cleanup876080 accounts the arena record without freeing it.
        message::EventArena::Account(operation.event);
    }
}

unsigned PublishInfraction(InfractionTracker* tracker, unsigned kind) {
    auto* const event = static_cast<message::InfractionEvent*>(
        message::EventArena::Allocate(0xc));
    EventPublication operation{tracker, event, kind, 0, true};
    platform::RunWithRuntimeCleanup(PublishEvent, AccountFailedPublication, &operation);
    return operation.occurredKinds;
}
}  // namespace

InfractionTracker* InfractionTracker::Current() {
    return currentTracker;
}

InfractionTracker* InfractionTracker::Create() {
    void* const storage = memory::runtime::Allocate(sizeof(InfractionTracker));
    auto* const tracker = storage == nullptr ? nullptr : ::new (storage) InfractionTracker;
    if (tracker != nullptr) {
        // 0x005DE2D0 initializes only the two words and three flags.
        tracker->Clear();
    }
    currentTracker = tracker;
    return tracker;
}

void InfractionTracker::DestroyCurrent() {
    if (auto* const tracker = currentTracker) {
        memory::runtime::Release(tracker);
    }
    // 0x005E54E2 clears the slot after the allocator returns.
    currentTracker = nullptr;
}

void InfractionTracker::Clear() {
    auto& storage = *static_cast<volatile InfractionTracker*>(this);
    storage.occurredKinds = 0;
    storage.reportCount = 0;
    storage.observedFlags[0] = 0;
    storage.observedFlags[1] = 0;
    storage.observedFlags[2] = 0;
}

unsigned InfractionTracker::OccurredKinds() const {
    return static_cast<const volatile InfractionTracker*>(this)->occurredKinds;
}

bool InfractionTracker::HasAny(unsigned mask) const {
    return (OccurredKinds() & mask) != 0;
}

unsigned InfractionTracker::CountKinds() const {
    return CountBits(OccurredKinds());
}

void InfractionTracker::Report(unsigned kind) {
    auto* const status = *reinterpret_cast<RaceStatus* volatile*>(::nfs::race::PublishedRaceStatus::Address());
    if (status == nullptr) {
        return;
    }
    const volatile RaceStatus& race = *status;
    const unsigned current = race.unk_1960;
    const auto* const parameters = static_cast<const RaceParameters*>(race.parameters);
    // The pursuit attribute is queried even when no race is active.
    const bool pursuit = parameters != nullptr &&
        static_cast<unsigned char>(parameters->ReadFlag(0x2b1f54f6u, 7u)) != 0;
    if (current != 0 && !pursuit) {
        return;
    }
    auto& storage = *static_cast<volatile InfractionTracker*>(this);
    const unsigned previous = storage.occurredKinds;
    if ((previous & kind) == 0) {
        storage.occurredKinds = previous | kind;
        const float count = static_cast<float>(CountBits(PublishInfraction(this, kind)));
        attrib::GameplayManager::Current()->TrackValue(
            ::nfs::attrib::pursuit_stat_names::Infractions(), count);
    }
    storage.reportCount = storage.reportCount + 1u;
}

void InfractionTracker::SetObservedFlag(unsigned index, unsigned kind, unsigned char on) {
    auto& storage = *static_cast<volatile InfractionTracker*>(this);
    if (on != 0 && storage.observedFlags[index] == 0) {
        Report(kind);
    }
    // Repeated observations and a rejected report still publish the raw byte.
    storage.observedFlags[index] = on;
}

}  // namespace nfs::race
