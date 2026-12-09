#include "game/sim/interface_list_storage.h"
#include "game/containers/pair_array.h"
#include "game/sim/bound_interface_registry.h"
#include "core/hook.h"
#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"
#include "game/array/original_data/objects.h"

// 0x004245E0 and three copies: hand the object the next number from a counter
// and remember the pair in a global list.
//
// The list is the eight-byte-element container of array/growpair.cpp -- vtable,
// elements, capacity, count -- at a fixed address, and the pair it stores is
// the number and the object. The object is remembered eight bytes below the
// pointer the function was called on, which is where its own base is: the
// member that runs is a base subobject's, and the number goes into the base
// while the list keeps the whole.
//
// PairVec owns growth and the two-word append. Its post-store count reload
// and computed-null-slot increment retain the native registration contract.

namespace nfs::array {
namespace {

template <auto Counter, auto Container>
__attribute__((always_inline)) inline void* RegisterId(void* self) {
    auto* const list = reinterpret_cast<pairs::PairVec*>(Container.Address());

    const unsigned id = ++*reinterpret_cast<unsigned*>(Counter.Address());
    *reinterpret_cast<unsigned*>(self) = id;
    unsigned char* const owner = static_cast<unsigned char*>(self) - 8;

    list->Append(id, reinterpret_cast<unsigned>(owner));
    return self;
}

}  // namespace

void* NFS_THISCALL __attribute__((force_align_arg_pointer)) RegisterPursuitCauseId(void* self) {
    return RegisterId<::nfs::array::kPursuitCauseIdCounter,
                      NFS_COPY_LOCATION(pursuitCauseIdRegistry)>(self);
}

void* NFS_THISCALL __attribute__((force_align_arg_pointer)) RegisterBoundInterfaceId(void* self) {
    return RegisterId<NFS_COPY_LOCATION(bss_0092C688),
                      ::nfs::sim::kBoundInterfaceRegistryHeader>(self);
}

void* NFS_THISCALL __attribute__((force_align_arg_pointer)) RegisterId_6b0c30(void* self) {
    return RegisterId<NFS_COPY_LOCATION(bss_0092C684),
                      NFS_COPY_LOCATION(carModelIdRegistry)>(self);
}

void* NFS_THISCALL __attribute__((force_align_arg_pointer)) RegisterActivityId(void* self) {
    return RegisterId<NFS_COPY_LOCATION(bss_0092C68C),
                      NFS_COPY_LOCATION(activityIdRegistry)>(self);
}

}  // namespace nfs::array

NFS_BIND_CODE(0x004245e0, nfs::array::RegisterPursuitCauseId);
NFS_DIAGNOSTIC_CODE(0x004245e0, nfs::array::RegisterPursuitCauseId);
NFS_BIND_CODE(0x00679720, nfs::array::RegisterBoundInterfaceId);
NFS_DIAGNOSTIC_CODE(0x00679720, nfs::array::RegisterBoundInterfaceId);
NFS_BIND_CODE(0x006b0c30, nfs::array::RegisterId_6b0c30);
NFS_DIAGNOSTIC_CODE(0x006b0c30, nfs::array::RegisterId_6b0c30);
NFS_BIND_CODE(0x006f3670, nfs::array::RegisterActivityId);
NFS_DIAGNOSTIC_CODE(0x006f3670, nfs::array::RegisterActivityId);
