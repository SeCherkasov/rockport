#include "game/sim/physics_runtime_symbols.h"
#include "game/sim/system.h"
#include "game/init/world_load_names.h"
#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"
#include "game/camera/original_data/objects.h"
#include "game/runtime/original_data/objects.h"
#include "core/hash.h"
#include "core/hook.h"
#include "core/original.h"
#include <bit>

namespace nfs::attrib {
void* DefaultValuePtr(unsigned);
void* NFS_THISCALL GetValuePtr(void*, unsigned, int);
}

namespace nfs::sim {
// The linked callbacks receive the subsystem identifier in ECX.
void NFS_THISCALL VehicleSystemInitialize(unsigned) __asm__(NFS_ASM_CODE(6756320));
void NFS_THISCALL VehicleSystemShutdown(unsigned) __asm__(NFS_ASM_CODE(6727136));
void NFS_THISCALL SceneryModelInitialize(unsigned) __asm__(NFS_ASM_CODE(6761248));
void NFS_THISCALL SceneryModelShutdown(unsigned) __asm__(NFS_ASM_CODE(6761280));
void NFS_THISCALL RigidBodyInitialize(unsigned) __asm__(NFS_ASM_CODE(6863264));
void NFS_THISCALL RigidBodyShutdown(unsigned) __asm__(NFS_ASM_CODE(6863280));
void NFS_THISCALL WorldInitialize(unsigned) __asm__(NFS_ASM_CODE(7551520));
void NFS_THISCALL WorldShutdown(unsigned) __asm__(NFS_ASM_CODE(7551632));
void NFS_THISCALL CameraAiInitialize(unsigned) __asm__(NFS_ASM_CODE(4741888));
void NFS_THISCALL CameraAiShutdown(unsigned) __asm__(NFS_ASM_CODE(4743264));
void NFS_THISCALL RoadNetworkInitialize(unsigned) __asm__(NFS_ASM_CODE(7903616));
void NFS_THISCALL RoadNetworkShutdown(unsigned) __asm__(NFS_ASM_CODE(7788400));

namespace {
struct __attribute__((may_alias)) SubsystemHook {
    using Callback = void NFS_THISCALL(unsigned);
    Callback* volatile initialize;
    Callback* volatile shutdown;
    SubsystemHook* volatile next;
    volatile unsigned identifier;
    const char* volatile name;
};
static_assert(sizeof(SubsystemHook) == 20);
static_assert(offsetof(SubsystemHook, shutdown) == 4);
static_assert(offsetof(SubsystemHook, next) == 8);
static_assert(offsetof(SubsystemHook, identifier) == 12);
static_assert(offsetof(SubsystemHook, name) == 16);

constinit SubsystemHook vehicleSystemHook{
    &VehicleSystemInitialize, &VehicleSystemShutdown, nullptr, 0u, nullptr
};
constinit SubsystemHook sceneryModelHook{
    &SceneryModelInitialize, &SceneryModelShutdown, nullptr, 0u, nullptr
};
constinit SubsystemHook rigidBodyHook{
    &RigidBodyInitialize, &RigidBodyShutdown, nullptr, 0u, nullptr
};
constinit SubsystemHook worldHook{
    &WorldInitialize, &WorldShutdown, nullptr, 0u, nullptr
};
constinit SubsystemHook cameraAiHook{
    &CameraAiInitialize, &CameraAiShutdown, nullptr, 0u, nullptr
};
constinit SubsystemHook roadNetworkHook{
    &RoadNetworkInitialize, &RoadNetworkShutdown, nullptr, 0u, nullptr
};

constexpr auto kVehicleSystemHook = &vehicleSystemHook;
constexpr auto kSceneryModelHook = &sceneryModelHook;
constexpr auto kRigidBodyHook = &rigidBodyHook;
constexpr auto kWorldHook = &worldHook;
constexpr auto kCameraAiHook = &cameraAiHook;
constexpr auto kRoadNetworkHook = &roadNetworkHook;

struct SubsystemHead {
    SubsystemHook* volatile first;
};
static_assert(sizeof(SubsystemHead) == 4);
constinit SubsystemHead subsystemHead{};

struct __attribute__((may_alias)) SubsystemDefinition {
    unsigned unk_00;
    unsigned unk_04;
    volatile unsigned key;
    unsigned unk_0c;
};
static_assert(sizeof(SubsystemDefinition) == 16);
static_assert(offsetof(SubsystemDefinition, key) == 8);

SubsystemHead& RegisteredSubsystems() {
    return subsystemHead;
}

template<auto HookAddress, auto NameAddress>
unsigned RegisterSubsystem() {
    auto* const hook = reinterpret_cast<SubsystemHook*>(HookAddress);
    auto* const name = reinterpret_cast<const char*>(NameAddress.Address());
    auto& registry = RegisteredSubsystems();

    // The callbacks are already installed; link the record into the registry.
    hook->identifier = HashString_5cc240(name);
    auto* const previous = registry.first;
    hook->name = name;
    hook->next = previous;
    registry.first = hook;
    return reinterpret_cast<unsigned>(previous);
}

class SubsystemProtocol {
public:
    explicit SubsystemProtocol(attrib::CollectionHandle& attributes)
        : attributes_(attributes) {}

    void Initialize() {
        const unsigned count = attrib::ValueCount<0x0dfc2418u>(&attributes_);
        for (unsigned index = 0; index < count; ++index) {
            InitializeDefinition(static_cast<int>(index));
        }
    }

    void Shutdown() {
        int index = std::bit_cast<int>(attrib::ValueCount<0x0dfc2418u>(&attributes_) - 1u);
        for (; index >= 0; --index) {
            ShutdownDefinition(index);
        }
    }

private:
    attrib::CollectionHandle& attributes_;

    unsigned DefinitionKey(int index) {
        void* data = attrib::GetValuePtr(&attributes_, 0x0dfc2418u, index);
        if (data == nullptr) data = attrib::DefaultValuePtr(sizeof(SubsystemDefinition));
        return static_cast<SubsystemDefinition*>(data)->key;
    }

    static SubsystemHook* FirstHook() {
        return RegisteredSubsystems().first;
    }

    static SubsystemHook* FindInitializer(unsigned identifier) {
        for (auto* hook = FirstHook(); hook != nullptr; hook = hook->next) {
            if (hook->identifier == identifier && hook->initialize != nullptr) return hook;
        }
        return nullptr;
    }

    static SubsystemHook* FindShutdown(unsigned identifier) {
        for (auto* hook = FirstHook(); hook != nullptr; hook = hook->next) {
            if (hook->identifier == identifier && hook->shutdown != nullptr) return hook;
        }
        return nullptr;
    }

    void InitializeDefinition(int index) {
        const unsigned identifier = DefinitionKey(index);
        auto* const hook = FindInitializer(identifier);
        // Native 6f0ddc/6f0de9 tests the cell, then reloads it for the call.
        if (hook != nullptr) hook->initialize(identifier);
    }

    void ShutdownDefinition(int index) {
        const unsigned identifier = DefinitionKey(index);
        auto* const hook = FindShutdown(identifier);
        // Native 6f7efc/6f7f0c retains the node, not the tested callback value.
        if (hook != nullptr) hook->shutdown(identifier);
    }
};
}

void SimSystem::InitializeSubsystems() {
    SubsystemProtocol(attributes).Initialize();
}

void SimSystem::ShutdownSubsystems() {
    SubsystemProtocol(attributes).Shutdown();
}
}

// CameraAI
NFS_BIND_CODE(0x00884ca0, nfs::sim::RegisterSubsystem<nfs::sim::kCameraAiHook, NFS_COPY_LOCATION(rdata_00895104)>);
NFS_DIAGNOSTIC_CODE(0x00884ca0, nfs::sim::RegisterSubsystem<nfs::sim::kCameraAiHook, NFS_COPY_LOCATION(rdata_00895104)>);
// VehicleSystem
NFS_BIND_CODE(0x00887910, nfs::sim::RegisterSubsystem<nfs::sim::kVehicleSystemHook, NFS_COPY_LOCATION(rdata_008AAAAC)>);
NFS_DIAGNOSTIC_CODE(0x00887910, nfs::sim::RegisterSubsystem<nfs::sim::kVehicleSystemHook, NFS_COPY_LOCATION(rdata_008AAAAC)>);
// SceneryModel
NFS_BIND_CODE(0x00887c00, nfs::sim::RegisterSubsystem<nfs::sim::kSceneryModelHook, NFS_COPY_LOCATION(rdata_008AABC4)>);
NFS_DIAGNOSTIC_CODE(0x00887c00, nfs::sim::RegisterSubsystem<nfs::sim::kSceneryModelHook, NFS_COPY_LOCATION(rdata_008AABC4)>);
// RigidBody
NFS_BIND_CODE(0x00887dd0, nfs::sim::RegisterSubsystem<nfs::sim::kRigidBodyHook, ::nfs::sim::kRigidBodyTypeName>);
NFS_DIAGNOSTIC_CODE(0x00887dd0, nfs::sim::RegisterSubsystem<nfs::sim::kRigidBodyHook, ::nfs::sim::kRigidBodyTypeName>);
// World
NFS_BIND_CODE(0x0088b390, nfs::sim::RegisterSubsystem<nfs::sim::kWorldHook, nfs::init::world_load_names::World>);
NFS_DIAGNOSTIC_CODE(0x0088b390, nfs::sim::RegisterSubsystem<nfs::sim::kWorldHook, nfs::init::world_load_names::World>);
// WRoadNetwork
NFS_BIND_CODE(0x0088d580, nfs::sim::RegisterSubsystem<nfs::sim::kRoadNetworkHook, NFS_COPY_LOCATION(rdata_008B5DF0)>);
NFS_DIAGNOSTIC_CODE(0x0088d580, nfs::sim::RegisterSubsystem<nfs::sim::kRoadNetworkHook, NFS_COPY_LOCATION(rdata_008B5DF0)>);
