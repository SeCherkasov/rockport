#include "game/lua/bindings/character_simulation_bindings.h"
#include "game/race/characters/gameplay_character.h"
#include "game/sim/clock.h"
#include "core/original.h"
#include "core/opaque.h"
#include "core/original_data/shared/objects.h"

#include <cstddef>

namespace nfs {
unsigned HashString(const char* text);
}
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* table, unsigned key);
}

namespace nfs::lua {
struct __attribute__((may_alias)) CharacterSimulationBindings::SpawnArguments {
    void* volatile first;
    void* volatile second;
    volatile unsigned third;
    volatile unsigned fourth;
};
struct __attribute__((may_alias)) CharacterSimulationBindings::StimulusArguments {
    race::GameplayCharacter* volatile character;
    const char* volatile name;
};

namespace {
// Only observed interface prefixes/slots are represented here. Unknown slots
// remain opaque; these views do not own or reconstruct simulation objects.
struct Interface;
using QueryObject = void* NFS_THISCALL(Interface*);
using DeliverStimulus = void NFS_THISCALL(Interface*, unsigned, float,
                                        unsigned, unsigned);
struct InterfaceTable {
    unsigned unk_00;
    QueryObject* volatile linkedObject;
    unsigned unk_08[11];
    DeliverStimulus* volatile deliver;
    unsigned unk_38[15];
    QueryObject* volatile receiver;
};
struct __attribute__((may_alias)) Interface {
    InterfaceTable* volatile table;
};
struct __attribute__((may_alias)) Vehicle {
    unsigned unk_00;
    void* volatile interfaces;
};
struct CopManager;
using ResetPursuit = void NFS_THISCALL(CopManager*, unsigned);
using SpawnPursuit = void NFS_THISCALL(CopManager*, const void*, const void*,
                                      const char*, unsigned, unsigned);
struct CopManagerTable {
    unsigned unk_00[7];
    SpawnPursuit* volatile spawn;
    unsigned unk_20[3];
    ResetPursuit* volatile reset;
};
struct __attribute__((may_alias)) CopManager {
    CopManagerTable* volatile table;
};
static_assert(offsetof(InterfaceTable, linkedObject) == 4);
static_assert(offsetof(InterfaceTable, deliver) == 0x34);
static_assert(offsetof(InterfaceTable, receiver) == 0x74);
static_assert(offsetof(Vehicle, interfaces) == 4);
static_assert(offsetof(CopManagerTable, spawn) == 0x1c);
static_assert(offsetof(CopManagerTable, reset) == 0x2c);

CopManager* CurrentCopManager() {
    return *reinterpret_cast<CopManager* volatile*>(NFS_AT(bss_0092C67C));
}
struct Placement {
    unsigned direction[3];
    unsigned position[3];

    bool Read(race::GameplayObject* instance) {
        return instance->ReadPosition(position) && instance->ReadDirection(direction);
    }
};
Interface* FindInterface(Vehicle* vehicle, unsigned key) {
    return static_cast<Interface*>(stl::SortedFindValue8(vehicle->interfaces, key));
}
Vehicle* LinkedStimulusVehicle(Vehicle* vehicle) {
    Interface* const link = FindInterface(vehicle, CodeAddress(0x004040d0u));
    if (link != nullptr && link->table->linkedObject(link) != nullptr) {
        // The second answer, not the first test result, becomes the vehicle.
        vehicle = static_cast<Vehicle*>(link->table->linkedObject(link));
    }
    return vehicle;
}
Interface* StimulusReceiver(Vehicle* vehicle) {
    Interface* const face = FindInterface(vehicle, CodeAddress(0x00402830u));
    return face == nullptr ? nullptr : static_cast<Interface*>(face->table->receiver(face));
}
} // namespace

void CharacterSimulationBindings::SpawnCharacterIncoming(SpawnArguments* arguments) {
    auto* const instance = static_cast<race::GameplayObject*>(arguments->second);
    if (instance == nullptr) return;
    auto* const character = static_cast<race::GameplayCharacter*>(arguments->first);
    if (character == nullptr) return;
    Placement placement;
    if (!placement.Read(instance)) return;
    const unsigned scaleWord = arguments->fourth;
    void* const source = reinterpret_cast<void*>(arguments->third);
    character->PlaceAndRegister(placement.position, placement.direction, source,
                               __builtin_bit_cast(float, scaleWord));
}

void CharacterSimulationBindings::UnspawnCharacter(void* character) {
    static_cast<race::GameplayCharacter*>(character)->Retire();
}

void CharacterSimulationBindings::SpawnCopIncoming(SpawnArguments* arguments) {
    auto* const instance = static_cast<race::GameplayObject*>(arguments->first);
    if (instance == nullptr) return;
    const auto* const name = static_cast<const char*>(arguments->second);
    if (name == nullptr) return;
    Placement placement;
    if (!placement.Read(instance)) return;
    CopManager* manager = CurrentCopManager();
    manager->table->reset(manager, 0);
    const unsigned roadblock = arguments->fourth;
    manager = CurrentCopManager();
    CopManagerTable* const table = manager->table;
    const unsigned pursue = arguments->third;
    table->spawn(manager, placement.position, placement.direction, name,
                 pursue, roadblock);
}

void CharacterSimulationBindings::SendStimulusIncoming(StimulusArguments* arguments) {
    auto* const initial = static_cast<Vehicle*>(arguments->character->SpawnedVehicle());
    if (initial == nullptr) return;
    // The second link reply is used even when null; only the initial vehicle
    // has a native null guard (60A6EC), before either link callback.
    Vehicle* const vehicle = static_cast<Vehicle*>(
        ::nfs::Opaque(LinkedStimulusVehicle(initial)));
    Interface* const receiver = StimulusReceiver(vehicle);
    if (receiver == nullptr) return;
    const unsigned hash = HashString(arguments->name);
    InterfaceTable* const table = receiver->table;
    const float now = sim::SimulationClock::ElapsedSeconds();
    // Native holds the table across the time callback, then loads its slot.
    table->deliver(receiver, hash, now, 0, 2);
}
} // namespace nfs::lua
