#pragma once

#include <cstddef>

namespace nfs::copy {

// Tables published by World::AcceptChunk after it fixes the vehicle part chunk.
struct VehiclePartRegistryPublication {
    unsigned char* stringSlots;
    int stringBytes;
    unsigned char* typeHashes;
    int typeCount;
    unsigned char* partRows;
    unsigned char* attributeRows;
    void* registry;
};
static_assert(offsetof(VehiclePartRegistryPublication, stringSlots) == 0x0);
static_assert(offsetof(VehiclePartRegistryPublication, stringBytes) == 0x4);
static_assert(offsetof(VehiclePartRegistryPublication, typeHashes) == 0x8);
static_assert(offsetof(VehiclePartRegistryPublication, typeCount) == 0xc);
static_assert(offsetof(VehiclePartRegistryPublication, partRows) == 0x10);
static_assert(offsetof(VehiclePartRegistryPublication, attributeRows) == 0x14);
static_assert(offsetof(VehiclePartRegistryPublication, registry) == 0x18);
static_assert(sizeof(VehiclePartRegistryPublication) == 0x1c);

struct VehicleAuxiliaryTablePublication {
    unsigned char* byteTable;
    unsigned char* pairedTableFirst;
    unsigned char* pairedTableSecond;
    unsigned char* resourceTable;
    unsigned char* resourceEntries;
    unsigned resourceEntryCount;
    unsigned char unk_18[4];
};
static_assert(offsetof(VehicleAuxiliaryTablePublication, byteTable) == 0x0);
static_assert(offsetof(VehicleAuxiliaryTablePublication, pairedTableFirst) == 0x4);
static_assert(offsetof(VehicleAuxiliaryTablePublication, pairedTableSecond) == 0x8);
static_assert(offsetof(VehicleAuxiliaryTablePublication, resourceTable) == 0xc);
static_assert(offsetof(VehicleAuxiliaryTablePublication, resourceEntries) == 0x10);
static_assert(offsetof(VehicleAuxiliaryTablePublication, resourceEntryCount) == 0x14);
static_assert(sizeof(VehicleAuxiliaryTablePublication) == 0x1c);

static_assert(offsetof(VehicleAuxiliaryTablePublication, unk_18) == 0x18);
static_assert(sizeof(unsigned char*) == 4);

extern VehiclePartRegistryPublication vehiclePartRegistryPublication
    __asm__("vehiclePartRegistryPublication");
extern unsigned char* vehicleModelRecords __asm__("vehicleModelRecords");
extern VehicleAuxiliaryTablePublication vehicleAuxiliaryTablePublication
    __asm__("vehicleAuxiliaryTablePublication");

}  // namespace nfs::copy

namespace nfs::world {

inline copy::VehiclePartRegistryPublication& VehiclePartRegistry() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return *reinterpret_cast<copy::VehiclePartRegistryPublication*>(0x009B09BCu);
#else
    return copy::vehiclePartRegistryPublication;
#endif
}

inline unsigned char*& VehicleModelRecords() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return *reinterpret_cast<unsigned char**>(0x009B09D8u);
#else
    return copy::vehicleModelRecords;
#endif
}

inline copy::VehicleAuxiliaryTablePublication& VehicleAuxiliaryTables() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return *reinterpret_cast<copy::VehicleAuxiliaryTablePublication*>(0x009B09E0u);
#else
    return copy::vehicleAuxiliaryTablePublication;
#endif
}

}  // namespace nfs::world
