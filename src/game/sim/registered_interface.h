#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::sim {
// A borrowed registry link shared by the object and task interfaces.
struct __attribute__((may_alias)) RegisteredInterface {
    unsigned volatile table;
    void* volatile registry;

    static RegisteredInterface* InitializeObject(void* storage, void* registry);
    static RegisteredInterface* InitializeTasks(void* storage, void* registry);
    // Bound AI interfaces register the address token at this+8 after the link.
    static RegisteredInterface* NFS_THISCALL InitializePursuit(RegisteredInterface*, void* registry)
        __attribute__((force_align_arg_pointer, noipa));
    static RegisteredInterface* NFS_THISCALL InitializeRoadBlock(RegisteredInterface*, void* registry)
        __attribute__((force_align_arg_pointer, noipa));
    static RegisteredInterface* NFS_THISCALL InitializeCause(RegisteredInterface*, void* registry)
        __attribute__((force_align_arg_pointer, noipa));
    // Publish the base link before registration; callbacks see the base table.
    static RegisteredInterface* InitializeRegistered(void* storage, void* registry,
                                                     unsigned typeKey, unsigned table);

    template <unsigned Identity, unsigned TypeKey, auto TableAddress>
    __attribute__((force_align_arg_pointer, noipa, no_icf))
    static RegisteredInterface* NFS_THISCALL InitializeRegisteredNative(
        void* storage, void* registry);

    // Null interfaces match only each other; otherwise identity is the shared registry.
    static unsigned SharesRegistry(const void* left, const void* right);
    // Each registry kind is identified by the address of its native key entry.
    enum class Kind : unsigned {
        Activity = 0x004028f0u,
        AIHelicopter = 0x00404060u,
        ArticulatedVehicle = 0x004040d0u,
        Attachable = 0x00402820u,
        Audible = 0x005dbd40u,
        Body = 0x004039d0u,
        BustedActivityBinding = 0x00445670u,
        BustedMeter = 0x005655f0u,
        CarAudio = 0x00694080u,
        Cause = 0x00405020u,
        Cheater = 0x00405240u,
        CollisionBody = 0x004039c0u,
        CollisionBounds = 0x00620c50u,
        CopManager = 0x00404d80u,
        CostToState = 0x005657b0u,
        Countdown = 0x004b4380u,
        Damageable = 0x00405000u,
        DamageableVehicle = 0x00620fd0u,
        DebugWatchCarHolder = 0x004678b0u,
        DragEngine = 0x0068a9e0u,
        DragTransmission = 0x0068a830u,
        DynamicsEntity = 0x00622540u,
        Engine = 0x00404020u,
        EngineDamage = 0x00604250u,
        EngineTemperatureGauge = 0x00565350u,
        Entity = 0x00667bd0u,
        EventObject = 0x005dadb0u,
        ExplosionPhysicsBinding = 0x00668160u,
        Feedback = 0x00621e10u,
        GenericMessage = 0x005650b0u,
        GetAwayMeter = 0x005654a0u,
        HeatMeter = 0x005658f0u,
        HudRoot = 0x00565030u,
        HumanAI = 0x00403770u,
        Inductable = 0x0068a910u,
        InfractionPanel = 0x00565aa0u,
        Input = 0x00403f90u,
        InputPlayer = 0x00403f80u,
        LeaderBoard = 0x00565740u,
        MenuZoneTrigger = 0x005659c0u,
        MilestoneBoard = 0x00565580u,
        Model = 0x0068b7e0u,
        NisCarControl = 0x00445650u,
        NisCarEngine = 0x00620460u,
        NitrousMeter = 0x005653c0u,
        OnlinePlayer = 0x00402840u,
        Perpetrator = 0x004037e0u,
        PhysicsObject = 0x006680f0u,
        PlaceableScenery = 0x00668430u,
        Player = 0x006200d0u,
        Pursuit = 0x004038c0u,
        PursuitAI = 0x004038e0u,
        PursuitBoard = 0x00565510u,
        RaceEngine = 0x00668390u,
        RaceInformation = 0x005656d0u,
        RaceOverMessage = 0x00565040u,
        Racer = 0x00403850u,
        RadarPanel = 0x00565a30u,
        RBVehicle = 0x004039e0u,
        Renderable = 0x00404ff0u,
        Reputation = 0x004060a0u,
        Resettable = 0x00620250u,
        RigidBody = 0x004039f0u,
        RoadBlock = 0x004038d0u,
        SceneryModel = 0x00620fe0u,
        Serviceable = 0x006e8160u,
        ShiftLight = 0x00565200u,
        Simable = 0x00402830u,
        SimpleBody = 0x00668400u,
        SimpleChopper = 0x00404050u,
        SmackablePhysicsBinding = 0x00668420u,
        SpeedbreakerMeter = 0x00565430u,
        Speedometer = 0x00565120u,
        Spikeable = 0x0068cc70u,
        SteeringWheel = 0x00627880u,
        Suspension = 0x00404040u,
        Tachometer = 0x00565190u,
        TachometerDrag = 0x00565270u,
        Taskable = 0x006e81c0u,
        TimeExtension = 0x00565660u,
        Tiptronic = 0x0068a8a0u,
        TrafficAI = 0x00403950u,
        TrafficManager = 0x00403a00u,
        Transmission = 0x00404010u,
        TriggerableModel = 0x00667d30u,
        TurboMeter = 0x005652e0u,
        Vehicle = 0x004040e0u,
        VehicleAI = 0x00403700u,
        VehicleSimulationTransition = 0x00668a90u,
        WrongWayWarning = 0x00565880u,
    };

    template <Kind Selected>
    __attribute__((always_inline)) static unsigned Key() {
        return CodeAddress(static_cast<unsigned>(Selected));
    }

    // The copied interface tables still refer to these distinct entry addresses.
    template <Kind Selected>
    __attribute__((noipa, no_icf)) static unsigned NativeKey();

    // Always publish the complete found pointer, including a miss, before
    // answering with the byte 0 or 1. The output may alias the borrowed link.
    unsigned char FindAndPublish(Kind kind, void** out);

    // typeKey is the relocated code identity, not its retail numeric value.
    unsigned char FindAndPublishKey(unsigned typeKey, void** out);
    unsigned char FindAndPublishKey(unsigned typeKey, volatile unsigned* out);

    // These entries retain the original output argument cell and raw EAX view.
    template <unsigned Identity, unsigned TypeKey>
    __attribute__((naked, noipa, no_icf))
    static unsigned NFS_THISCALL FindRegisteredNative(void* storage, void** out);

    // Each original entry fixes the type key and consumes only one out word.
    template <Kind Selected>
    __attribute__((force_align_arg_pointer))
    static unsigned char NFS_THISCALL FindNative(void* self, void** out) {
        return static_cast<RegisteredInterface*>(self)->FindAndPublish(Selected, out);
    }

    // 0x0040E620 retains its own native function identity for the Body key.
    __attribute__((force_align_arg_pointer))
    static unsigned char NFS_THISCALL FindBodyAliasNative(void* self, void** out);

    void* Release();
    static void NFS_THISCALL ReleaseStorage(void* storage);

private:
    static unsigned FindAndPublishArgument(RegisteredInterface* link,
                                           unsigned typeKey,
                                           const volatile unsigned* outputArgument);
};
static_assert(sizeof(RegisteredInterface) == 8);
static_assert(offsetof(RegisteredInterface, registry) == 4);
}  // namespace nfs::sim
