#include "core/hook.h"
#include "game/sim/registered_interface.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/location.h"
#include "game/anim/original_data/objects.h"

namespace nfs::stl {

void* NFS_THISCALL SortedInsert8(void* self, unsigned key, const void* value);

}  // namespace nfs::stl

namespace nfs::shape14 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// A constructor that stands the object up under one table, puts itself into the
// owner's sorted map, and then swaps the table for the one the finished object
// wears. The swap is the MSVC idiom for a base finishing before the derived one
// starts, and the insertion between the two is what makes the order visible.
//
// The key is the address of a function that returns its own address -- the
// identity token MSVC used for a type, and the same thing `construct2.cpp`
// passes as a literal. It is a number here and not a call.
template <sim::RegisteredInterface::Kind Key, auto Final>
void* NFS_THISCALL ConstructRegistered(void* self, void* owner) {
    At<unsigned>(self, 0) = NFS_AT(sharedUnitAndBaseInterface, __builtin_offsetof(::nfs::copy::SharedUnitAndBaseInterface, deleteCallback));
    At<void*>(self, 4) = owner;
    ::nfs::stl::SortedInsert8(owner, sim::RegisteredInterface::Key<Key>(), self);
    At<unsigned>(self, 0) = Final.Address();
    return self;
}

}  // namespace nfs::shape14

namespace {

NFS_BIND_CODE(0x00445690,
            nfs::shape14::ConstructRegistered<nfs::sim::RegisteredInterface::Kind::BustedActivityBinding,
                                              NFS_COPY_LOCATION(rdata_00893384)>);
NFS_DIAGNOSTIC_CODE(0x00445690,
            nfs::shape14::ConstructRegistered<nfs::sim::RegisteredInterface::Kind::BustedActivityBinding,
                                              NFS_COPY_LOCATION(rdata_00893384)>);

}  // namespace
