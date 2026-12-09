#include "core/original_data/shared/simulation_dispatch_tables.h"
#include "game/world/parameters/parameteraccessorblendbydistance.h"
#include "game/world/parameters/weather_parameter_slots.h"

#include "core/hook.h"
#include "game/array/element_lifetime.h"
#include "game/memory/runtime_memory.h"
#include "game/memory/scalar_deleting_entry.h"
#include "game/runtime/exit_registry.h"
#include "platform/runtime_cleanup.h"
#include "game/runtime/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::world {
void* NFS_THISCALL ConstructNamed_75e850(void*, const void*);

ParameterAccessorBlendByDistance* NFS_THISCALL
ParameterAccessorBlendByDistance::ConstructNamedEntry(
    ParameterAccessorBlendByDistance* self, const char* name) {
    ConstructNamed_75e850(self, name);
    volatile auto& accessor = *self;
    accessor.blend.field_1c = nullptr;
    accessor.blend.field_20 = 0;
    accessor.field_24 = 0.0f;
    accessor.field_28 = 0.0f;
    accessor.field_2c = 0;
    accessor.blend.field_0 = NFS_AT(parameterDistanceBlendDispatch);
    return self;
}

void NFS_THISCALL ParameterAccessorBlendByDistance::DestroyEntry(void* storage) {
    // The 75A720 body publishes the same blend table as 75A6E0 before base cleanup.
    auto* const accessor = static_cast<ParameterAccessorBlendByDistance*>(storage);
    ParameterAccessorBlend::DestroyEntry(&accessor->blend);
}

namespace {
__attribute__((naked, noipa, no_icf))
ParameterAccessorBlendByDistance* NFS_THISCALL DeleteDistanceBlend(
        ParameterAccessorBlendByDistance*, unsigned) {
    NFS_DELETE_AFTER_OWNED_DESTRUCTION(
        &ParameterAccessorBlendByDistance::DestroyEntry, &memory::runtime::Release);
}

using Accessor = ParameterAccessorBlendByDistance;
using ExitCallback = runtime::ExitRegistry::Callback;
using ScreenTintPair = Accessor[2];
static_assert(sizeof(ScreenTintPair) == 0x60);

constinit ScreenTintPair sunriseScreenTint{};
constinit ScreenTintPair middayScreenTint{};

ScreenTintPair& SunriseScreenTint() {
    return sunriseScreenTint;
}

ScreenTintPair& MiddayScreenTint() {
    return middayScreenTint;
}

struct ScreenTintPairConstruction {
    Accessor* first;
    Accessor* second;
    const char* name;
    ExitCallback* release;
    int result = 0;
    volatile bool finished = false;

    static void Finish(void* payload) {
        auto& construction = *static_cast<ScreenTintPairConstruction*>(payload);
        Accessor::ConstructNamedEntry(construction.second, construction.name);
        construction.result = runtime::ExitRegistry::RegisterAtExit(construction.release);
        construction.finished = true;
    }

    static void UnwindFirst(void* payload) {
        auto& construction = *static_cast<ScreenTintPairConstruction*>(payload);
        if (!construction.finished) Accessor::DestroyEntry(construction.first);
    }
};

int InitializeScreenTintPair(ScreenTintPair& slots, const char* name, ExitCallback* release) {
    // The original keeps unwind state 0 from before the second constructor
    // through exit registration; only the first accessor is unwound there.
    Accessor::ConstructNamedEntry(&slots[0], name);
    ScreenTintPairConstruction construction{&slots[0], &slots[1], name, release};
    platform::RunWithRuntimeCleanup(
        ScreenTintPairConstruction::Finish, ScreenTintPairConstruction::UnwindFirst,
        &construction);
    return construction.result;
}
}  // namespace

void ReleaseSunriseScreenTint() {
    array::DestroyElements(SunriseScreenTint(), sizeof(Accessor), 2, Accessor::DestroyEntry);
}
void ReleaseMiddayScreenTint() {
    array::DestroyElements(MiddayScreenTint(), sizeof(Accessor), 2, Accessor::DestroyEntry);
}

int InitializeSunriseScreenTint() {
    return InitializeScreenTintPair(SunriseScreenTint(),
        reinterpret_cast<const char*>(NFS_AT(rdata_008B2B60)), ReleaseSunriseScreenTint);
}
int InitializeMiddayScreenTint() {
    return InitializeScreenTintPair(MiddayScreenTint(),
        reinterpret_cast<const char*>(NFS_AT(rdata_008B2B74)), ReleaseMiddayScreenTint);
}

void UnwindSunriseScreenTint() {
    Accessor::DestroyEntry(&SunriseScreenTint()[0]);
}
void UnwindMiddayScreenTint() {
    Accessor::DestroyEntry(&MiddayScreenTint()[0]);
}

void UnwindStaticWindBlend() {
    Accessor::DestroyEntry(&WeatherParameterSlots().wind[0]);
}
void UnwindStaticNormalFogBlend() {
    Accessor::DestroyEntry(&WeatherParameterSlots().normalFog[0]);
}
void UnwindStaticRainFogBlend() {
    Accessor::DestroyEntry(&WeatherParameterSlots().rainFog[0]);
}
void NFS_THISCALL Destroy_75a650(void*);

void UnwindStaticFogBlendDistance() {
    Destroy_75a650(&WeatherParameterSlots().fogBlendDistance[0]);
}
}  // namespace nfs::world

NFS_BIND_CODE(0x0075e8e0, nfs::world::ParameterAccessorBlendByDistance::ConstructNamedEntry);
NFS_DIAGNOSTIC_CODE(0x0075e8e0, nfs::world::ParameterAccessorBlendByDistance::ConstructNamedEntry);
NFS_BIND_CODE(0x0075a720, nfs::world::ParameterAccessorBlendByDistance::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x0075a720, nfs::world::ParameterAccessorBlendByDistance::DestroyEntry);
NFS_BIND_CODE(0x0075c270, nfs::world::DeleteDistanceBlend);
NFS_DIAGNOSTIC_CODE(0x0075c270, nfs::world::DeleteDistanceBlend);
NFS_BIND_CODE(0x0088b250, nfs::world::InitializeSunriseScreenTint);
NFS_DIAGNOSTIC_CODE(0x0088b250, nfs::world::InitializeSunriseScreenTint);
NFS_BIND_CODE(0x0088b2b0, nfs::world::InitializeMiddayScreenTint);
NFS_DIAGNOSTIC_CODE(0x0088b2b0, nfs::world::InitializeMiddayScreenTint);
NFS_BIND_CODE(0x0088ebc0, nfs::world::ReleaseSunriseScreenTint);
NFS_DIAGNOSTIC_CODE(0x0088ebc0, nfs::world::ReleaseSunriseScreenTint);
NFS_BIND_CODE(0x0088ebe0, nfs::world::ReleaseMiddayScreenTint);
NFS_DIAGNOSTIC_CODE(0x0088ebe0, nfs::world::ReleaseMiddayScreenTint);
NFS_BIND_CODE(0x00880710, nfs::world::UnwindSunriseScreenTint);
NFS_DIAGNOSTIC_CODE(0x00880710, nfs::world::UnwindSunriseScreenTint);
NFS_BIND_CODE(0x00880730, nfs::world::UnwindMiddayScreenTint);
NFS_DIAGNOSTIC_CODE(0x00880730, nfs::world::UnwindMiddayScreenTint);
NFS_BIND_CODE(0x008817d0, nfs::world::UnwindStaticWindBlend);
NFS_DIAGNOSTIC_CODE(0x008817d0, nfs::world::UnwindStaticWindBlend);
NFS_BIND_CODE(0x008817f0, nfs::world::UnwindStaticNormalFogBlend);
NFS_DIAGNOSTIC_CODE(0x008817f0, nfs::world::UnwindStaticNormalFogBlend);
NFS_BIND_CODE(0x00881810, nfs::world::UnwindStaticRainFogBlend);
NFS_DIAGNOSTIC_CODE(0x00881810, nfs::world::UnwindStaticRainFogBlend);
NFS_BIND_CODE(0x00881830, nfs::world::UnwindStaticFogBlendDistance);
NFS_DIAGNOSTIC_CODE(0x00881830, nfs::world::UnwindStaticFogBlendDistance);
