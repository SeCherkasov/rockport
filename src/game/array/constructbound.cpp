#include "core/original_data/shared/registered_physics_dispatch.h"
#include "core/original_data/location.h"
#include "game/sim/registered_interface.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// ConstructBound, zPhysicsBehaviors.obj.

namespace nfs::stl {
// 0x005D7930, ours since sortedmap.cpp: reached by name, because the address
// carries our own jump now and OriginalAt on it would come straight back here.
void* NFS_THISCALL SortedInsert8(void* self, unsigned key, const void* value);
}  // namespace nfs::stl

namespace nfs::array {
void* NFS_THISCALL Register_479070(void* self);
void* NFS_THISCALL Register_5947f0(void* self);
void* NFS_THISCALL Register_675e10(void* self);
void* NFS_THISCALL Register_675eb0(void* self);
void* NFS_THISCALL Register_6b1190(void* self);
void* NFS_THISCALL Register_6b1350(void* self);

void* NFS_THISCALL RegisterBoundInterfaceId(void* self);
}  // namespace nfs::array

namespace nfs::array {
namespace {

// The vtable the base leaves behind, the same in all twelve.
constexpr auto kBaseVtable = NFS_COPY_LOCATION(sharedUnitAndBaseInterface, 0x4);

// Where the array subobject sits.
constexpr unsigned kSubobjectOffset = 0x08;


template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}
}  // namespace

// The traits are named in NFS_BIND_CODE, and `make abi` matches that name
// against the demangled symbol in the module. A type in the anonymous
// namespace demangles with the namespace spelled out, the match fails, and
// the registrations go through unverified — so these live at namespace
// scope. Everything they are built out of stays anonymous above.

// 0x00480C60
struct DebugWatchCarHolder {
    static constexpr unsigned kCallback =
        static_cast<unsigned>(sim::RegisteredInterface::Kind::DebugWatchCarHolder);
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008950CC, 0x30);
    static void Construct(void* subobject) {
        array::Register_479070(subobject);
    }
};
// 0x0059CA00
struct C_59ca00 {
    static constexpr unsigned kCallback =
        static_cast<unsigned>(sim::RegisteredInterface::Kind::HudRoot);
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008A1E80, 0x8);
    static void Construct(void* subobject) {
        array::Register_5947f0(subobject);
    }
};
// 0x0067E880
struct C_67e880 {
    static constexpr unsigned kCallback = 0x00402830u;
    static constexpr auto kVtable = NFS_COPY_LOCATION(physicsBoundRegistrationDispatch);
    static void Construct(void* subobject) {
        array::RegisterBoundInterfaceId(subobject);
    }
};
// 0x0067E930
struct C_67e930 {
    static constexpr unsigned kCallback =
        static_cast<unsigned>(sim::RegisteredInterface::Kind::ExplosionPhysicsBinding);
    static constexpr auto kVtable = NFS_COPY_LOCATION(explosionPhysicsRegistrationDispatch);
    static void Construct(void* subobject) {
        array::Register_675e10(subobject);
    }
};
// 0x0067EA70
struct C_67ea70 {
    static constexpr unsigned kCallback =
        static_cast<unsigned>(sim::RegisteredInterface::Kind::SmackablePhysicsBinding);
    static constexpr auto kVtable = NFS_COPY_LOCATION(smackablePhysicsRegistrationDispatch);
    static void Construct(void* subobject) {
        array::Register_675eb0(subobject);
    }
};
// 0x006B5650
struct C_6b5650 {
    static constexpr unsigned kCallback = 0x004039c0u;
    static constexpr auto kVtable = NFS_COPY_LOCATION(rigidBodyCollisionRegistrationDispatch);
    static void Construct(void* subobject) {
        array::Register_6b1190(subobject);
    }
};
// 0x006B66B0
struct C_6b66b0 {
    static constexpr unsigned kCallback = 0x0068cc70u;
    static constexpr auto kVtable = NFS_COPY_LOCATION(rdata_008AC448, 0x200);
    static void Construct(void* subobject) {
        array::Register_6b1350(subobject);
    }
};

template <class T>
void* NFS_THISCALL ConstructBound(void* self, void* argument) {
    At<unsigned>(self, 0x0) = kBaseVtable.Address();
    At<void*>(self, 0x4) = argument;
    ::nfs::stl::SortedInsert8(argument, CodeAddress(T::kCallback), self);
    T::Construct(static_cast<unsigned char*>(self) + kSubobjectOffset);
    At<unsigned>(self, 0x0) = T::kVtable.Address();
    return self;
}

}  // namespace nfs::array

NFS_BIND_CODE(0x00480c60, nfs::array::ConstructBound<nfs::array::DebugWatchCarHolder>);
NFS_DIAGNOSTIC_CODE(0x00480c60, nfs::array::ConstructBound<nfs::array::DebugWatchCarHolder>);
NFS_BIND_CODE(0x0059ca00, nfs::array::ConstructBound<nfs::array::C_59ca00>);
NFS_DIAGNOSTIC_CODE(0x0059ca00, nfs::array::ConstructBound<nfs::array::C_59ca00>);
NFS_BIND_CODE(0x0067e880, nfs::array::ConstructBound<nfs::array::C_67e880>);
NFS_DIAGNOSTIC_CODE(0x0067e880, nfs::array::ConstructBound<nfs::array::C_67e880>);
NFS_BIND_CODE(0x0067e930, nfs::array::ConstructBound<nfs::array::C_67e930>);
NFS_DIAGNOSTIC_CODE(0x0067e930, nfs::array::ConstructBound<nfs::array::C_67e930>);
NFS_BIND_CODE(0x0067ea70, nfs::array::ConstructBound<nfs::array::C_67ea70>);
NFS_DIAGNOSTIC_CODE(0x0067ea70, nfs::array::ConstructBound<nfs::array::C_67ea70>);


NFS_BIND_CODE(0x006b5650, nfs::array::ConstructBound<nfs::array::C_6b5650>);
NFS_DIAGNOSTIC_CODE(0x006b5650, nfs::array::ConstructBound<nfs::array::C_6b5650>);
NFS_BIND_CODE(0x006b66b0, nfs::array::ConstructBound<nfs::array::C_6b66b0>);
NFS_DIAGNOSTIC_CODE(0x006b66b0, nfs::array::ConstructBound<nfs::array::C_6b66b0>);
