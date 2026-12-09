#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/location.h"
#include "game/ai/original_data/objects.h"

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

// A circular list whose head node is reached through a field, walked once with
// one virtual call per node. The field is read again on every turn, as the
// original reads it: the call is free to move the list, and the sentinel has to
// be the list's head as it stands, not as it stood on entry.
template <unsigned Field, unsigned Slot>
void NFS_THISCALL CallEachInRing(void* self) {
    void* node = *reinterpret_cast<void**>(At<void*>(self, Field));
    while (node != At<void*>(self, Field)) {
        void* item = At<void*>(node, 8);
        (*reinterpret_cast<void(NFS_THISCALL**)(void*)>(
            At<unsigned char*>(item, 0) + Slot))(item);
        node = At<void*>(node, 0);
    }
}

// A constructor that stands the object up under one table, puts itself into the
// owner's sorted map, and then swaps the table for the one the finished object
// wears. The swap is the MSVC idiom for a base finishing before the derived one
// starts, and the insertion between the two is what makes the order visible.
//
// The key is the address of a function that returns its own address -- the
// identity token MSVC used for a type, and the same thing `construct2.cpp`
// passes as a literal. It is a number here and not a call.
template <unsigned Key, auto Final>
void* NFS_THISCALL ConstructRegistered(void* self, void* owner) {
    At<unsigned>(self, 0) = NFS_AT(sharedUnitAndBaseInterface, __builtin_offsetof(::nfs::copy::SharedUnitAndBaseInterface, deleteCallback));
    At<void*>(self, 4) = owner;
    ::nfs::stl::SortedInsert8(owner, CodeAddress(Key), self);
    At<unsigned>(self, 0) = Final.Address();
    return self;
}

}  // namespace nfs::shape14

namespace {

NFS_BIND_CODE(0x00403900,
            nfs::shape14::ConstructRegistered<0x4038e0u,
                                              NFS_COPY_LOCATION(rdata_0089098C, 0x174)>);
NFS_DIAGNOSTIC_CODE(0x00403900,
            nfs::shape14::ConstructRegistered<0x4038e0u,
                                              NFS_COPY_LOCATION(rdata_0089098C, 0x174)>);
NFS_BIND_CODE(0x00426820, nfs::shape14::CallEachInRing<0xd4u, 0x13cu>);
NFS_DIAGNOSTIC_CODE(0x00426820, nfs::shape14::CallEachInRing<0xd4u, 0x13cu>);

}  // namespace
