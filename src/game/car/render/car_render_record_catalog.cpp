#include "core/original_data/shared/text_tokens.h"
#include "game/car/original_data/car_variant_suffixes.h"
#include "game/car/original_data/car_resource_slots.h"
#include "game/world/vehicles/vehicle_chunk_publication.h"
#include "game/car/render/car_render_record_catalog.h"
#include "game/containers/linked_list.h"
#include "game/runtime/exit_registry.h"
#include "core/hook.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str {
unsigned Hash(const char*);
unsigned HashSeeded(const char*, unsigned);
}
namespace nfs::car {
namespace {
// Startup initializes the 33 buckets; the three accounting words at +8..+0x10 are untouched.
::nfs::copy::Bss_009B26A8* NFS_THISCALL InitializeCarPartCatalogue(
        ::nfs::copy::Bss_009B26A8* database) {
    auto& fields = *static_cast<volatile ::nfs::copy::Bss_009B26A8*>(database);
    fields.next = database;
    fields.previous = database;
    constexpr unsigned bucketCount = sizeof fields.buckets / sizeof fields.buckets[0];
    for (unsigned index = 0; index != bucketCount; ++index) {
        fields.buckets[index].first = nullptr;
        fields.buckets[index].count = 0;
    }
    return database;
}

containers::RingLinks* CarPartCatalogueRing() {
    return reinterpret_cast<containers::RingLinks*>(NFS_AT(carPartTableCatalog));
}
void ReleaseCarPartCatalogue() { CarPartCatalogueRing()->ClearRuntimeNodes(); }
int InitializeGlobalCarPartCatalogue() {
    InitializeCarPartCatalogue(reinterpret_cast<::nfs::copy::Bss_009B26A8*>(CarPartCatalogueRing()));
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseCarPartCatalogue);
}

constexpr unsigned kRecordCount = 0x54;
constexpr unsigned kRecordStride = 0xd0;
struct __attribute__((may_alias)) RenderRecord {
    char typeName[0x10];
    char name[0x80];
    volatile CarCatalogWord index;
    unsigned unk_94;
    volatile CarCatalogWord resourceClassHash;
    unsigned char unk_9c[0x34];
};
struct __attribute__((may_alias)) SlotTypeOverride {
    volatile CarCatalogWord recordHash;
    volatile CarCatalogWord slot;
    CarCatalogWord types[2];
};
struct __attribute__((may_alias)) ResourceClass {
    const void* volatile name;
    CarCatalogWord unk_04[3];
    volatile CarCatalogWord costUnits;
    unsigned unk_14;
};
static_assert(sizeof(RenderRecord) == kRecordStride);
static_assert(offsetof(RenderRecord, name) == 0x10);
static_assert(offsetof(RenderRecord, index) == 0x90);
static_assert(offsetof(RenderRecord, resourceClassHash) == 0x98);
static_assert(sizeof(SlotTypeOverride) == 0x10);
static_assert(offsetof(SlotTypeOverride, types) == 8);
static_assert(sizeof(ResourceClass) == 0x18);
static_assert(offsetof(ResourceClass, costUnits) == 0x10);
using ResourceClasses = ResourceClass[6];
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
constinit ResourceClasses resourceClasses{
    {copy::playerClassToken, {0x320u, 0x29eu, 0x3c9u}, 0x18fdu, 0x1ae0u},
    {copy::racingResourceName.text, {0x320u, 0x276u, 0x3c9u}, 0x18fdu, 0x1ae0u},
    {&copy::trafficAndCopResourceNames.copNameWord, {0x316u, 0x1ccu, 0x297u}, 0x3ffu, 0x4cbu},
    {copy::trafficAndCopResourceNames.trafficName, {0x78u, 0x41u, 0x99u}, 0x177u, 0x1b6u},
    {copy::bigTrafficResourceName.text, {0xdcu, 0x69u, 0xfbu}, 0x1d8u, 0x23au},
    {copy::hugeTrafficResourceName, {0x172u, 0xcdu, 0xfbu}, 0x1d8u, 0x23au},
};
#endif

const ResourceClasses& RenderResourceClasses() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return resourceClasses;
#else
    return *reinterpret_cast<const ResourceClasses*>(0x00904448u);
#endif
}

CarCatalogWord ReadWord(unsigned address) {
    return *reinterpret_cast<const volatile CarCatalogWord*>(address);
}
unsigned HeldWord(unsigned value) {
    asm volatile("" : "+r"(value) : : "memory");
    return value;
}
}  // namespace

unsigned CarRenderRecordCatalog::RecordAddress(unsigned index) {
    // Keep DWORD wrapping and the native test of the summed address.
    return reinterpret_cast<unsigned>(static_cast<unsigned char* volatile&>(
        ::nfs::world::VehicleModelRecords())) + index * kRecordStride;
}
unsigned NFS_STDCALL CarRenderRecordCatalog::NameHash(int record) {
    if (record == static_cast<int>(kRecordCount)) return 0;
    const unsigned address = RecordAddress(static_cast<unsigned>(record));
    if (address == 0) return 0;
    return str::Hash(reinterpret_cast<const RenderRecord*>(address)->name);
}
unsigned NFS_THISCALL CarRenderRecordCatalog::FindIndex(void*, unsigned hash) {
    const unsigned wanted = HeldWord(hash);
    for (unsigned offset = 0; offset < kRecordCount * kRecordStride;
         offset += kRecordStride) {
        // Reload the table each pass; keep the selected record across Hash.
        unsigned address = reinterpret_cast<unsigned>(static_cast<unsigned char* volatile&>(
        ::nfs::world::VehicleModelRecords())) + offset;
        asm volatile("" : "+r"(address) : : "memory");
        auto* const record = reinterpret_cast<const RenderRecord*>(address);
        if (str::Hash(record->name) == wanted) return record->index;
    }
    return kRecordCount;
}
unsigned* CarRenderRecordCatalog::PublishDefaultTypes(unsigned slot, unsigned recordHash) {
    auto* const scratch = reinterpret_cast<::nfs::copy::CarSlotTypeScratch*>(
        NFS_AT_INT(bss_009AF270));
    volatile unsigned* const types = scratch->types;
    const volatile auto& tables = ::nfs::world::VehicleAuxiliaryTables();
    const unsigned table = reinterpret_cast<unsigned>(tables.resourceTable);
    const unsigned offset = slot * 8u;
    const unsigned first = ReadWord(table + offset);
    types[0] = first;
    const unsigned second = ReadWord(table + offset + 4u);
    types[1] = second;
    if (first == 0xffffffffu) types[0] = recordHash;
    if (second == 0xffffffffu) types[1] = recordHash;
    return scratch->types;
}
unsigned* CarRenderRecordCatalog::ResolveSlotTypesIncoming(
    const volatile CarSlotTypeArguments& incoming) {
    const unsigned address = RecordAddress(incoming.record);
    const unsigned recordHash = str::Hash(reinterpret_cast<const RenderRecord*>(address)->typeName);
    const volatile auto& tables = ::nfs::world::VehicleAuxiliaryTables();
    const int count = static_cast<int>(tables.resourceEntryCount);
    const unsigned slot = HeldWord(incoming.slot);
    if (count > 0) {
        unsigned entry = reinterpret_cast<unsigned>(tables.resourceEntries);
        for (int index = 0; index < count; ++index, entry += sizeof(SlotTypeOverride)) {
            auto* const row = reinterpret_cast<SlotTypeOverride*>(entry);
            if (row->recordHash == recordHash && row->slot == slot) return row->types;
        }
    }
    return PublishDefaultTypes(slot, recordHash);
}
unsigned NFS_THISCALL CarRecordReference::VariantNameHash(CarRecordReference* source) {
    const unsigned index = source->recordIndex;
    const unsigned address = reinterpret_cast<unsigned>(static_cast<unsigned char* volatile&>(
        ::nfs::world::VehicleModelRecords())) + index * kRecordStride;
    if (address == 0) return 0;
    const unsigned hash = str::Hash(reinterpret_cast<const RenderRecord*>(address)->name);
    return str::HashSeeded(reinterpret_cast<const char*>(NFS_AT_INT(carVariantHashSuffix)), hash);
}
unsigned CarRenderRecordCatalog::FindResourceCost(unsigned classHash) {
    const unsigned wanted = HeldWord(classHash);
    for (const auto& row : RenderResourceClasses()) {
        if (str::Hash(static_cast<const char*>(row.name)) == wanted)
            return row.costUnits << 10;
    }
    return 0;
}
unsigned CarRenderRecordCatalog::ResourceCostIncoming(
    const volatile CarResourceCostArguments& incoming) {
    const unsigned address = RecordAddress(incoming.record);
    unsigned key = reinterpret_cast<const RenderRecord*>(address)->resourceClassHash;
    const unsigned char asPlayer = *reinterpret_cast<const volatile unsigned char*>(
        &incoming.usePlayerClass);
    if (asPlayer != 0)
        key = str::Hash(reinterpret_cast<const char*>(NFS_AT_INT(playerClassToken)));
    return FindResourceCost(key);
}
namespace {
unsigned* __attribute__((noipa, used)) ResolveTypes(
    const volatile CarSlotTypeArguments* incoming) {
    return CarRenderRecordCatalog::ResolveSlotTypesIncoming(*incoming);
}
unsigned __attribute__((noipa, used)) ResolveCost(
    const volatile CarResourceCostArguments* incoming) {
    return CarRenderRecordCatalog::ResourceCostIncoming(*incoming);
}
}  // namespace
unsigned* __attribute__((naked)) CarRenderRecordCatalog::ResolveSlotTypes(int, int) {
    asm volatile("leal 4(%%esp), %%eax; pushl %%eax; .cfi_def_cfa_offset 8;"
        "call %P0; addl $4, %%esp; .cfi_def_cfa_offset 4; ret"
        : : "i"(&ResolveTypes) : "memory");
}
unsigned __attribute__((naked)) CarRenderRecordCatalog::ResourceCost(int, unsigned char) {
    asm volatile("leal 4(%%esp), %%eax; pushl %%eax; .cfi_def_cfa_offset 8;"
        "call %P0; addl $4, %%esp; .cfi_def_cfa_offset 4; ret"
        : : "i"(&ResolveCost) : "memory");
}
}  // namespace nfs::car
NFS_BIND_CODE(0x007398a0, nfs::car::CarRenderRecordCatalog::NameHash);
NFS_DIAGNOSTIC_CODE(0x007398a0, nfs::car::CarRenderRecordCatalog::NameHash);
NFS_BIND_CODE(0x007398d0, nfs::car::CarRenderRecordCatalog::FindIndex);
NFS_DIAGNOSTIC_CODE(0x007398d0, nfs::car::CarRenderRecordCatalog::FindIndex);
NFS_BIND_CODE(0x007399f0, nfs::car::CarRenderRecordCatalog::ResolveSlotTypes);
NFS_DIAGNOSTIC_CODE(0x007399f0, nfs::car::CarRenderRecordCatalog::ResolveSlotTypes);
NFS_BIND_CODE(0x00739dd0, nfs::car::CarRecordReference::VariantNameHash);
NFS_DIAGNOSTIC_CODE(0x00739dd0, nfs::car::CarRecordReference::VariantNameHash);
NFS_BIND_CODE(0x00739f80, nfs::car::CarRenderRecordCatalog::ResourceCost);
NFS_DIAGNOSTIC_CODE(0x00739f80, nfs::car::CarRenderRecordCatalog::ResourceCost);

NFS_BIND_CODE(0x00756900, nfs::car::InitializeCarPartCatalogue);
NFS_DIAGNOSTIC_CODE(0x00756900, nfs::car::InitializeCarPartCatalogue);
NFS_BIND_CODE(0x0088b920, nfs::car::InitializeGlobalCarPartCatalogue);
NFS_DIAGNOSTIC_CODE(0x0088b920, nfs::car::InitializeGlobalCarPartCatalogue);
