#include "game/lua/values/object_associations.h"
#include "game/lua/bindings/message_object_publication.h"
#include "game/lua/bindings/user_data_bindings.h"
#include "game/lua/tables/table_storage.h"
#include "core/original.h"
#include "game/lua/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sweep09 {
void* NFS_THISCALL LookupGlobalRegistry_5e29e0(void* self);
}
namespace nfs::stl {
void* FindPairByKey_5d51f0(const void* first, const void* last, unsigned key);
}
namespace nfs::lua {

struct __attribute__((may_alias)) MessageObjectPublication::Arguments {
    ValueStack* state;
    const void* message;
};
static_assert(sizeof(MessageObjectPublication::Arguments) == 8);
static_assert(offsetof(MessageObjectPublication::Arguments, message) == 4);

struct __attribute__((may_alias)) MessageObjectPublication::Message {
    unsigned char unk_00[0x10];
    unsigned senderKey;
    void* element;
};

namespace {
struct __attribute__((may_alias)) SimulationEntry {
    unsigned key;
    void* object;
};
static_assert(sizeof(SimulationEntry) == 8);
static_assert(offsetof(SimulationEntry, object) == 4);

// A view of the existing simulation registry prefix, not a new allocation.
struct __attribute__((may_alias)) SimulationRegistry {
    unsigned unk_00;
    SimulationEntry* entries;
    unsigned unk_08;
    unsigned count;
};
static_assert(offsetof(SimulationRegistry, entries) == 4);
static_assert(offsetof(SimulationRegistry, count) == 0xc);
}

void MessageObjectPublication::PushSender(ValueStack* state,
                                          const volatile Message* message) {
    static_assert(offsetof(Message, senderKey) == 0x10);
    static_assert(offsetof(Message, element) == 0x14);
    void* const sender = sweep09::LookupGlobalRegistry_5e29e0(
        const_cast<unsigned*>(&message->senderKey));
    if (sender == nullptr) {
        state->PushNil();
        return;
    }
    void* const box = UserDataBindings::AllocateAndPush(state, sizeof(unsigned));
    *static_cast<void* volatile*>(box) = sender;
    ::nfs::lua::ObjectAssociations::SetNamedMetatable(static_cast<::nfs::lua::ValueStack*>(state),
        reinterpret_cast<const char*>(NFS_AT(rdata_008A3A3C)));
}

void MessageObjectPublication::PushElement(ValueStack* state,
                                           const volatile Message* message) {
    void* const element = message->element;
    SimulationEntry* found = nullptr;
    if (element != nullptr) {
        auto* const registry = reinterpret_cast<const volatile SimulationRegistry*>(
            NFS_AT(bss_0092FEB0));
        const unsigned count = registry->count;
        SimulationEntry* const first = registry->entries;
        const void* const last = reinterpret_cast<const void*>(
            reinterpret_cast<unsigned>(first) + count * sizeof(SimulationEntry));
        found = static_cast<SimulationEntry*>(stl::FindPairByKey_5d51f0(
            first, last, reinterpret_cast<unsigned>(element)));
    }
    if (found == nullptr || static_cast<volatile SimulationEntry*>(found)->object == nullptr) {
        state->PushNil();
        return;
    }
    void* const box = UserDataBindings::AllocateAndPush(state, sizeof(unsigned));
    // Allocation may change the message; publish the element's fresh word.
    *static_cast<void* volatile*>(box) = message->element;
    ::nfs::lua::ObjectAssociations::SetNamedMetatable(static_cast<::nfs::lua::ValueStack*>(state),
        reinterpret_cast<const char*>(NFS_AT(rdata_008A4750)));
}

void MessageObjectPublication::PublishIncoming(const volatile Arguments* original) {
    ValueStack* const state = original->state;
    TableStorage::PushEmpty(state);
    state->PushString(reinterpret_cast<const char*>(NFS_AT(rdata_008A77F8)));
    // The second physical formal is captured after both preceding callbacks.
    auto* const message = static_cast<const volatile Message*>(original->message);
    PushSender(state, message);
    state->SetTable(-3);
    state->PushString(reinterpret_cast<const char*>(NFS_AT(rdata_008A7D04)));
    PushElement(state, message);
    state->SetTable(-3);
}

} // namespace nfs::lua
