#include "game/race/placements/gameplay_trigger.h"

#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/memory/byte_memory.h"

namespace nfs::race {
namespace {
struct __attribute__((may_alias)) SimableIdentity {
    unsigned unk_00, unk_04, key;
};
static_assert(offsetof(SimableIdentity, key) == 8);

template<unsigned Make>
void SendTriggerMessage(GameplayTrigger* trigger, void* simable) {
    unsigned message[6];
    // Native captures the simable word before the collection-key callback.
    const unsigned simableKey = static_cast<volatile SimableIdentity*>(simable)->key;
    const unsigned collectionKey = trigger->object.attributes.Key();
    using Construct = void* NFS_THISCALL(void*, unsigned, unsigned);
    void* const built = CodeAt<Construct>(Make)(message, collectionKey, simableKey);
    using Send = void NFS_THISCALL(void*, unsigned);
    CodeAt<Send>(0x00654af0)(built, 0x20d60dbfu);
}
}

void GameplayTrigger::MarkAsInside(unsigned vehicle) {
    auto& storage = *static_cast<volatile stl::Vector*>(&references);
    unsigned* const end = storage.last;
    unsigned* at = storage.first;
    while (at != end && *at != vehicle) {
        ++at;
    }
    if (at == end) {
        using Append = void NFS_THISCALL(void*, const unsigned*);
        CodeAt<Append>(0x005f3a00)(&references, &vehicle);
    }
}

void GameplayTrigger::MarkAsOutside(unsigned vehicle) {
    auto& storage = *static_cast<volatile stl::Vector*>(&references);
    unsigned* const end = storage.last;
    unsigned* at = storage.first;
    while (at != end && *at != vehicle) {
        ++at;
    }
    if (at != end) {
        unsigned* const next = at + 1;
        const unsigned bytes = (reinterpret_cast<unsigned>(storage.last) -
                                reinterpret_cast<unsigned>(next)) & ~3u;
        memory::Copy(at, next, bytes);
        storage.last = reinterpret_cast<unsigned*>(reinterpret_cast<unsigned>(storage.last) - 4u);
    }
}

void GameplayTrigger::NotifySimable(void* simable, unsigned kind) {
    if (simable == nullptr) {
        return;
    }
    auto& storage = *static_cast<volatile stl::Vector*>(&references);
    unsigned* const end = storage.last;
    unsigned* at = storage.first;
    const unsigned vehicle = reinterpret_cast<unsigned>(simable);
    while (at != end && *at != vehicle) {
        ++at;
    }
    const bool listed = at != end;
    if (kind == 2) {
        MarkAsOutside(vehicle);
        void* flag = object.attributes.ValuePointer(0xb2ac32c7u, 0);
        if (flag == nullptr) {
            flag = attrib::DefaultValuePtr(1);
        }
        if (*static_cast<const unsigned char*>(flag) != 0) {
            SendTriggerMessage<0x005db170>(this, simable);
        }
    }
    if (kind == 1) {
        if (!listed) {
            MarkAsInside(vehicle);
            SendTriggerMessage<0x005db090>(this, simable);
        }
        SendTriggerMessage<0x005db250>(this, simable);
    }
}
}  // namespace nfs::race
