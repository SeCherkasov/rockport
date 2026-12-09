#include "core/original_data/shared/registered_physics_dispatch.h"
#include "core/original_data/location.h"
#include "core/hook.h"
#include "game/memory/scalar_deleting_storage.h"
#include "core/original.h"
#include "game/array/class_008aa098.h"
#include "game/sim/bound_interface_registry.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
void* FindPairByKey_5d51f0(const void* first, const void* last, unsigned key);
}  // namespace nfs::stl



namespace nfs::stl {

// 0x005D5A50, ours since sortedmap.cpp, and 0x0041C130, ours since
// vectorerase.cpp: the destructor below reaches both, and both by name.
//
// The element is left incomplete: only its name takes part in the mangling.
struct Pair;
struct PairVector;
void* NFS_THISCALL SortedRemoveValue8(void* self, const void* value);
Pair* NFS_THISCALL EraseRange(PairVector* self, Pair* first, Pair* last);

}  // namespace nfs::stl

namespace nfs::array {

namespace {

// The vtable the base leaves behind, the same in all twelve.
constexpr auto kBaseVtable = NFS_COPY_LOCATION(sharedUnitAndBaseInterface, 0x4);

// The linear search over the pair vector: three arguments on the stack, and
// the answer is a position in the range even when the key is not there.
using FindFn = void*(const void* first, const void* last, unsigned key);

}  // namespace

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using EraseRangeFn = decltype(::nfs::stl::EraseRange);

// 0x0042E420, 0x00643B60, 0x0067E800 and 0x006F6BC0: the destructor that
// answers the constructor above, for four of the twelve.
//
// It undoes the constructor's two acts in the reverse order it did them, and
// one more besides: the object also stands in a vector of pairs at a fixed
// address, and it comes out of that first. The vector is the four words
// array/grow.cpp builds -- the elements at +0x04 and the count at +0x0C -- and
// what is looked for in it is the word the constructor's subobject holds at
// +0x08. The search answers a position whether it found anything or not, and
// the erase of an empty range is a no-op, which is why nothing here guards it.
//
// Then the base's vtable goes back in place and the owner takes the object off
// itself. The owner is where the constructor put it, at +0x04.
template <auto Vtable, auto Container>
void NFS_THISCALL DestroyBound(void* self) {
    auto* const obj = static_cast<::nfs::array::Class_008AA098*>(self);
    obj->field_0 = Vtable.Address();

    unsigned char* const first =
        *reinterpret_cast<unsigned char**>(Container.Address() + 0x4u);
    const unsigned count = *reinterpret_cast<const unsigned*>(Container.Address() + 0xcu);
    unsigned char* const found = reinterpret_cast<unsigned char*>(
        ::nfs::Named<FindFn>(&::nfs::stl::FindPairByKey_5d51f0)(first, first + count * 8u,
                                       obj->field_8));
    CodeAt<EraseRangeFn>(0x0041c130u)(
        reinterpret_cast<::nfs::stl::PairVector*>(Container.Address()),
        reinterpret_cast<::nfs::stl::Pair*>(found),
        reinterpret_cast<::nfs::stl::Pair*>(found + 8));

    void* const owner = obj->field_4;
    obj->field_0 = kBaseVtable.Address();
    ::nfs::stl::SortedRemoveValue8(owner, self);
}

}  // namespace nfs::array

NFS_BIND_CODE(0x0067e800,
            nfs::array::DestroyBound<NFS_COPY_LOCATION(physicsBoundRegistrationDispatch), ::nfs::sim::kBoundInterfaceRegistryHeader>);
NFS_DIAGNOSTIC_CODE(0x0067e800,
            nfs::array::DestroyBound<NFS_COPY_LOCATION(physicsBoundRegistrationDispatch), ::nfs::sim::kBoundInterfaceRegistryHeader>);

NFS_BIND_CODE(0x0067e8e0,
    nfs::memory::DeleteOwnedStorage<0x0067e8e0, &nfs::array::DestroyBound<NFS_COPY_LOCATION(physicsBoundRegistrationDispatch), ::nfs::sim::kBoundInterfaceRegistryHeader>>);
NFS_DIAGNOSTIC_CODE(0x0067e8e0,
    nfs::memory::DeleteOwnedStorage<0x0067e8e0, &nfs::array::DestroyBound<NFS_COPY_LOCATION(physicsBoundRegistrationDispatch), ::nfs::sim::kBoundInterfaceRegistryHeader>>);
