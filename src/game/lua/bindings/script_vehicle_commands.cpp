#include "game/ai/ai_asset_names.h"
#include "game/lua/bindings/script_vehicle_commands.h"
#include "game/race/characters/gameplay_character.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

#include <cstddef>

namespace nfs { unsigned HashString(const char* text); }
namespace nfs::message {
void* NFS_THISCALL InitId_604670(void* message);
void* NFS_THISCALL MSetTrafficSpeed_MSetTrafficSpeed(
    void* message, unsigned first, unsigned second, unsigned third);
void* NFS_THISCALL Post_654af0(void* message, unsigned channel);
}

namespace nfs::lua {
namespace {
struct Vehicle;
struct Component;
using ComponentQuery = Component* NFS_THISCALL(Vehicle*);
using RecipientQuery = unsigned NFS_THISCALL(Component*);
struct VehicleTable {
    unsigned unk_00;
    ComponentQuery* volatile component;
};
struct ComponentTable {
    unsigned unk_00[28];
    RecipientQuery* volatile recipient;
};
struct __attribute__((may_alias)) Vehicle { VehicleTable* volatile table; };
struct __attribute__((may_alias)) Component { ComponentTable* volatile table; };
struct __attribute__((may_alias)) CommandHeader {
    volatile unsigned kind;
    volatile unsigned channel;
    volatile unsigned bytes;
    volatile unsigned recipient;
};
struct TrafficSpeedMessage {
    CommandHeader header;
    unsigned first;
    unsigned second;
    unsigned enabled;
};
static_assert(offsetof(VehicleTable, component) == 4);
static_assert(offsetof(ComponentTable, recipient) == 0x70);
static_assert(offsetof(CommandHeader, recipient) == 0x0c);
static_assert(sizeof(CommandHeader) == 0x10);
static_assert(offsetof(TrafficSpeedMessage, first) == 0x10);
static_assert(offsetof(TrafficSpeedMessage, second) == 0x14);
static_assert(offsetof(TrafficSpeedMessage, enabled) == 0x18);
static_assert(sizeof(TrafficSpeedMessage) == 0x1c);

Vehicle* SpawnedVehicle(void* character) {
    return static_cast<Vehicle*>(
        static_cast<race::GameplayCharacter*>(character)->SpawnedVehicle());
}

void SendToVehicle(CommandHeader& command, Vehicle* vehicle,
                   volatile unsigned& incomingScratch) {
    Component* const component = vehicle->table->component(vehicle);
    const unsigned recipient = component->table->recipient(component);
    // Native 60505B/6050C7 exposes the pending channel cell to callbacks.
    unsigned channel;
    incomingScratch = reinterpret_cast<unsigned>(&channel);
    command.recipient = recipient;
    channel = HashString(
        reinterpret_cast<const char*>(NFS_AT(aiActionName)));
    message::Post_654af0(&command, channel);
}
} // namespace

void ScriptVehicleCommands::JackKnifeIncoming(volatile unsigned* arguments) {
    Vehicle* const vehicle = SpawnedVehicle(
        reinterpret_cast<void*>(arguments[0]));
    if (vehicle == nullptr) return;
    CommandHeader command;
    message::InitId_604670(&command);
    SendToVehicle(command, vehicle, arguments[0]);
}

void ScriptVehicleCommands::SetTrafficSpeedIncoming(
    volatile unsigned* arguments) {
    Vehicle* const vehicle = SpawnedVehicle(
        reinterpret_cast<void*>(arguments[0]));
    if (vehicle == nullptr) return;
    // Native 6050A3/A7 borrows these caller words after the vehicle query.
    const unsigned second = arguments[2];
    const unsigned first = arguments[1];
    TrafficSpeedMessage command;
    message::MSetTrafficSpeed_MSetTrafficSpeed(&command, first, second, 1);
    SendToVehicle(command.header, vehicle, arguments[0]);
}

} // namespace nfs::lua
