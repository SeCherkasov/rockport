#include "core/original_data/shared/simulation_dispatch_tables.h"
#include "game/world/parameters/parameter_map_registry_storage.h"
#include "core/original_data/location.h"
#include "game/array/element_lifetime.h"
#include "game/world/parameters/parameteraccessorblendbydistance.h"
#include "game/world/parameters/weather_parameter_slots.h"
#include "core/hook.h"
#include "game/runtime/exit_registry.h"
#include "core/original.h"
#include "game/string/string.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::world {
namespace {
constexpr ParameterAccessor InitialWeatherParameter(const void* name) {
    return {&::nfs::copy::rdata_008B4C60, nullptr, nullptr, nullptr, 0, name, 0};
}

constexpr WeatherBlendSlot InitialWeatherBlend(const void* name) {
    return {InitialWeatherParameter(name), nullptr, 0, 0.0f, 0.0f, 0};
}
}  // namespace

constinit WeatherParameterStorage weatherParameterStorage{
    .wind = {InitialWeatherBlend(::nfs::copy::rdata_008B5884.field_00), {}},
    .normalFog = {InitialWeatherBlend(::nfs::copy::rdata_008B588C.field_00), {}},
    .rainFog = {InitialWeatherBlend(::nfs::copy::rdata_008B5898.field_00), {}},
    .fogBlendDistance = {InitialWeatherParameter(::nfs::copy::rdata_008B58A4.field_00), {}},
};
}  // namespace nfs::world

namespace nfs::shape33 {

namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x007586B0 ends on `ret 0xC` with this in ecx: three stack arguments,
// callee-cleaned. It answers 1 when the hash was found and 0 when it was not.
// The historical entry label resolves to the built lookup implementation.
using LookupFn = int NFS_THISCALL(void*, unsigned, void*, int);

// The {next, prev} pair the ring links through is at +0x04 of the object, so
// the node address is the object plus four and not the object. The order is
// the original's: the old tail is made to point at the new node before the
// tail pointer moves, and the new node gets its own two words last.
void Append(containers::RingLinks* head, unsigned entry) {
    auto* const node = reinterpret_cast<containers::RingLinks*>(entry + 4u);
    auto* const tail = static_cast<containers::RingLinks*>(head->previous);
    static_cast<volatile containers::RingLinks*>(tail)->next = node;
    static_cast<volatile containers::RingLinks*>(head)->previous = node;
    auto& nodeLinks = *static_cast<volatile containers::RingLinks*>(node);
    nodeLinks.previous = tail;
    nodeLinks.next = head;
}

// The half both objects of a pair go through, hash already in place at +0x10.
// The hash is read back out of the object rather than carried in a register,
// which is what the original does across the guard.
void RegisterEntry(unsigned entry) {
    auto* const registry = world::EnsureLoadedParameterMaps();
    int const known = ::nfs::CodeAt<LookupFn>(0x007586b0u)(
        registry, Global<unsigned>(entry + 0x10u), reinterpret_cast<void*>(entry), 0);
    if (known == 0) {
        Append(world::EnsureWaitingParameterAccessors(), entry);
    }
    Global<unsigned>(entry + 0x1cu) = 0u;
    Global<unsigned>(entry + 0x20u) = 0u;
    Global<unsigned>(entry + 0x00u) = NFS_AT(parameterDistanceBlendDispatch);
    Global<unsigned>(entry + 0x24u) = 0u;
    Global<unsigned>(entry + 0x28u) = 0u;
    Global<unsigned>(entry + 0x2cu) = 0u;
}

// 0x0088CCE0 registers the same way but stops at the append: it writes
// neither the six clearing words nor the second vtable, because its objects
// are 0x1C bytes apart and those words would land inside the next one.
void RegisterShortEntry(unsigned entry) {
    auto* const registry = world::EnsureLoadedParameterMaps();
    int const known = ::nfs::CodeAt<LookupFn>(0x007586b0u)(
        registry, Global<unsigned>(entry + 0x10u), reinterpret_cast<void*>(entry), 0);
    if (known == 0) {
        Append(world::EnsureWaitingParameterAccessors(), entry);
    }
}

template <auto Bank>
void DestroyNamedPair() {
    using Accessor = world::ParameterAccessorBlendByDistance;
    auto& pair = world::WeatherParameterSlots().*Bank;
    static_assert(sizeof(pair[0]) == sizeof(Accessor));
    array::DestroyElements(pair, sizeof(pair[0]), 2, &Accessor::DestroyEntry);
}

void DestroyFogBlendPair() {
    auto& pair = world::WeatherParameterSlots().fogBlendDistance;
    array::DestroyElements(pair, sizeof(pair[0]), 2, &world::Destroy_75a650);
}

}  // namespace

// 0x0088C620 and two copies. The first half of the pair is registered as it
// stands in .data; the second is written out field by field first -- vtable,
// +0x0C, +0x10, the name at +0x14, +0x18 -- and only then hashed. The zero
// written into +0x10 just before the hash lands there is the original's, and
// it stays: the call in between is opaque and may read the object.
template <auto Bank, auto Name>
int RegisterNamedPair() {
    const char* const name = reinterpret_cast<const char*>(Name.Address());
    auto& pair = world::WeatherParameterSlots().*Bank;
    const unsigned first = reinterpret_cast<unsigned>(&pair[0]);
    const unsigned second = reinterpret_cast<unsigned>(&pair[1]);

    Global<unsigned>(first + 0x10u) = str::Hash(name);
    RegisterEntry(first);

    Global<unsigned>(second + 0x00u) = NFS_AT(rdata_008B4C60);
    Global<unsigned>(second + 0x0cu) = 0u;
    Global<unsigned>(second + 0x10u) = 0u;
    Global<const char*>(second + 0x14u) = name;
    Global<unsigned>(second + 0x18u) = 0u;
    Global<unsigned>(second + 0x10u) = str::Hash(name);
    RegisterEntry(second);

    return ::nfs::runtime::ExitRegistry::RegisterAtExit(&DestroyNamedPair<Bank>);
}

// 0x0088CCE0 -- entry 18 of the same initialiser table, 466 bytes, and the
// fourth object pair in .data, "Fog Blend Distance" at 0x008B58A4. It is the
// shape above with two differences, and both are read off the image rather
// than assumed: the halves of the pair stand 0x1C bytes apart and not 0x30 --
// the second object's vtable is written at 0x0090593C, which is 0x00905920
// plus 0x1C -- and neither half is cleared or re-vtabled after it is
// registered, because +0x1C..+0x2C of the first half IS the second half.
int RegisterFogBlendPair_88cce0() {
    const char* const name = reinterpret_cast<const char*>(NFS_AT(rdata_008B58A4));
    auto& pair = world::WeatherParameterSlots().fogBlendDistance;
    const unsigned first = reinterpret_cast<unsigned>(&pair[0]);
    const unsigned second = reinterpret_cast<unsigned>(&pair[1]);

    Global<unsigned>(first + 0x10u) = str::Hash(name);
    RegisterShortEntry(first);

    Global<unsigned>(second + 0x00u) = NFS_AT(rdata_008B4C60);
    Global<unsigned>(second + 0x0cu) = 0u;
    Global<unsigned>(second + 0x10u) = 0u;
    Global<const char*>(second + 0x14u) = name;
    Global<unsigned>(second + 0x18u) = 0u;
    Global<unsigned>(second + 0x10u) = str::Hash(name);
    RegisterShortEntry(second);

    return ::nfs::runtime::ExitRegistry::RegisterAtExit(&DestroyFogBlendPair);
}

}  // namespace nfs::shape33

NFS_BIND_CODE(0x0088c620,
            nfs::shape33::RegisterNamedPair<&nfs::world::WeatherParameterStorage::wind, NFS_COPY_LOCATION(rdata_008B5884)>);
NFS_DIAGNOSTIC_CODE(0x0088c620,
            nfs::shape33::RegisterNamedPair<&nfs::world::WeatherParameterStorage::wind, NFS_COPY_LOCATION(rdata_008B5884)>);
NFS_BIND_CODE(0x0088c860,
            nfs::shape33::RegisterNamedPair<&nfs::world::WeatherParameterStorage::normalFog, NFS_COPY_LOCATION(rdata_008B588C)>);
NFS_DIAGNOSTIC_CODE(0x0088c860,
            nfs::shape33::RegisterNamedPair<&nfs::world::WeatherParameterStorage::normalFog, NFS_COPY_LOCATION(rdata_008B588C)>);
NFS_BIND_CODE(0x0088caa0,
            nfs::shape33::RegisterNamedPair<&nfs::world::WeatherParameterStorage::rainFog, NFS_COPY_LOCATION(rdata_008B5898)>);
NFS_DIAGNOSTIC_CODE(0x0088caa0,
            nfs::shape33::RegisterNamedPair<&nfs::world::WeatherParameterStorage::rainFog, NFS_COPY_LOCATION(rdata_008B5898)>);

NFS_BIND_CODE(0x0088cce0, nfs::shape33::RegisterFogBlendPair_88cce0);
NFS_DIAGNOSTIC_CODE(0x0088cce0, nfs::shape33::RegisterFogBlendPair_88cce0);
