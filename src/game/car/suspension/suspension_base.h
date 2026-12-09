#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/sim/registered_interface.h"

namespace nfs::car {
// Only the registry prefix used by the common suspension constructor is known.
struct __attribute__((may_alias)) SuspensionConstructionOwner {
    unsigned char unk_00[4];
    void* volatile registry;
};
struct __attribute__((may_alias)) SuspensionConstructionSource {
    unsigned char unk_00[4];
    void* volatile host;
};
static_assert(offsetof(SuspensionConstructionOwner, registry) == 4);
static_assert(offsetof(SuspensionConstructionSource, host) == 4);

struct SuspensionConstruction;
// Common suspension prefix built by 0x006B1A20 and destroyed by 0x0069D0A0. The
// deleting entry 0x006B1B80 owns a complete 0x90 allocation; derived layouts keep
// this prefix without adding C++ inheritance or implicit member destruction.
struct __attribute__((may_alias)) SuspensionBase {
    volatile unsigned primaryTable;
    unsigned char unk_04[4];
    volatile unsigned secondaryTable;
    unsigned char unk_0c[0x28];
    SuspensionConstructionOwner* volatile owner;
    unsigned char unk_38[0x14];
    sim::RegisteredInterface suspensionInterface;
    // Results for the seven native code keys, in original publication order.
    void* volatile cachedInterfaces[7];
    attrib::CollectionHandle attributes;
    volatile unsigned unk_84;
    volatile unsigned unk_88;
    volatile unsigned unk_8c;

    SuspensionBase* Construct(SuspensionConstructionSource* source);
    void Destroy();
    static void* NFS_THISCALL ConstructEntry(void*, void* source);
    static void NFS_THISCALL DestroyEntry(void*);
    static void* NFS_THISCALL DeleteEntry(void*, unsigned);

private:
    friend struct SuspensionConstruction;
    void PublishTables();
    void CacheInterfaces(void* firstRegistry);
    static void* DeleteIncoming(SuspensionBase*, const volatile unsigned char* originalFlags);
};
static_assert(offsetof(SuspensionBase, primaryTable) == 0);
static_assert(offsetof(SuspensionBase, secondaryTable) == 8);
static_assert(offsetof(SuspensionBase, owner) == 0x34);
static_assert(offsetof(SuspensionBase, suspensionInterface) == 0x4c);
static_assert(offsetof(SuspensionBase, cachedInterfaces) == 0x54);
static_assert(offsetof(SuspensionBase, attributes) == 0x70);
static_assert(offsetof(SuspensionBase, unk_84) == 0x84);
static_assert(offsetof(SuspensionBase, unk_88) == 0x88);
static_assert(offsetof(SuspensionBase, unk_8c) == 0x8c);
static_assert(sizeof(SuspensionBase) == 0x90);
}  // namespace nfs::car
