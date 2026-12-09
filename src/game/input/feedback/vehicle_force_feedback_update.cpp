#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/attrib/collections/shared_surface_storage.h"
#include "game/time/published_clock_ticks.h"
#include "game/input/feedback/force_feedback_constants.h"
#include "game/sim/registered_interface.h"
#include "game/sim/interface_registry.h"
#include "game/input/feedback/vehicle_force_feedback.h"

#include "game/input/devices/steering_device.h"
#include "game/input/devices/device_runtime_slots.h"
#include "game/input/feedback/force_feedback_channels.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/race/status/active_race.h"
#include "core/original.h"
#include "game/init/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
float Smaller(float left, float right);
float Clamp_401d70(float value, float low, float high);
}


namespace nfs::input {
namespace {

template <class T>
volatile T& Field(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(base) + offset);
}

template <class T>
volatile T& GlobalValue(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    const unsigned table = Field<unsigned>(object, 0);
    return *reinterpret_cast<Fn* const volatile*>(table + offset);
}

using HasKindFn = int NFS_THISCALL(void*, int, int);
using QueryInterfaceFn = void NFS_THISCALL(void*, void**);
using PlayerFn = void*(int);
using AttributeFn = int* NFS_THISCALL(void*);
using BoolFn = bool NFS_THISCALL(void*);
using BoolAtFn = bool NFS_THISCALL(void*, int);
using GetFn = void* NFS_THISCALL(void*);
using GetAtFn = void* NFS_THISCALL(void*, int);
using ValueFn = long double NFS_THISCALL(void*);
using ValueAtFn = long double NFS_THISCALL(void*, int);

void* SteeringOwner() {
    return ActiveSteeringDevice();
}

long double Constant(unsigned address) {
    return GlobalValue<float>(address);
}

// The original FST rounds the slot but carries its unrounded value onward.
void StoreAndKeep(volatile float& destination, long double value) {
    asm volatile("fsts %0" : "=m"(destination) : "t"(value) : "memory");
}

long double Load(const volatile float& value) {
    long double result;
    asm volatile("flds %1" : "=t"(result) : "m"(value) : "memory");
    return result;
}

}  // namespace

void VehicleForceFeedback::Update(void* source) {
    auto* const fields = static_cast<volatile VehicleForceFeedback*>(this);
    const int initialChannel = fields->channel;
    auto* const initialOwner = static_cast<SteeringDevice*>(SteeringOwner());
    if (!initialOwner->HasDevice(static_cast<unsigned>(initialChannel))) {
        return;
    }
    if (!Slot<BoolFn>(this, 0xc)(this)) {
        return;
    }

    void* const state = Slot<GetFn>(source, 0x14)(source);
    void* const registry = GlobalValue<void*>(NFS_AT(bss_0092C678));
    void* face = nullptr;
    if (registry != nullptr) {
        void* const list = Field<void*>(registry, 4);
        face = static_cast<sim::InterfaceRegistry*>(list)->Find(CodeAddress(0x006200e0u));
    }
    if (Field<unsigned char>(state, 4) == 0 || face == nullptr ||
        Slot<BoolFn>(face, 8)(face)) {
        Reset();
        return;
    }

    void* const vehicle = Slot<GetFn>(source, 4)(source);
    if (vehicle == nullptr) {
        Reset();
        return;
    }
    void* engine = nullptr;
    static_cast<::nfs::sim::RegisteredInterface*>(vehicle)->FindAndPublishKey(
        ::nfs::CodeAddress(0x004040e0u), &engine);
    if (engine == nullptr) {
        Reset();
        return;
    }
    void* drive = nullptr;
    CodeAt<QueryInterfaceFn>(0x0040e4e0u)(engine, &drive);
    if (drive == nullptr) {
        Reset();
        return;
    }

    // These are the native base-ESP slots +1c, +14 and +10. The Smaller
    // and Clamp results target +14/+10 after accounting for unpopped args.
    volatile float speed;
    const long double wideSpeed = Slot<ValueFn>(engine, 0x90)(engine);
    StoreAndKeep(speed, wideSpeed);
    long double magnitude = wideSpeed * Constant(NFS_AT(earlySharedFloat0p05));
    if (magnitude < Constant(NFS_AT(sharedFloatZero))) {
        magnitude = -magnitude;
    }
    volatile float load = static_cast<float>(magnitude);
    load = ::nfs::math::Smaller(1.0f, load);

    if (race::IsDragRaceActive()) {
        const int index = fields->channel;
        auto* const owner = static_cast<ForceFeedbackChannels*>(SteeringOwner());
        owner->ApplyCondition(index, 0, 0x1e54, 0x1e54);
    } else {
        const int amount = ::nfs::math::IntegerConversion::ToInt32(
            Load(load) * VehicleForceLoadScale());
        const int index = fields->channel;
        auto* const owner = static_cast<ForceFeedbackChannels*>(SteeringOwner());
        owner->ApplyCondition(index, 0, amount, 0xdc9);
    }

    volatile float level = static_cast<float>(Slot<ValueAtFn>(drive, 0x38)(drive, 0));
    const long double secondLevel = Slot<ValueAtFn>(drive, 0x38)(drive, 1);
    const long double sum = secondLevel + Load(level);
    if (__builtin_fabsl(Load(speed)) > Constant(NFS_AT(sharedUnitAndBaseInterface))) {
        volatile float scaled = static_cast<float>(
            sum * Constant(NFS_AT(earlySharedFloatHundred)));
        level = ::nfs::math::Clamp_401d70(scaled, -255.0f, 255.0f);
    } else {
        level = 0.0f;
    }

    void* const player = CodeAt<PlayerFn>(0x00425200u)(0);
    bool sendHeading = false;
    long double heading = 0.0L;
    if (player != nullptr && Slot<BoolFn>(player, 0x40)(player)) {
        const int index = fields->channel;
        void* const owner = SteeringOwner();
        if (CodeAt<HasKindFn>(0x006ca130u)(owner, index, 2) == 0) {
            heading = Load(level) * Constant(NFS_AT(rdata_008A7DE0));
            sendHeading = true;
        }
    } else {
        const bool drag = race::IsDragRaceActive() != 0;
        // This branch captures the owner before the channel load.
        void* const owner = SteeringOwner();
        const int index = fields->channel;
        if (drag) {
            static_cast<ForceFeedbackChannels*>(owner)->
                StopBankEffectIfPlaying(index, 2u, 0);
        } else if (CodeAt<HasKindFn>(0x006ca130u)(owner, index, 2) == 0) {
            heading = Load(level) * Constant(NFS_AT(rdata_008A7A68));
            sendHeading = true;
        }
    }
    if (sendHeading) {
        const int amount = ::nfs::math::IntegerConversion::ToInt32(heading);
        const int index = fields->channel;
        auto* const owner = static_cast<ForceFeedbackChannels*>(SteeringOwner());
        owner->ApplyHeadingMagnitude(index, amount, 0x10e);
    }

    const int rest = ::nfs::math::IntegerConversion::ToInt32(
        (Constant(NFS_AT(sharedUnitAndBaseInterface)) - Load(load)) *
        VehicleForceLoadScale());
    {
        const int index = fields->channel;
        auto* const owner = static_cast<ForceFeedbackChannels*>(SteeringOwner());
        owner->ApplyPairedCondition(index, rest);
    }

    if (!Slot<BoolAtFn>(drive, 0x24)(drive, 0) &&
        !Slot<BoolAtFn>(drive, 0x24)(drive, 1)) {
        const int index = fields->channel;
        void* const owner = SteeringOwner();
        if (static_cast<const ForceFeedbackChannels*>(owner)->
                QueryForceState(index, 9) == 0) {
            const int freshIndex = fields->channel;
            auto* const freshOwner = static_cast<ForceFeedbackChannels*>(SteeringOwner());
            freshOwner->Suspend(freshIndex);
        }
    } else {
        const int index = fields->channel;
        void* const owner = SteeringOwner();
        if (static_cast<const ForceFeedbackChannels*>(owner)->
                QueryForceState(index, 9) != 0) {
            const int freshIndex = fields->channel;
            auto* const freshOwner = static_cast<ForceFeedbackChannels*>(SteeringOwner());
            freshOwner->Resume(freshIndex);
        }
    }

    const unsigned historyOffset = static_cast<unsigned>(fields->channel) * 4u;
    const long double drift =
        Load(GlobalValue<float>(NFS_AT(bss_00920E40) + historyOffset)) - Load(speed);
    StoreAndKeep(level, drift);
    if (__builtin_fabsl(drift) > Constant(NFS_AT(earlySharedFloatFour))) {
        // Native FILD32 is signed even though the global's storage is raw.
        const int ticks = GlobalValue<int>(NFS_AT(publishedWorldClockTicks));
        const long double now = static_cast<long double>(ticks) *
                                Constant(NFS_AT(sharedQuarterMillisecond));
        const long double since = now -
            Load(GlobalValue<float>(NFS_AT(bss_00920E38) + historyOffset));
        if (since < Constant(NFS_AT(sharedFloatZero))) {
            GlobalValue<unsigned>(NFS_AT(bss_00920E38) + historyOffset) = 0;
        } else if (since >= Constant(NFS_AT(sharedFloat0p15))) {
            const unsigned stampOffset = static_cast<unsigned>(fields->channel) * 4u;
            GlobalValue<float>(NFS_AT(bss_00920E38) + stampOffset) =
                static_cast<float>(now);
            volatile float over = static_cast<float>(
                (Load(level) - Constant(NFS_AT(earlySharedFloatFour))) *
                Constant(NFS_AT(sharedFloatOneFifteenth)));
            const long double picked = ::nfs::math::Smaller(1.0f, over);
            const int amount = ::nfs::math::IntegerConversion::ToInt32(
                picked * Constant(NFS_AT(sharedFloat9000)));
            const int index = fields->channel;
            auto* const owner = static_cast<ForceFeedbackChannels*>(SteeringOwner());
            owner->AccumulateSquare(index, amount);
        }
    }

    void* const left = Slot<BoolAtFn>(drive, 0x24)(drive, 0)
        ? Slot<GetAtFn>(drive, 0x44)(drive, 0)
        : reinterpret_cast<void*>(::nfs::attrib::SharedSurfaceHandleAddress());
    void* const right = Slot<BoolAtFn>(drive, 0x24)(drive, 1)
        ? Slot<GetAtFn>(drive, 0x44)(drive, 1)
        : reinterpret_cast<void*>(::nfs::attrib::SharedSurfaceHandleAddress());
    const int gear = *CodeAt<AttributeFn>(0x0062a500u)(left);
    void* const rightInfo = Field<void*>(right, 8);
    void* const leftInfo = Field<void*>(left, 8);
    const unsigned rightWear = Field<unsigned char>(rightInfo, 0xfa);
    const unsigned leftWear = Field<unsigned char>(leftInfo, 0xfa);
    const unsigned rightPeriod = Field<unsigned short>(rightInfo, 0xf8);
    const int wear = static_cast<int>((rightWear + leftWear) / 2u);
    const unsigned leftPeriod = Field<unsigned short>(leftInfo, 0xf8);
    const int average = static_cast<int>((rightPeriod + leftPeriod) / 2u);
    const int mode = gear == 2 ? 2 : (gear == 1 ? 1 : 0);
    const int amount = ::nfs::math::IntegerConversion::ToInt32(
        static_cast<long double>(wear) * Load(load) *
        Constant(NFS_AT(rdata_008A7A68)));
    // Native captures the owner before the channel for this final publication.
    auto* const owner = static_cast<ForceFeedbackChannels*>(SteeringOwner());
    const int index = fields->channel;
    owner->PlayPeriodic(index, mode, amount, average);

    const long double currentSpeed = Load(speed);
    const unsigned finalOffset = static_cast<unsigned>(fields->channel) * 4u;
    GlobalValue<float>(NFS_AT(bss_00920E40) + finalOffset) =
        static_cast<float>(currentSpeed);
}

}  // namespace nfs::input
