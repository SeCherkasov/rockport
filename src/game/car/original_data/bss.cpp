// Zero-filled .data: car.
//
// The original's zero-filled tail of .data, one definition per object of the `make
// globals` map, at the place the linker gives it: every object is in its
// own subsection `.obss$0x<address>`, which cmake/win32_layout.ld
// concatenates sorted by name, that is by the original's address, each
// aligned to four as the original laid them out. The symbol is the
// object's label: `nfs_data_N` resolves to it (tools/nfsre/datanames.py),
// and `make datasrc` compares the built executable with the original image
// object by object, a pointer by what it points at. `field_XX` has a type
// the original's own reads prove (tools/nfsre/datatypes.py); `unk_XX` is a
// word or byte nothing proves a type for. Only the self-boot executable
// builds this file: the ASI module reads the same bytes inside speed.exe.

#define NFS_COPY_DEFINITIONS
#include "game/car/render/car_skin_quantization_storage.h"
#include "game/car/original_data/decal_slot_hash.h"
#include "game/car/original_data/car_resource_slots.h"
#include "game/sim/interface_list_storage.h"
#include "game/car/original_data/objects.h"
#include "game/car/original_data/vehicle_registry_storage.h"
#include "core/original_data/shared/objects.h"
#include "game/car/render/car_render_environment.h"
#include "game/car/render/door_transform_banks.h"
#include "game/car/physics/vehicle_fallback_storage.h"

#include "game/car/physics/vehicle_registries.h"

#include "game/car/suspension/drift_parameter_graph.h"

namespace nfs::copy {

static_assert(sizeof(CarSkinQuantizationStorage) == sizeof(Bss_009AE8B0));

NFS_COPY_BSS(0x009AE8B0)
constinit CarSkinQuantizationStorage NFS_COPY_NAME(carSkinQuantizationStorage) = {};
NFS_COPY_ALIAS(bss_009AE8B0, carSkinQuantizationStorage, 0);

}  // namespace nfs::copy

namespace nfs::car {

NFS_COPY_BSS(0x00938210)
constinit math::ParameterGraph NFS_COPY_NAME(driftDampingGraph) = {};
NFS_COPY_ALIAS(bss_00938210, driftDampingGraph, 0);
NFS_COPY_ALIAS(bss_00938214, driftDampingGraph, 4);

NFS_COPY_BSS(0x00938364)
constinit DriftDampingPoints NFS_COPY_NAME(driftDampingPoints) = {};
NFS_COPY_ALIAS(bss_00938364, driftDampingPoints, 0);
NFS_COPY_ALIAS(bss_00938368, driftDampingPoints, 4);
NFS_COPY_ALIAS(bss_0093836C, driftDampingPoints, 8);
NFS_COPY_ALIAS(bss_00938370, driftDampingPoints, 12);
NFS_COPY_ALIAS(bss_00938374, driftDampingPoints, 16);
NFS_COPY_ALIAS(bss_00938378, driftDampingPoints, 20);
NFS_COPY_ALIAS(bss_0093837C, driftDampingPoints, 24);
NFS_COPY_ALIAS(bss_00938380, driftDampingPoints, 28);
NFS_COPY_ALIAS(bss_00938384, driftDampingPoints, 32);
NFS_COPY_ALIAS(bss_00938388, driftDampingPoints, 36);
NFS_COPY_ALIAS(bss_0093838C, driftDampingPoints, 40);
NFS_COPY_ALIAS(bss_00938390, driftDampingPoints, 44);
NFS_COPY_ALIAS(bss_00938394, driftDampingPoints, 48);
NFS_COPY_ALIAS(bss_00938398, driftDampingPoints, 52);

}  // namespace nfs::car

namespace nfs::copy {

NFS_COPY_BSS(0x009B3674)
constinit uint32_t NFS_COPY_NAME(decalSlotHash) = {};
NFS_COPY_ALIAS(bss_009B3674, decalSlotHash, 0);

}  // namespace nfs::copy

namespace nfs::copy {

NFS_COPY_BSS(0x0092D938)
constinit WorldModelRegistry NFS_COPY_NAME(worldModelRegistry) = {};
NFS_COPY_ALIAS(bss_0092D938, worldModelRegistry, 0);

NFS_COPY_BSS(0x009357B8)
constinit VehicleBroadphaseRegistry NFS_COPY_NAME(vehicleBroadphaseRegistry) = {};
NFS_COPY_ALIAS(bss_009357B8, vehicleBroadphaseRegistry, 0);


NFS_COPY_BSS(0x009B091C)
constinit NfsPtr NFS_COPY_NAME(partModelPool) = {};
NFS_COPY_ALIAS(bss_009B091C, partModelPool, 0);

NFS_COPY_BSS(0x009B0978)
constinit NisCarLightOverrideStorage NFS_COPY_NAME(nisCarLightOverrideStorage) = {};
NFS_COPY_ALIAS(bss_009B0978, nisCarLightOverrideStorage, 0);

NFS_COPY_BSS(0x009B097C)
constinit float NFS_COPY_NAME(nisCarLightPositionX) = {};
NFS_COPY_ALIAS(bss_009B097C, nisCarLightPositionX, 0);

NFS_COPY_BSS(0x009B0980)
constinit float NFS_COPY_NAME(nisCarLightPositionY) = {};
NFS_COPY_ALIAS(bss_009B0980, nisCarLightPositionY, 0);

NFS_COPY_BSS(0x009B0984)
constinit float NFS_COPY_NAME(nisCarLightPositionZ) = {};
NFS_COPY_ALIAS(bss_009B0984, nisCarLightPositionZ, 0);

NFS_COPY_BSS(0x009B09FC)
constinit uint32_t NFS_COPY_NAME(alternateVinylResourceMode) = {};
NFS_COPY_ALIAS(bss_009B09FC, alternateVinylResourceMode, 0);

NFS_COPY_BSS(0x009B0A78)
constinit NfsPtr NFS_COPY_NAME(vehicleDamagePartPool) = {};
NFS_COPY_ALIAS(bss_009B0A78, vehicleDamagePartPool, 0);

NFS_COPY_BSS(0x009B0A7C)
constinit VehicleDamageZonePoolStorage NFS_COPY_NAME(vehicleDamageZonePoolStorage) = {};
NFS_COPY_ALIAS(bss_009B0A7C, vehicleDamageZonePoolStorage, 0);

NFS_COPY_BSS(0x009B26A8)
constinit Bss_009B26A8 NFS_COPY_NAME(carPartTableCatalog) = {};
NFS_COPY_ALIAS(bss_009B26A8, carPartTableCatalog, 0);

}  // namespace nfs::copy

namespace nfs::car {

NFS_COPY_BSS(0x009B0BF0) __attribute__((aligned(16)))
constinit RenderReferenceFrame NFS_COPY_NAME(mirrorRenderFrame) = {};

NFS_COPY_BSS(0x009B3600) __attribute__((aligned(16)))
constinit RenderReferenceFrame NFS_COPY_NAME(halfTurnRenderFrame) = {};

NFS_COPY_BSS(0x009B2800)
DoorTransformBank NFS_COPY_NAME(closedDoorTransformsStorage) = {};

NFS_COPY_BSS(0x009B2AF0)
DoorTransformBank NFS_COPY_NAME(openDoorTransformsStorage) = {};

}  // namespace nfs::car

namespace nfs::car::detail {

template <class Slot, unsigned Count>
struct ReferenceKeyAndFallbackRecords {
    volatile unsigned referenceKey;
    unsigned reserved;
    Slot records[Count];
};

// Startup writes the keys at 0x00887da0 and 0x00887e40. The slot allocators at
// 0x006959d0 and 0x00695a10 address the record arrays eight bytes later.
using NitrousKeyAndRigidBodyRecords =
    ReferenceKeyAndFallbackRecords<RigidBodyState, rigidBodyFallbackCount>;
using RigidBodyKeyAndCompactRecords =
    ReferenceKeyAndFallbackRecords<CompactVehicleSlot, compactFallbackCount>;
static_assert(sizeof(NitrousKeyAndRigidBodyRecords) == 0x2c08);
static_assert(sizeof(RigidBodyKeyAndCompactRecords) == 0x1808);
static_assert(offsetof(NitrousKeyAndRigidBodyRecords, records) == 8);
static_assert(offsetof(RigidBodyKeyAndCompactRecords, records) == 8);

NFS_COPY_BSS(0x009386C0)
constinit NitrousKeyAndRigidBodyRecords NFS_COPY_NAME(nitrousKeyAndRigidBodyRecords) = {};
NFS_COPY_ALIAS(bss_009386C0, nitrousKeyAndRigidBodyRecords, 0);
NFS_COPY_ALIAS(nitrousReferenceKey, nitrousKeyAndRigidBodyRecords, 0);
NFS_COPY_ALIAS(rigidBodyFallbackRecords, nitrousKeyAndRigidBodyRecords, 8);

NFS_COPY_BSS(0x0093B2C8)
constinit RigidBodyKeyAndCompactRecords NFS_COPY_NAME(rigidBodyKeyAndCompactRecords) = {};
NFS_COPY_ALIAS(bss_0093B2C8, rigidBodyKeyAndCompactRecords, 0);
NFS_COPY_ALIAS(rigidBodyReferenceKey, rigidBodyKeyAndCompactRecords, 0);
NFS_COPY_ALIAS(compactVehicleFallbackRecords, rigidBodyKeyAndCompactRecords, 8);

}  // namespace nfs::car::detail

namespace nfs::copy {

NFS_COPY_BSS(0x00930510)
constinit InterfaceListStorage<0x47d0, IdRegistryEntry> NFS_COPY_NAME(carModelIdRegistry) = {};
NFS_COPY_ALIAS(bss_00930510, carModelIdRegistry, 0);

NFS_COPY_BSS(0x009B3714)
constinit int32_t NFS_COPY_NAME(copLightFlickerCounter) = {};
NFS_COPY_ALIAS(bss_009B3714, copLightFlickerCounter, 0);

NFS_COPY_BSS(0x009B3520)
constinit TireStateRegistryStorage NFS_COPY_NAME(tireStateRegistry) = {};
NFS_COPY_ALIAS(bss_009B3520, tireStateRegistry, 0);

NFS_COPY_BSS(0x0092C664)
constinit uint32_t NFS_COPY_NAME(currentWorldUpdateActivity) = {};
NFS_COPY_ALIAS(bss_0092C664, currentWorldUpdateActivity, 0);

NFS_COPY_BSS(0x0092616C)
constinit SmackableInstanceCountStorage NFS_COPY_NAME(bss_0092616C) = {};

NFS_COPY_BSS(0x00937808)
constinit uint32_t NFS_COPY_NAME(bss_00937808) = {};

NFS_COPY_ALIAS(bss_009B0BF0, mirrorRenderFrame, 0x00);
NFS_COPY_ALIAS(bss_009B0BF4, mirrorRenderFrame, 0x04);
NFS_COPY_ALIAS(bss_009B0BF8, mirrorRenderFrame, 0x08);
NFS_COPY_ALIAS(bss_009B0BFC, mirrorRenderFrame, 0x0c);
NFS_COPY_ALIAS(bss_009B0C00, mirrorRenderFrame, 0x10);
NFS_COPY_ALIAS(bss_009B0C04, mirrorRenderFrame, 0x14);
NFS_COPY_ALIAS(bss_009B0C08, mirrorRenderFrame, 0x18);
NFS_COPY_ALIAS(bss_009B0C0C, mirrorRenderFrame, 0x1c);
NFS_COPY_ALIAS(bss_009B0C10, mirrorRenderFrame, 0x20);
NFS_COPY_ALIAS(bss_009B0C14, mirrorRenderFrame, 0x24);
NFS_COPY_ALIAS(bss_009B0C18, mirrorRenderFrame, 0x28);
NFS_COPY_ALIAS(bss_009B0C1C, mirrorRenderFrame, 0x2c);
NFS_COPY_ALIAS(bss_009B0C20, mirrorRenderFrame, 0x30);
NFS_COPY_ALIAS(bss_009B0C24, mirrorRenderFrame, 0x34);
NFS_COPY_ALIAS(bss_009B0C28, mirrorRenderFrame, 0x38);
NFS_COPY_ALIAS(bss_009B0C2C, mirrorRenderFrame, 0x3c);

NFS_COPY_ALIAS(bss_009B3600, halfTurnRenderFrame, 0x00);
NFS_COPY_ALIAS(bss_009B3604, halfTurnRenderFrame, 0x04);
NFS_COPY_ALIAS(bss_009B3608, halfTurnRenderFrame, 0x08);
NFS_COPY_ALIAS(bss_009B360C, halfTurnRenderFrame, 0x0c);
NFS_COPY_ALIAS(bss_009B3610, halfTurnRenderFrame, 0x10);
NFS_COPY_ALIAS(bss_009B3614, halfTurnRenderFrame, 0x14);
NFS_COPY_ALIAS(bss_009B3618, halfTurnRenderFrame, 0x18);
NFS_COPY_ALIAS(bss_009B361C, halfTurnRenderFrame, 0x1c);
NFS_COPY_ALIAS(bss_009B3620, halfTurnRenderFrame, 0x20);
NFS_COPY_ALIAS(bss_009B3624, halfTurnRenderFrame, 0x24);
NFS_COPY_ALIAS(bss_009B3628, halfTurnRenderFrame, 0x28);
NFS_COPY_ALIAS(bss_009B362C, halfTurnRenderFrame, 0x2c);
NFS_COPY_ALIAS(bss_009B3630, halfTurnRenderFrame, 0x30);
NFS_COPY_ALIAS(bss_009B3634, halfTurnRenderFrame, 0x34);
NFS_COPY_ALIAS(bss_009B3638, halfTurnRenderFrame, 0x38);
NFS_COPY_ALIAS(bss_009B363C, halfTurnRenderFrame, 0x3c);

NFS_COPY_ALIAS(bss_009B2800, closedDoorTransformsStorage, 0x00);
NFS_COPY_ALIAS(bss_009B2804, closedDoorTransformsStorage, 0x04);
NFS_COPY_ALIAS(bss_009B2808, closedDoorTransformsStorage, 0x08);
NFS_COPY_ALIAS(bss_009B280C, closedDoorTransformsStorage, 0x0c);
NFS_COPY_ALIAS(bss_009B2810, closedDoorTransformsStorage, 0x10);
NFS_COPY_ALIAS(bss_009B2814, closedDoorTransformsStorage, 0x14);
NFS_COPY_ALIAS(bss_009B2818, closedDoorTransformsStorage, 0x18);
NFS_COPY_ALIAS(bss_009B281C, closedDoorTransformsStorage, 0x1c);
NFS_COPY_ALIAS(bss_009B2820, closedDoorTransformsStorage, 0x20);
NFS_COPY_ALIAS(bss_009B2824, closedDoorTransformsStorage, 0x24);
NFS_COPY_ALIAS(bss_009B2828, closedDoorTransformsStorage, 0x28);
NFS_COPY_ALIAS(bss_009B282C, closedDoorTransformsStorage, 0x2c);
NFS_COPY_ALIAS(bss_009B2830, closedDoorTransformsStorage, 0x30);
NFS_COPY_ALIAS(bss_009B2834, closedDoorTransformsStorage, 0x34);
NFS_COPY_ALIAS(bss_009B2838, closedDoorTransformsStorage, 0x38);
NFS_COPY_ALIAS(bss_009B283C, closedDoorTransformsStorage, 0x3c);

NFS_COPY_ALIAS(bss_009B2AF0, openDoorTransformsStorage, 0x00);
NFS_COPY_ALIAS(bss_009B2AF4, openDoorTransformsStorage, 0x04);
NFS_COPY_ALIAS(bss_009B2AF8, openDoorTransformsStorage, 0x08);
NFS_COPY_ALIAS(bss_009B2AFC, openDoorTransformsStorage, 0x0c);
NFS_COPY_ALIAS(bss_009B2B00, openDoorTransformsStorage, 0x10);
NFS_COPY_ALIAS(bss_009B2B04, openDoorTransformsStorage, 0x14);
NFS_COPY_ALIAS(bss_009B2B08, openDoorTransformsStorage, 0x18);
NFS_COPY_ALIAS(bss_009B2B0C, openDoorTransformsStorage, 0x1c);
NFS_COPY_ALIAS(bss_009B2B10, openDoorTransformsStorage, 0x20);
NFS_COPY_ALIAS(bss_009B2B14, openDoorTransformsStorage, 0x24);
NFS_COPY_ALIAS(bss_009B2B18, openDoorTransformsStorage, 0x28);
NFS_COPY_ALIAS(bss_009B2B1C, openDoorTransformsStorage, 0x2c);
NFS_COPY_ALIAS(bss_009B2B20, openDoorTransformsStorage, 0x30);
NFS_COPY_ALIAS(bss_009B2B24, openDoorTransformsStorage, 0x34);
NFS_COPY_ALIAS(bss_009B2B28, openDoorTransformsStorage, 0x38);
NFS_COPY_ALIAS(bss_009B2B2C, openDoorTransformsStorage, 0x3c);

NFS_COPY_BSS(0x0091132C)
Bss_0091132C NFS_COPY_NAME(bss_0091132C) = {};

NFS_COPY_BSS(0x00926164)
uint32_t NFS_COPY_NAME(bss_00926164) = {};

NFS_COPY_BSS(0x00926168)
Bss_00926168 NFS_COPY_NAME(bss_00926168) = {};

NFS_COPY_BSS(0x0092617C)
uint32_t NFS_COPY_NAME(bss_0092617C) = {};

NFS_COPY_BSS(0x00926180)
NfsPtr NFS_COPY_NAME(bss_00926180) = {};

NFS_COPY_BSS(0x009261C0)
Bss_009261C0 NFS_COPY_NAME(bss_009261C0) = {};

NFS_COPY_BSS(0x0092C670)
uint32_t NFS_COPY_NAME(bss_0092C670) = {};

NFS_COPY_BSS(0x0092C718)
Bss_0092C718 NFS_COPY_NAME(bss_0092C718) = {};

NFS_COPY_BSS(0x00937548)
Bss_00937548 NFS_COPY_NAME(bss_00937548) = {};

NFS_COPY_BSS(0x009376C8)
Bss_009376C8 NFS_COPY_NAME(bss_009376C8) = {};

NFS_COPY_BSS(0x009377FC)
Bss_009377FC NFS_COPY_NAME(bss_009377FC) = {};

NFS_COPY_BSS(0x00937804)
Bss_00937804 NFS_COPY_NAME(bss_00937804) = {};

NFS_COPY_BSS(0x0093839C)
uint32_t NFS_COPY_NAME(bss_0093839C) = {};

NFS_COPY_BSS(0x009383A8)
Bss_009383A8 NFS_COPY_NAME(bss_009383A8) = {};

NFS_COPY_BSS(0x009383B0)
Bss_009383B0 NFS_COPY_NAME(bss_009383B0) = {};

NFS_COPY_BSS(0x009384B0)
Bss_009384B0 NFS_COPY_NAME(bss_009384B0) = {};

NFS_COPY_BSS(0x009AF270)
CarSlotTypeScratch NFS_COPY_NAME(group_009AF270) = {};
NFS_COPY_ALIAS(bss_009AF270, group_009AF270, 0);
NFS_COPY_ALIAS(bss_009AF274, group_009AF270, 4);

NFS_COPY_BSS(0x009B0910)
Bss_009B0910 NFS_COPY_NAME(bss_009B0910) = {};

NFS_COPY_BSS(0x009B0968)
float NFS_COPY_NAME(bss_009B0968) = {};

NFS_COPY_BSS(0x009B098C)
uint32_t NFS_COPY_NAME(bss_009B098C) = {};

NFS_COPY_BSS(0x009B0990)
uint32_t NFS_COPY_NAME(bss_009B0990) = {};

NFS_COPY_BSS(0x009B09DC)
uint32_t NFS_COPY_NAME(bss_009B09DC) = {};

NFS_COPY_BSS(0x009B0BD8)
Bss_009B0BD8 NFS_COPY_NAME(bss_009B0BD8) = {};

NFS_COPY_BSS(0x009B2AC0)
Bss_009B2AC0 NFS_COPY_NAME(bss_009B2AC0) = {};

NFS_COPY_BSS(0x009B3670)
uint32_t NFS_COPY_NAME(bss_009B3670) = {};

NFS_COPY_BSS(0x009B3678)
uint32_t NFS_COPY_NAME(bss_009B3678) = {};

NFS_COPY_BSS(0x009B367C)
uint32_t NFS_COPY_NAME(bss_009B367C) = {};

NFS_COPY_BSS(0x009B3680)
uint32_t NFS_COPY_NAME(bss_009B3680) = {};

NFS_COPY_BSS(0x009B3684)
uint32_t NFS_COPY_NAME(bss_009B3684) = {};

NFS_COPY_BSS(0x009B3688)
uint32_t NFS_COPY_NAME(bss_009B3688) = {};

NFS_COPY_BSS(0x009B368C)
uint32_t NFS_COPY_NAME(bss_009B368C) = {};

NFS_COPY_BSS(0x009B3690)
uint32_t NFS_COPY_NAME(bss_009B3690) = {};

NFS_COPY_BSS(0x009B3694)
uint32_t NFS_COPY_NAME(bss_009B3694) = {};

NFS_COPY_BSS(0x009B3698)
uint32_t NFS_COPY_NAME(bss_009B3698) = {};

NFS_COPY_BSS(0x009B369C)
uint32_t NFS_COPY_NAME(bss_009B369C) = {};

NFS_COPY_BSS(0x009B36A0)
uint32_t NFS_COPY_NAME(bss_009B36A0) = {};

NFS_COPY_BSS(0x009B36A4)
uint32_t NFS_COPY_NAME(bss_009B36A4) = {};

NFS_COPY_BSS(0x009B36A8)
uint32_t NFS_COPY_NAME(bss_009B36A8) = {};

NFS_COPY_BSS(0x009B36AC)
uint32_t NFS_COPY_NAME(bss_009B36AC) = {};

NFS_COPY_BSS(0x009B36B0)
uint32_t NFS_COPY_NAME(bss_009B36B0) = {};

NFS_COPY_BSS(0x009B36B4)
uint32_t NFS_COPY_NAME(bss_009B36B4) = {};

NFS_COPY_BSS(0x009B36B8)
uint32_t NFS_COPY_NAME(bss_009B36B8) = {};

NFS_COPY_BSS(0x009B36BC)
uint32_t NFS_COPY_NAME(bss_009B36BC) = {};

NFS_COPY_BSS(0x009B36C0)
uint32_t NFS_COPY_NAME(bss_009B36C0) = {};

NFS_COPY_BSS(0x009B36C4)
uint32_t NFS_COPY_NAME(bss_009B36C4) = {};

NFS_COPY_BSS(0x009B36C8)
uint32_t NFS_COPY_NAME(bss_009B36C8) = {};

NFS_COPY_BSS(0x009B36CC)
uint32_t NFS_COPY_NAME(bss_009B36CC) = {};

NFS_COPY_BSS(0x009B36D0)
uint32_t NFS_COPY_NAME(bss_009B36D0) = {};

NFS_COPY_BSS(0x009B36D4)
Bss_009B36D4 NFS_COPY_NAME(bss_009B36D4) = {};

NFS_COPY_BSS(0x009B9E50)
uint32_t NFS_COPY_NAME(bss_009B9E50) = {};

NFS_COPY_BSS(0x009B9E54)
uint32_t NFS_COPY_NAME(bss_009B9E54) = {};

NFS_COPY_BSS(0x0092C660)
constinit NfsPtr NFS_COPY_NAME(bss_0092C660) = {};

NFS_COPY_BSS(0x009377C8)
constinit uint32_t NFS_COPY_NAME(bss_009377C8) = {};

static_assert(sizeof(Bss_009377D0) == 0x24);
NFS_COPY_BSS(0x009377D0)
constinit Bss_009377D0 NFS_COPY_NAME(bss_009377D0) = {};
NFS_COPY_ALIAS(tire_lateral_zero_degree_samples, bss_009377D0, 8);

NFS_COPY_BSS(0x00937800)
constinit float NFS_COPY_NAME(bss_00937800) = {};

NFS_COPY_BSS(0x0092C4E4)
constinit ::nfs::containers::NodeList NFS_COPY_NAME(vehicleOverlapRegistry) = {};
NFS_COPY_ALIAS(bss_0092C4E4, vehicleOverlapRegistry, 0);

NFS_COPY_BSS(0x0092C4F0)
constinit uint32_t NFS_COPY_NAME(tractorVehicleKindHash) = {};
NFS_COPY_ALIAS(bss_0092C4F0, tractorVehicleKindHash, 0);

NFS_COPY_BSS(0x0092C504)
constinit uint32_t NFS_COPY_NAME(trailerVehicleKindHash) = {};
NFS_COPY_ALIAS(bss_0092C504, trailerVehicleKindHash, 0);

NFS_COPY_BSS(0x0092C52C)
constinit uint32_t NFS_COPY_NAME(carVehicleKindHash) = {};
NFS_COPY_ALIAS(bss_0092C52C, carVehicleKindHash, 0);

}  // namespace nfs::copy
