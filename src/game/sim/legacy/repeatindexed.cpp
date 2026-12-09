#include "game/sim/interface_index_storage.h"
#include "game/sim/interface_index.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"
#include "core/original_data/location.h"
#include "game/sim/original_data/objects.h"

namespace nfs::shape4 {

// The object eight bytes back, handed to the same call once per index. A null
// object stays null instead of becoming minus eight.
template <auto Object, unsigned Target, unsigned Count>
void NFS_THISCALL RepeatIndexed(void* self) {
    void* item = self != nullptr
                     ? static_cast<void*>(static_cast<unsigned char*>(self) - 8)
                     : nullptr;
    for (unsigned i = 0; i < Count; ++i) {
        if constexpr (Target == 0x006f41e0u || Target == 0x006f4260u) {
            sim::InterfaceIndex::At(reinterpret_cast<void*>(Object.Address()), i)
                .Remove(reinterpret_cast<unsigned>(item));
        } else {
            CodeAt<void NFS_THISCALL(void*, void*, unsigned)>(Target)(
                reinterpret_cast<void*>(Object.Address()), item, i);
        }
    }
}

}  // namespace nfs::shape4

namespace {

NFS_BIND_CODE(0x006f6a00, nfs::shape4::RepeatIndexed<::nfs::sim::EntityInterfaceIndices{}, 0x6f4260u, 0x4u>);
NFS_DIAGNOSTIC_CODE(0x006f6a00, nfs::shape4::RepeatIndexed<::nfs::sim::EntityInterfaceIndices{}, 0x6f4260u, 0x4u>);
NFS_BIND_CODE(0x006f7b70, nfs::shape4::RepeatIndexed<::nfs::sim::EntityInterfaceIndices{}, 0x6f4260u, 0x4u>);
NFS_DIAGNOSTIC_CODE(0x006f7b70, nfs::shape4::RepeatIndexed<::nfs::sim::EntityInterfaceIndices{}, 0x6f4260u, 0x4u>);

}  // namespace
