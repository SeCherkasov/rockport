#include "game/sim/registered_interface.h"
#include "game/sim/interface_registry.h"

#include "core/hook.h"
#include "core/original_data/shared/objects.h"
#include "game/sim/original_data/objects.h"

namespace nfs::sim {
namespace {
typedef unsigned InterfaceWord __attribute__((may_alias));

unsigned InterfaceKey(RegisteredInterface::Kind kind) {
    using Kind = RegisteredInterface::Kind;
    // CodeAddress relocates compile-time identities only. A runtime enum
    // passed directly through it would retain the retail address as its key.
    switch (kind) {
    case Kind::Activity: return RegisteredInterface::Key<Kind::Activity>();
    case Kind::AIHelicopter: return RegisteredInterface::Key<Kind::AIHelicopter>();
    case Kind::ArticulatedVehicle: return RegisteredInterface::Key<Kind::ArticulatedVehicle>();
    case Kind::Attachable: return RegisteredInterface::Key<Kind::Attachable>();
    case Kind::Audible: return RegisteredInterface::Key<Kind::Audible>();
    case Kind::Body: return RegisteredInterface::Key<Kind::Body>();
    case Kind::BustedActivityBinding: return RegisteredInterface::Key<Kind::BustedActivityBinding>();
    case Kind::BustedMeter: return RegisteredInterface::Key<Kind::BustedMeter>();
    case Kind::CarAudio: return RegisteredInterface::Key<Kind::CarAudio>();
    case Kind::Cause: return RegisteredInterface::Key<Kind::Cause>();
    case Kind::Cheater: return RegisteredInterface::Key<Kind::Cheater>();
    case Kind::CollisionBody: return RegisteredInterface::Key<Kind::CollisionBody>();
    case Kind::CollisionBounds: return RegisteredInterface::Key<Kind::CollisionBounds>();
    case Kind::CopManager: return RegisteredInterface::Key<Kind::CopManager>();
    case Kind::CostToState: return RegisteredInterface::Key<Kind::CostToState>();
    case Kind::Countdown: return RegisteredInterface::Key<Kind::Countdown>();
    case Kind::Damageable: return RegisteredInterface::Key<Kind::Damageable>();
    case Kind::DamageableVehicle: return RegisteredInterface::Key<Kind::DamageableVehicle>();
    case Kind::DebugWatchCarHolder: return RegisteredInterface::Key<Kind::DebugWatchCarHolder>();
    case Kind::DragEngine: return RegisteredInterface::Key<Kind::DragEngine>();
    case Kind::DragTransmission: return RegisteredInterface::Key<Kind::DragTransmission>();
    case Kind::DynamicsEntity: return RegisteredInterface::Key<Kind::DynamicsEntity>();
    case Kind::Engine: return RegisteredInterface::Key<Kind::Engine>();
    case Kind::EngineDamage: return RegisteredInterface::Key<Kind::EngineDamage>();
    case Kind::EngineTemperatureGauge: return RegisteredInterface::Key<Kind::EngineTemperatureGauge>();
    case Kind::Entity: return RegisteredInterface::Key<Kind::Entity>();
    case Kind::EventObject: return RegisteredInterface::Key<Kind::EventObject>();
    case Kind::ExplosionPhysicsBinding: return RegisteredInterface::Key<Kind::ExplosionPhysicsBinding>();
    case Kind::Feedback: return RegisteredInterface::Key<Kind::Feedback>();
    case Kind::GenericMessage: return RegisteredInterface::Key<Kind::GenericMessage>();
    case Kind::GetAwayMeter: return RegisteredInterface::Key<Kind::GetAwayMeter>();
    case Kind::HeatMeter: return RegisteredInterface::Key<Kind::HeatMeter>();
    case Kind::HudRoot: return RegisteredInterface::Key<Kind::HudRoot>();
    case Kind::HumanAI: return RegisteredInterface::Key<Kind::HumanAI>();
    case Kind::Inductable: return RegisteredInterface::Key<Kind::Inductable>();
    case Kind::InfractionPanel: return RegisteredInterface::Key<Kind::InfractionPanel>();
    case Kind::Input: return RegisteredInterface::Key<Kind::Input>();
    case Kind::InputPlayer: return RegisteredInterface::Key<Kind::InputPlayer>();
    case Kind::LeaderBoard: return RegisteredInterface::Key<Kind::LeaderBoard>();
    case Kind::MenuZoneTrigger: return RegisteredInterface::Key<Kind::MenuZoneTrigger>();
    case Kind::MilestoneBoard: return RegisteredInterface::Key<Kind::MilestoneBoard>();
    case Kind::Model: return RegisteredInterface::Key<Kind::Model>();
    case Kind::NisCarControl: return RegisteredInterface::Key<Kind::NisCarControl>();
    case Kind::NisCarEngine: return RegisteredInterface::Key<Kind::NisCarEngine>();
    case Kind::NitrousMeter: return RegisteredInterface::Key<Kind::NitrousMeter>();
    case Kind::OnlinePlayer: return RegisteredInterface::Key<Kind::OnlinePlayer>();
    case Kind::Perpetrator: return RegisteredInterface::Key<Kind::Perpetrator>();
    case Kind::PhysicsObject: return RegisteredInterface::Key<Kind::PhysicsObject>();
    case Kind::PlaceableScenery: return RegisteredInterface::Key<Kind::PlaceableScenery>();
    case Kind::Player: return RegisteredInterface::Key<Kind::Player>();
    case Kind::Pursuit: return RegisteredInterface::Key<Kind::Pursuit>();
    case Kind::PursuitAI: return RegisteredInterface::Key<Kind::PursuitAI>();
    case Kind::PursuitBoard: return RegisteredInterface::Key<Kind::PursuitBoard>();
    case Kind::RaceEngine: return RegisteredInterface::Key<Kind::RaceEngine>();
    case Kind::RaceInformation: return RegisteredInterface::Key<Kind::RaceInformation>();
    case Kind::RaceOverMessage: return RegisteredInterface::Key<Kind::RaceOverMessage>();
    case Kind::Racer: return RegisteredInterface::Key<Kind::Racer>();
    case Kind::RadarPanel: return RegisteredInterface::Key<Kind::RadarPanel>();
    case Kind::RBVehicle: return RegisteredInterface::Key<Kind::RBVehicle>();
    case Kind::Renderable: return RegisteredInterface::Key<Kind::Renderable>();
    case Kind::Reputation: return RegisteredInterface::Key<Kind::Reputation>();
    case Kind::Resettable: return RegisteredInterface::Key<Kind::Resettable>();
    case Kind::RigidBody: return RegisteredInterface::Key<Kind::RigidBody>();
    case Kind::RoadBlock: return RegisteredInterface::Key<Kind::RoadBlock>();
    case Kind::SceneryModel: return RegisteredInterface::Key<Kind::SceneryModel>();
    case Kind::Serviceable: return RegisteredInterface::Key<Kind::Serviceable>();
    case Kind::ShiftLight: return RegisteredInterface::Key<Kind::ShiftLight>();
    case Kind::Simable: return RegisteredInterface::Key<Kind::Simable>();
    case Kind::SimpleBody: return RegisteredInterface::Key<Kind::SimpleBody>();
    case Kind::SimpleChopper: return RegisteredInterface::Key<Kind::SimpleChopper>();
    case Kind::SmackablePhysicsBinding: return RegisteredInterface::Key<Kind::SmackablePhysicsBinding>();
    case Kind::SpeedbreakerMeter: return RegisteredInterface::Key<Kind::SpeedbreakerMeter>();
    case Kind::Speedometer: return RegisteredInterface::Key<Kind::Speedometer>();
    case Kind::Spikeable: return RegisteredInterface::Key<Kind::Spikeable>();
    case Kind::SteeringWheel: return RegisteredInterface::Key<Kind::SteeringWheel>();
    case Kind::Suspension: return RegisteredInterface::Key<Kind::Suspension>();
    case Kind::Tachometer: return RegisteredInterface::Key<Kind::Tachometer>();
    case Kind::TachometerDrag: return RegisteredInterface::Key<Kind::TachometerDrag>();
    case Kind::Taskable: return RegisteredInterface::Key<Kind::Taskable>();
    case Kind::TimeExtension: return RegisteredInterface::Key<Kind::TimeExtension>();
    case Kind::Tiptronic: return RegisteredInterface::Key<Kind::Tiptronic>();
    case Kind::TrafficAI: return RegisteredInterface::Key<Kind::TrafficAI>();
    case Kind::TrafficManager: return RegisteredInterface::Key<Kind::TrafficManager>();
    case Kind::Transmission: return RegisteredInterface::Key<Kind::Transmission>();
    case Kind::TriggerableModel: return RegisteredInterface::Key<Kind::TriggerableModel>();
    case Kind::TurboMeter: return RegisteredInterface::Key<Kind::TurboMeter>();
    case Kind::Vehicle: return RegisteredInterface::Key<Kind::Vehicle>();
    case Kind::VehicleAI: return RegisteredInterface::Key<Kind::VehicleAI>();
    case Kind::VehicleSimulationTransition: return RegisteredInterface::Key<Kind::VehicleSimulationTransition>();
    case Kind::WrongWayWarning: return RegisteredInterface::Key<Kind::WrongWayWarning>();
    }
    return static_cast<unsigned>(kind);
}
}  // namespace

template <RegisteredInterface::Kind Selected>
unsigned RegisteredInterface::NativeKey() {
    return Key<Selected>();
}

RegisteredInterface* RegisteredInterface::InitializeRegistered(
    void* storage, void* registry, unsigned key, unsigned selectedTable) {
    auto* const link = static_cast<RegisteredInterface*>(storage);
    link->table = NFS_AT(sharedUnitAndBaseInterface, 4u);
    link->registry = registry;
    static_cast<InterfaceRegistry*>(registry)->Insert(key, link);
    link->table = selectedTable;
    return link;
}
RegisteredInterface* RegisteredInterface::InitializeObject(void* storage, void* registry) {
    return InitializeRegistered(storage, registry, Key<Kind::Serviceable>(),
                      NFS_AT(rdata_008B03CC, 0x10u));
}
RegisteredInterface* RegisteredInterface::InitializeTasks(void* storage, void* registry) {
    return InitializeRegistered(storage, registry, Key<Kind::Taskable>(),
                      NFS_AT(rdata_008B03CC, 0x18u));
}
unsigned RegisteredInterface::SharesRegistry(const void* left, const void* right) {
    if (left == nullptr) return right == nullptr ? 1u : 0u;
    if (right == nullptr) return 0u;
    void* leftRegistry = static_cast<const RegisteredInterface*>(left)->registry;
    // Materialize the left volatile read before evaluating the right link.
    asm volatile("" : "+r"(leftRegistry) :: "memory");
    void* const rightRegistry = static_cast<const RegisteredInterface*>(right)->registry;
    return leftRegistry == rightRegistry ? 1u : 0u;
}
unsigned char RegisteredInterface::FindAndPublish(Kind kind, void** out) {
    return FindAndPublishKey(InterfaceKey(kind), out);
}
unsigned char RegisteredInterface::FindAndPublishKey(unsigned typeKey, void** out) {
    const unsigned output = reinterpret_cast<unsigned>(out);
    return static_cast<unsigned char>(FindAndPublishArgument(this, typeKey, &output));
}
unsigned char RegisteredInterface::FindAndPublishKey(
    unsigned typeKey, volatile unsigned* out) {
    const unsigned output = reinterpret_cast<unsigned>(out);
    return static_cast<unsigned char>(FindAndPublishArgument(this, typeKey, &output));
}
unsigned RegisteredInterface::FindAndPublishArgument(
    RegisteredInterface* link, unsigned typeKey,
    const volatile unsigned* outputArgument) {
    void* const found = static_cast<InterfaceRegistry*>(link->registry)->Find(typeKey);
    // The native S4 output cell is read after lookup and may alias the registry.
    const unsigned output =
        *reinterpret_cast<const volatile InterfaceWord*>(outputArgument);
    const unsigned word = reinterpret_cast<unsigned>(found);
    *reinterpret_cast<volatile InterfaceWord*>(output) = word;
    // SETNE AL replaces only the low byte of the full lookup pointer.
    return (word & 0xffffff00u) | static_cast<unsigned>(found != nullptr);
}

void* RegisteredInterface::Release() {
    table = NFS_AT(sharedUnitAndBaseInterface, 4u);
    return static_cast<InterfaceRegistry*>(registry)->Remove(this);
}
void NFS_THISCALL RegisteredInterface::ReleaseStorage(void* storage) {
    static_cast<RegisteredInterface*>(storage)->Release();
}
}  // namespace nfs::sim

using InterfaceKind = nfs::sim::RegisteredInterface::Kind;

NFS_BIND_CODE(0x00402820, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::Attachable>);
NFS_DIAGNOSTIC_CODE(0x00402820, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::Attachable>);
NFS_BIND_CODE(0x00402830, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::Simable>);
NFS_DIAGNOSTIC_CODE(0x00402830, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::Simable>);
NFS_BIND_CODE(0x004028f0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::Activity>);
NFS_DIAGNOSTIC_CODE(0x004028f0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::Activity>);
NFS_BIND_CODE(0x00403700, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::VehicleAI>);
NFS_DIAGNOSTIC_CODE(0x00403700, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::VehicleAI>);
NFS_BIND_CODE(0x00403770, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::HumanAI>);
NFS_DIAGNOSTIC_CODE(0x00403770, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::HumanAI>);
NFS_BIND_CODE(0x004037e0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::Perpetrator>);
NFS_DIAGNOSTIC_CODE(0x004037e0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::Perpetrator>);
NFS_BIND_CODE(0x00403850, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::Racer>);
NFS_DIAGNOSTIC_CODE(0x00403850, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::Racer>);
NFS_BIND_CODE(0x004038c0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::Pursuit>);
NFS_DIAGNOSTIC_CODE(0x004038c0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::Pursuit>);
NFS_BIND_CODE(0x004038d0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::RoadBlock>);
NFS_DIAGNOSTIC_CODE(0x004038d0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::RoadBlock>);
NFS_BIND_CODE(0x004038e0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::PursuitAI>);
NFS_DIAGNOSTIC_CODE(0x004038e0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::PursuitAI>);
NFS_BIND_CODE(0x00403950, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::TrafficAI>);
NFS_DIAGNOSTIC_CODE(0x00403950, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::TrafficAI>);
NFS_BIND_CODE(0x004039c0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::CollisionBody>);
NFS_DIAGNOSTIC_CODE(0x004039c0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::CollisionBody>);
NFS_BIND_CODE(0x004039d0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::Body>);
NFS_DIAGNOSTIC_CODE(0x004039d0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::Body>);
NFS_BIND_CODE(0x004039e0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::RBVehicle>);
NFS_DIAGNOSTIC_CODE(0x004039e0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::RBVehicle>);
NFS_BIND_CODE(0x004039f0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::RigidBody>);
NFS_DIAGNOSTIC_CODE(0x004039f0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::RigidBody>);
NFS_BIND_CODE(0x00403a00, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::TrafficManager>);
NFS_DIAGNOSTIC_CODE(0x00403a00, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::TrafficManager>);
NFS_BIND_CODE(0x00403f80, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::InputPlayer>);
NFS_DIAGNOSTIC_CODE(0x00403f80, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::InputPlayer>);
NFS_BIND_CODE(0x00403f90, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::Input>);
NFS_DIAGNOSTIC_CODE(0x00403f90, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::Input>);
NFS_BIND_CODE(0x00404010, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::Transmission>);
NFS_DIAGNOSTIC_CODE(0x00404010, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::Transmission>);
NFS_BIND_CODE(0x00404020, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::Engine>);
NFS_DIAGNOSTIC_CODE(0x00404020, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::Engine>);
NFS_BIND_CODE(0x00404040, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::Suspension>);
NFS_DIAGNOSTIC_CODE(0x00404040, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::Suspension>);
NFS_BIND_CODE(0x00404050, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::SimpleChopper>);
NFS_DIAGNOSTIC_CODE(0x00404050, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::SimpleChopper>);
NFS_BIND_CODE(0x00404060, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::AIHelicopter>);
NFS_DIAGNOSTIC_CODE(0x00404060, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::AIHelicopter>);
NFS_BIND_CODE(0x004040d0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::ArticulatedVehicle>);
NFS_DIAGNOSTIC_CODE(0x004040d0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::ArticulatedVehicle>);
NFS_BIND_CODE(0x004040e0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::Vehicle>);
NFS_DIAGNOSTIC_CODE(0x004040e0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::Vehicle>);
NFS_BIND_CODE(0x00404d80, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::CopManager>);
NFS_DIAGNOSTIC_CODE(0x00404d80, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::CopManager>);
NFS_BIND_CODE(0x00404ff0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::Renderable>);
NFS_DIAGNOSTIC_CODE(0x00404ff0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::Renderable>);
NFS_BIND_CODE(0x00405000, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::Damageable>);
NFS_DIAGNOSTIC_CODE(0x00405000, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::Damageable>);
NFS_BIND_CODE(0x00405020, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::Cause>);
NFS_DIAGNOSTIC_CODE(0x00405020, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::Cause>);
NFS_BIND_CODE(0x00405240, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::Cheater>);
NFS_DIAGNOSTIC_CODE(0x00405240, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::Cheater>);
NFS_BIND_CODE(0x004060a0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::Reputation>);
NFS_DIAGNOSTIC_CODE(0x004060a0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::Reputation>);
NFS_BIND_CODE(0x00445650, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::NisCarControl>);
NFS_DIAGNOSTIC_CODE(0x00445650, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::NisCarControl>);
NFS_BIND_CODE(0x005650b0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::GenericMessage>);
NFS_DIAGNOSTIC_CODE(0x005650b0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::GenericMessage>);
NFS_BIND_CODE(0x00565270, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::TachometerDrag>);
NFS_DIAGNOSTIC_CODE(0x00565270, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::TachometerDrag>);
NFS_BIND_CODE(0x005654a0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::GetAwayMeter>);
NFS_DIAGNOSTIC_CODE(0x005654a0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::GetAwayMeter>);
NFS_BIND_CODE(0x005dbd40, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::Audible>);
NFS_DIAGNOSTIC_CODE(0x005dbd40, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::Audible>);
NFS_BIND_CODE(0x00604250, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::EngineDamage>);
NFS_DIAGNOSTIC_CODE(0x00604250, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::EngineDamage>);
NFS_BIND_CODE(0x006200d0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::Player>);
NFS_DIAGNOSTIC_CODE(0x006200d0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::Player>);
NFS_BIND_CODE(0x00620250, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::Resettable>);
NFS_DIAGNOSTIC_CODE(0x00620250, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::Resettable>);
NFS_BIND_CODE(0x00620460, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::NisCarEngine>);
NFS_DIAGNOSTIC_CODE(0x00620460, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::NisCarEngine>);
NFS_BIND_CODE(0x00620c50, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::CollisionBounds>);
NFS_DIAGNOSTIC_CODE(0x00620c50, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::CollisionBounds>);
NFS_BIND_CODE(0x00620fd0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::DamageableVehicle>);
NFS_DIAGNOSTIC_CODE(0x00620fd0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::DamageableVehicle>);
NFS_BIND_CODE(0x00620fe0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::SceneryModel>);
NFS_DIAGNOSTIC_CODE(0x00620fe0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::SceneryModel>);
NFS_BIND_CODE(0x00621e10, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::Feedback>);
NFS_DIAGNOSTIC_CODE(0x00621e10, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::Feedback>);
NFS_BIND_CODE(0x00622540, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::DynamicsEntity>);
NFS_DIAGNOSTIC_CODE(0x00622540, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::DynamicsEntity>);
NFS_BIND_CODE(0x00627880, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::SteeringWheel>);
NFS_DIAGNOSTIC_CODE(0x00627880, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::SteeringWheel>);
NFS_BIND_CODE(0x00667bd0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::Entity>);
NFS_DIAGNOSTIC_CODE(0x00667bd0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::Entity>);
NFS_BIND_CODE(0x00667d30, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::TriggerableModel>);
NFS_DIAGNOSTIC_CODE(0x00667d30, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::TriggerableModel>);
NFS_BIND_CODE(0x00668390, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::RaceEngine>);
NFS_DIAGNOSTIC_CODE(0x00668390, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::RaceEngine>);
NFS_BIND_CODE(0x00668400, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::SimpleBody>);
NFS_DIAGNOSTIC_CODE(0x00668400, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::SimpleBody>);
NFS_BIND_CODE(0x0068a830, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::DragTransmission>);
NFS_DIAGNOSTIC_CODE(0x0068a830, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::DragTransmission>);
NFS_BIND_CODE(0x0068a8a0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::Tiptronic>);
NFS_DIAGNOSTIC_CODE(0x0068a8a0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::Tiptronic>);
NFS_BIND_CODE(0x0068a910, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::Inductable>);
NFS_DIAGNOSTIC_CODE(0x0068a910, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::Inductable>);
NFS_BIND_CODE(0x0068a9e0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::DragEngine>);
NFS_DIAGNOSTIC_CODE(0x0068a9e0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::DragEngine>);
NFS_BIND_CODE(0x0068b7e0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::Model>);
NFS_DIAGNOSTIC_CODE(0x0068b7e0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::Model>);
NFS_BIND_CODE(0x0068cc70, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::Spikeable>);
NFS_DIAGNOSTIC_CODE(0x0068cc70, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::Spikeable>);
NFS_BIND_CODE(0x00694080, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::CarAudio>);
NFS_DIAGNOSTIC_CODE(0x00694080, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::CarAudio>);
NFS_BIND_CODE(0x006e8160, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::Serviceable>);
NFS_DIAGNOSTIC_CODE(0x006e8160, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::Serviceable>);
NFS_BIND_CODE(0x006e81c0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::Taskable>);
NFS_DIAGNOSTIC_CODE(0x006e81c0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::Taskable>);

NFS_BIND_CODE(0x00565030, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::HudRoot>);
NFS_DIAGNOSTIC_CODE(0x00565030, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::HudRoot>);
NFS_BIND_CODE(0x00565040, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::RaceOverMessage>);
NFS_DIAGNOSTIC_CODE(0x00565040, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::RaceOverMessage>);
NFS_BIND_CODE(0x00565120, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::Speedometer>);
NFS_DIAGNOSTIC_CODE(0x00565120, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::Speedometer>);
NFS_BIND_CODE(0x00565190, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::Tachometer>);
NFS_DIAGNOSTIC_CODE(0x00565190, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::Tachometer>);
NFS_BIND_CODE(0x00565200, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::ShiftLight>);
NFS_DIAGNOSTIC_CODE(0x00565200, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::ShiftLight>);
NFS_BIND_CODE(0x005652e0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::TurboMeter>);
NFS_DIAGNOSTIC_CODE(0x005652e0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::TurboMeter>);
NFS_BIND_CODE(0x00565350, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::EngineTemperatureGauge>);
NFS_DIAGNOSTIC_CODE(0x00565350, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::EngineTemperatureGauge>);
NFS_BIND_CODE(0x005653c0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::NitrousMeter>);
NFS_DIAGNOSTIC_CODE(0x005653c0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::NitrousMeter>);
NFS_BIND_CODE(0x00565430, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::SpeedbreakerMeter>);
NFS_DIAGNOSTIC_CODE(0x00565430, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::SpeedbreakerMeter>);
NFS_BIND_CODE(0x00565510, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::PursuitBoard>);
NFS_DIAGNOSTIC_CODE(0x00565510, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::PursuitBoard>);
NFS_BIND_CODE(0x00565580, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::MilestoneBoard>);
NFS_DIAGNOSTIC_CODE(0x00565580, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::MilestoneBoard>);
NFS_BIND_CODE(0x005655f0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::BustedMeter>);
NFS_DIAGNOSTIC_CODE(0x005655f0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::BustedMeter>);
NFS_BIND_CODE(0x00565660, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::TimeExtension>);
NFS_DIAGNOSTIC_CODE(0x00565660, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::TimeExtension>);
NFS_BIND_CODE(0x005656d0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::RaceInformation>);
NFS_DIAGNOSTIC_CODE(0x005656d0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::RaceInformation>);
NFS_BIND_CODE(0x00565740, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::LeaderBoard>);
NFS_DIAGNOSTIC_CODE(0x00565740, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::LeaderBoard>);
NFS_BIND_CODE(0x005657b0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::CostToState>);
NFS_DIAGNOSTIC_CODE(0x005657b0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::CostToState>);
NFS_BIND_CODE(0x00565880, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::WrongWayWarning>);
NFS_DIAGNOSTIC_CODE(0x00565880, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::WrongWayWarning>);
NFS_BIND_CODE(0x005658f0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::HeatMeter>);
NFS_DIAGNOSTIC_CODE(0x005658f0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::HeatMeter>);
NFS_BIND_CODE(0x005659c0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::MenuZoneTrigger>);
NFS_DIAGNOSTIC_CODE(0x005659c0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::MenuZoneTrigger>);
NFS_BIND_CODE(0x00565a30, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::RadarPanel>);
NFS_DIAGNOSTIC_CODE(0x00565a30, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::RadarPanel>);
NFS_BIND_CODE(0x00565aa0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::InfractionPanel>);
NFS_DIAGNOSTIC_CODE(0x00565aa0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::InfractionPanel>);

NFS_BIND_CODE(0x00402840, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::OnlinePlayer>);
NFS_DIAGNOSTIC_CODE(0x00402840, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::OnlinePlayer>);
NFS_BIND_CODE(0x00445670, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::BustedActivityBinding>);
NFS_DIAGNOSTIC_CODE(0x00445670, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::BustedActivityBinding>);
NFS_BIND_CODE(0x004b4380, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::Countdown>);
NFS_DIAGNOSTIC_CODE(0x004b4380, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::Countdown>);
NFS_BIND_CODE(0x005dadb0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::EventObject>);
NFS_DIAGNOSTIC_CODE(0x005dadb0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::EventObject>);
NFS_BIND_CODE(0x006680f0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::PhysicsObject>);
NFS_DIAGNOSTIC_CODE(0x006680f0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::PhysicsObject>);
NFS_BIND_CODE(0x00668160, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::ExplosionPhysicsBinding>);
NFS_DIAGNOSTIC_CODE(0x00668160, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::ExplosionPhysicsBinding>);
NFS_BIND_CODE(0x00668420, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::SmackablePhysicsBinding>);
NFS_DIAGNOSTIC_CODE(0x00668420, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::SmackablePhysicsBinding>);
NFS_BIND_CODE(0x00668430, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::PlaceableScenery>);
NFS_DIAGNOSTIC_CODE(0x00668430, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::PlaceableScenery>);
NFS_BIND_CODE(0x004678b0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::DebugWatchCarHolder>);
NFS_DIAGNOSTIC_CODE(0x004678b0, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::DebugWatchCarHolder>);
NFS_BIND_CODE(0x00668a90, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::VehicleSimulationTransition>);
NFS_DIAGNOSTIC_CODE(0x00668a90, nfs::sim::RegisteredInterface::NativeKey<InterfaceKind::VehicleSimulationTransition>);
