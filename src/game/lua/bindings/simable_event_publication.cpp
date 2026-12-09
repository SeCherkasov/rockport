#include "game/lua/values/object_associations.h"
#include "game/lua/bindings/simable_event_publication.h"
#include "game/lua/bindings/user_data_bindings.h"
#include "game/lua/tables/table_storage.h"
#include "core/original.h"
#include "game/lua/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl {
void* FindPairByKey_5d51f0(const void* first, const void* last, unsigned key);
}
namespace nfs::lua {

struct __attribute__((may_alias)) SimableEventPublication::Arguments {
    ValueStack* state;
    const void* event;
};
static_assert(sizeof(SimableEventPublication::Arguments) == 8);
static_assert(offsetof(SimableEventPublication::Arguments, event) == 4);

struct __attribute__((may_alias)) SimableEventPublication::Event {
    unsigned char unk_00[0x10];
    unsigned objectKey;
};

namespace {
struct __attribute__((may_alias)) SimulationEntry {
    unsigned key;
    void* object;
};
static_assert(sizeof(SimulationEntry) == 8);
static_assert(offsetof(SimulationEntry, object) == 4);

// A narrow view of the existing registry; ownership remains with simulation.
struct __attribute__((may_alias)) SimulationRegistry {
    unsigned unk_00;
    SimulationEntry* entries;
    unsigned unk_08;
    unsigned count;
};
static_assert(offsetof(SimulationRegistry, entries) == 4);
static_assert(offsetof(SimulationRegistry, count) == 0xc);
}

void SimableEventPublication::PushObject(ValueStack* state, const volatile Event* event) {
    static_assert(offsetof(Event, objectKey) == 0x10);
    const unsigned key = event->objectKey;
    SimulationEntry* found = nullptr;
    if (key != 0) {
        auto* const registry = reinterpret_cast<const volatile SimulationRegistry*>(
            NFS_AT(bss_0092FEB0));
        const unsigned count = registry->count;
        SimulationEntry* const first = registry->entries;
        const void* const last = reinterpret_cast<const void*>(
            reinterpret_cast<unsigned>(first) + count * sizeof(SimulationEntry));
        found = static_cast<SimulationEntry*>(stl::FindPairByKey_5d51f0(first, last, key));
    }
    if (found == nullptr || static_cast<volatile SimulationEntry*>(found)->object == nullptr) {
        state->PushNil();
        return;
    }
    void* const box = UserDataBindings::AllocateAndPush(state, sizeof(unsigned));
    // Allocation may change the event; publish its fresh key, not the lookup key.
    *static_cast<unsigned volatile*>(box) = event->objectKey;
    ::nfs::lua::ObjectAssociations::SetNamedMetatable(static_cast<::nfs::lua::ValueStack*>(state),
        reinterpret_cast<const char*>(NFS_AT(rdata_008A4750)));
}

void SimableEventPublication::PublishIncoming(const volatile Arguments* original,
                                             bool perpetrator) {
    ValueStack* const state = original->state;
    TableStorage::PushEmpty(state);
    state->PushString(perpetrator
        ? reinterpret_cast<const char*>(NFS_AT(rdata_008A7CD4))
        : reinterpret_cast<const char*>(NFS_AT(rdata_008A7C18)));
    // Capture the original second cell after opening the table and naming its field.
    auto* const event = static_cast<const volatile Event*>(original->event);
    PushObject(state, event);
    state->SetTable(-3);
}

} // namespace nfs::lua
