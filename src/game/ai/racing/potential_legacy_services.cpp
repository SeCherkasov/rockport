#if defined(__i386__)
#include "game/ai/racing/vehicle_potential_services.h"
#include "game/attrib/collections/collection_handle.h"
#include <cstdint>
namespace nfs::attrib {
void* NFS_THISCALL GetValuePtr(void*, unsigned, int);
void* DefaultValuePtr(unsigned);
struct Bind_407490;
struct Bind_407510;
struct Bind_407630;
struct Attrib_Gen_rigidbodyspecs_rigidbodyspecs;
template <class T> CollectionHandle* NFS_THISCALL HandleBind(CollectionHandle*, void*, unsigned, void*);
} // namespace nfs::attrib
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void*, unsigned);
}
namespace nfs::ai {
namespace {
attrib::CollectionHandle& Handle(PotentialAttributeHandle& handle) {
    static_assert(sizeof(attrib::CollectionHandle) <= sizeof handle.storage);
    return *reinterpret_cast<attrib::CollectionHandle*>(handle.storage);
}
const attrib::CollectionHandle& Handle(const PotentialAttributeHandle& handle) {
    return *reinterpret_cast<const attrib::CollectionHandle*>(handle.storage);
}
void Base(PotentialAttributeHandle& handle) {
    handle.base = reinterpret_cast<const void*>(Handle(handle).base);
}
} // namespace
const VehiclePotentialServices& LegacyVehiclePotentialServices() {
    static const VehiclePotentialServices services{
        nullptr,
        [](void*, void* registry) {
            return stl::SortedFindValue8(registry, CodeAddress<unsigned>(0x00403700u));
        },
        [](void*, void* collection, unsigned key, int index) -> const void* {
            return attrib::GetValuePtr(collection, key, index);
        },
        [](void*, const PotentialAttributeHandle& handle, unsigned key, int index) -> const void* {
            return attrib::GetValuePtr(const_cast<attrib::CollectionHandle*>(&Handle(handle)), key, index);
        },
        [](void*, unsigned size) -> const void* { return attrib::DefaultValuePtr(size); },
        [](void*, PotentialAttributeHandle& destination, const void* source) {
            attrib::CollectionHandle::CopyPhysicsVehicle(
                &Handle(destination), static_cast<const attrib::CollectionHandle*>(source));
            Base(destination);
        },
        [](void*, PotentialAttributeHandle& destination, const void* reference,
           PotentialAttributeClass type) {
            void* const value = const_cast<void*>(reference);
            switch (type) {
            case PotentialAttributeClass::Chassis:
                attrib::HandleBind<attrib::Bind_407490>(&Handle(destination), value, 0, nullptr);
                break;
            case PotentialAttributeClass::Tires:
                attrib::HandleBind<attrib::Bind_407510>(&Handle(destination), value, 0, nullptr);
                break;
            case PotentialAttributeClass::Body:
                attrib::HandleBind<attrib::Attrib_Gen_rigidbodyspecs_rigidbodyspecs>(&Handle(destination),
                                                                                     value, 0, nullptr);
                break;
            case PotentialAttributeClass::Nitrous:
                attrib::HandleBind<attrib::Bind_407630>(&Handle(destination), value, 0, nullptr);
                break;
            }
            Base(destination);
        },
        [](void*, PotentialAttributeHandle& handle) { Handle(handle).Release(); }};
    return services;
}
} // namespace nfs::ai
#endif
