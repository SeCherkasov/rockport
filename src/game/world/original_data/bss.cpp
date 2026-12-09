// Zero-filled .data: world.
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
#include "game/world/legacy/debug_world_activity.h"
#include "game/world/streaming/seeulator_gate.h"
#include "core/original_data/shared/scene_visibility_override.h"
#include "game/world/original_data/scenery_effect_slots.h"
#include "game/world/original_data/world_object_slots.h"
#include "game/world/triggers/world_publication.h"
#include "game/world/render/world_model_storage.h"
#include "game/world/original_data/objects.h"
#include "game/world/original_data/streaming_bounds_registry.h"
#include "core/original_data/shared/objects.h"
#include "game/world/roads/road_profile_storage.h"
#include "game/world/streaming/world_streaming_depth.h"
#include "game/world/spatial/ground_shadow_reference.h"

#include "game/world/vehicles/vehicle_chunk_publication.h"

#include "game/world/scenery/scenery_camera_position.h"
#include "game/world/roads/current_track.h"
#include "game/car/physics/vehicle_registries.h"

namespace nfs {

NFS_COPY_BSS(0x009A3A70)
constinit SceneVisibilityOverrideStorage NFS_COPY_NAME(sceneVisibilityOverrides) = {};
NFS_COPY_ALIAS(bss_009A3A70, sceneVisibilityOverrides, 0x00);

}  // namespace nfs

namespace nfs::copy {

NFS_COPY_BSS(0x009A3A48)
constinit uint32_t NFS_COPY_NAME(seeulatorEnabledWord) = {};
NFS_COPY_ALIAS(bss_009A3A48, seeulatorEnabledWord, 0);

}  // namespace nfs::copy

namespace nfs::copy {

NFS_COPY_BSS(0x009A39F4)
constinit memory::SlotPool* NFS_COPY_NAME(skidSetPool) = {};
NFS_COPY_ALIAS(bss_009A39F4, skidSetPool, 0);

NFS_COPY_BSS(0x009A3A64)
constinit world::SceneryRecord* NFS_COPY_NAME(sceneryRecordTable) = {};
NFS_COPY_ALIAS(bss_009A3A64, sceneryRecordTable, 0);

}  // namespace nfs::copy

namespace nfs::world {

NFS_COPY_BSS(0x009A3B40)
constinit SceneryCameraPosition NFS_COPY_NAME(sceneryCameraPosition) = {};
NFS_COPY_ALIAS(bss_009A3B40, sceneryCameraPosition, 0);
NFS_COPY_ALIAS(bss_009A3B44, sceneryCameraPosition, 4);
NFS_COPY_ALIAS(bss_009A3B48, sceneryCameraPosition, 8);

}  // namespace nfs::world

namespace nfs::world::detail {

NFS_COPY_BSS(0x00915FD8)
constinit unsigned NFS_COPY_NAME(worldStreamingDepth) = {};
NFS_COPY_ALIAS(bss_00915FD8, worldStreamingDepth, 0);

}  // namespace nfs::world::detail

namespace nfs::copy {

NFS_COPY_BSS(0x0092D0D8)
constinit TriggerBodyRegistry NFS_COPY_NAME(triggerBodyRegistry) = {};
NFS_COPY_ALIAS(bss_0092D0D8, triggerBodyRegistry, 0);

NFS_COPY_BSS(0x009A3A20)
constinit world::TrackRecord* NFS_COPY_NAME(currentTrackRecord) = nullptr;
NFS_COPY_ALIAS(bss_009A3A20, currentTrackRecord, 0);

NFS_COPY_BSS(0x009B0858)
constinit NfsPtr NFS_COPY_NAME(activeWorldInstance) = {};
NFS_COPY_ALIAS(bss_009B0858, activeWorldInstance, 0);

NFS_COPY_BSS(0x009B0950)
constinit CarEffectPositionPoolStorage NFS_COPY_NAME(carEffectPositionPoolStorage) = {};
NFS_COPY_ALIAS(bss_009B0950, carEffectPositionPoolStorage, 0);

NFS_COPY_BSS(0x009B09A0)
constinit GroundShadowFadeStorage NFS_COPY_NAME(groundShadowFadeStorage) = {};
NFS_COPY_ALIAS(bss_009B09A0, groundShadowFadeStorage, 0);

NFS_COPY_BSS(0x009B0BC0)
constinit HelicopterPolygonRing NFS_COPY_NAME(helicopterPolygonRing) = {};
NFS_COPY_ALIAS(bss_009B0BC0, helicopterPolygonRing, 0);

NFS_COPY_BSS(0x009B27EC)
constinit FrontendRenderingCarRing NFS_COPY_NAME(frontendRenderingCarRing) = {};
NFS_COPY_ALIAS(bss_009B27EC, frontendRenderingCarRing, 0);

NFS_COPY_BSS(0x009B2C00)
constinit Bss_009B2C00 NFS_COPY_NAME(carLoaderStorage) = {};
NFS_COPY_ALIAS(bss_009B2C00, carLoaderStorage, 0);

}  // namespace nfs::copy

namespace nfs::copy {

NFS_COPY_BSS(0x009B3918)
constinit void* NFS_COPY_NAME(publishedWorldState) = {};
NFS_COPY_ALIAS(bss_009B3918, publishedWorldState, 0);

NFS_COPY_BSS(0x009B3904)
constinit world::WTriggerManager* NFS_COPY_NAME(publishedWorldTriggerManager) = {};
NFS_COPY_ALIAS(bss_009B3904, publishedWorldTriggerManager, 0);

NFS_COPY_BSS(0x009B0A2C)
constinit memory::SlotPool* NFS_COPY_NAME(worldModelPool) = {};
NFS_COPY_ALIAS(bss_009B0A2C, worldModelPool, 0);

NFS_COPY_BSS(0x009B0F90)
constinit containers::RingLinks NFS_COPY_NAME(worldModelRing) = {};
NFS_COPY_ALIAS(bss_009B0F90, worldModelRing, 0);

NFS_COPY_BSS(0x009B09BC)
constinit VehiclePartRegistryPublication NFS_COPY_NAME(vehiclePartRegistryPublication) = {};
NFS_COPY_ALIAS(bss_009B09BC, vehiclePartRegistryPublication, 0);
NFS_COPY_ALIAS(bss_009B09C0, vehiclePartRegistryPublication, 4);
NFS_COPY_ALIAS(bss_009B09C4, vehiclePartRegistryPublication, 8);
NFS_COPY_ALIAS(bss_009B09C8, vehiclePartRegistryPublication, 12);
NFS_COPY_ALIAS(bss_009B09CC, vehiclePartRegistryPublication, 16);
NFS_COPY_ALIAS(bss_009B09D0, vehiclePartRegistryPublication, 20);
NFS_COPY_ALIAS(bss_009B09D4, vehiclePartRegistryPublication, 24);

NFS_COPY_BSS(0x009B09D8)
constinit unsigned char* NFS_COPY_NAME(vehicleModelRecords) = {};
NFS_COPY_ALIAS(bss_009B09D8, vehicleModelRecords, 0);

NFS_COPY_BSS(0x009B09E0)
constinit VehicleAuxiliaryTablePublication NFS_COPY_NAME(vehicleAuxiliaryTablePublication) = {};
NFS_COPY_ALIAS(bss_009B09E0, vehicleAuxiliaryTablePublication, 0);
NFS_COPY_ALIAS(bss_009B09E4, vehicleAuxiliaryTablePublication, 4);
NFS_COPY_ALIAS(bss_009B09E8, vehicleAuxiliaryTablePublication, 8);
NFS_COPY_ALIAS(bss_009B09EC, vehicleAuxiliaryTablePublication, 12);
NFS_COPY_ALIAS(bss_009B09F0, vehicleAuxiliaryTablePublication, 16);
NFS_COPY_ALIAS(bss_009B09F4, vehicleAuxiliaryTablePublication, 20);

NFS_COPY_BSS(0x009B0C60)
constinit GroundShadowReference NFS_COPY_NAME(groundShadowReference) = {};
NFS_COPY_ALIAS(bss_009B0C60, groundShadowReference, 0);
NFS_COPY_ALIAS(bss_009B0C64, groundShadowReference, 4);
NFS_COPY_ALIAS(bss_009B0C68, groundShadowReference, 8);
NFS_COPY_ALIAS(bss_009B0C70, groundShadowReference, 16);
NFS_COPY_ALIAS(bss_009B0C74, groundShadowReference, 20);
NFS_COPY_ALIAS(bss_009B0C78, groundShadowReference, 24);

NFS_COPY_BSS(0x009B3830)
constinit DefaultRoadLaneProfileStorage NFS_COPY_NAME(defaultRoadLaneProfile) = {};
NFS_COPY_ALIAS(bss_009B3830, defaultRoadLaneProfile, 0);

NFS_COPY_BSS(0x009B3A14)
constinit float NFS_COPY_NAME(roadSegmentLengthScale) = {};
NFS_COPY_ALIAS(bss_009B3A14, roadSegmentLengthScale, 0);

NFS_COPY_BSS(0x009B3A68)
constinit float NFS_COPY_NAME(roadLaneProfileScale) = {};
NFS_COPY_ALIAS(bss_009B3A68, roadLaneProfileScale, 0);

NFS_COPY_BSS(0x009B0A38)
constinit float NFS_COPY_NAME(rainDropHeightBias) = {};
NFS_COPY_ALIAS(bss_009B0A38, rainDropHeightBias, 0);

NFS_COPY_BSS(0x009B08F8)
constinit NfsPtr NFS_COPY_NAME(debugVehicleSelection) = {};
NFS_COPY_ALIAS(bss_009B08F8, debugVehicleSelection, 0);

NFS_COPY_BSS(0x009AA494)
constinit StreamedTrackRecordRingStorage NFS_COPY_NAME(streamedTrackRecordRing) = {};
NFS_COPY_ALIAS(bss_009AA494, streamedTrackRecordRing, 0);

NFS_COPY_BSS(0x009B0A10)
constinit CarLoaderContextDepthStorage NFS_COPY_NAME(bss_009B0A10) = {};

NFS_COPY_BSS(0x009B0A48)
constinit float NFS_COPY_NAME(bss_009B0A48) = {};

NFS_COPY_BSS(0x009B391C)
constinit uint32_t NFS_COPY_NAME(bss_009B391C) = {};

NFS_COPY_BSS(0x0090E674)
uint32_t NFS_COPY_NAME(bss_0090E674) = {};

NFS_COPY_BSS(0x00913BE4)
Bss_00913BE4 NFS_COPY_NAME(bss_00913BE4) = {};

NFS_COPY_BSS(0x00915F78)
Group_00915F78 NFS_COPY_NAME(group_00915F78) = {};
NFS_COPY_ALIAS(bss_00915F78, group_00915F78, 0);
NFS_COPY_ALIAS(bss_00915F79, group_00915F78, 1);

NFS_COPY_BSS(0x00916008)
uint32_t NFS_COPY_NAME(bss_00916008) = {};

NFS_COPY_BSS(0x00925954)
uint32_t NFS_COPY_NAME(bss_00925954) = {};

NFS_COPY_BSS(0x00925958)
uint32_t NFS_COPY_NAME(bss_00925958) = {};

NFS_COPY_BSS(0x00926150)
float NFS_COPY_NAME(bss_00926150) = {};

NFS_COPY_BSS(0x00926154)
float NFS_COPY_NAME(bss_00926154) = {};

NFS_COPY_BSS(0x00926158)
Bss_00926158 NFS_COPY_NAME(bss_00926158) = {};

NFS_COPY_BSS(0x00988E74)
float NFS_COPY_NAME(bss_00988E74) = {};

NFS_COPY_BSS(0x00993F60)
Bss_00993F60 NFS_COPY_NAME(bss_00993F60) = {};

NFS_COPY_BSS(0x009942D8)
Bss_009942D8 NFS_COPY_NAME(bss_009942D8) = {};

NFS_COPY_BSS(0x0099434C)
Bss_0099434C NFS_COPY_NAME(bss_0099434C) = {};

NFS_COPY_BSS(0x00994354)
Bss_00994354 NFS_COPY_NAME(bss_00994354) = {};

NFS_COPY_BSS(0x0099435C)
float NFS_COPY_NAME(bss_0099435C) = {};

NFS_COPY_BSS(0x00994360)
Bss_00994360 NFS_COPY_NAME(bss_00994360) = {};

NFS_COPY_BSS(0x009A2DC8)
uint32_t NFS_COPY_NAME(bss_009A2DC8) = {};

NFS_COPY_BSS(0x009A2DCC)
Bss_009A2DCC NFS_COPY_NAME(bss_009A2DCC) = {};

NFS_COPY_BSS(0x009A2DD8)
Bss_009A2DD8 NFS_COPY_NAME(bss_009A2DD8) = {};

NFS_COPY_BSS(0x009A2F40)
Bss_009A2F40 NFS_COPY_NAME(bss_009A2F40) = {};

NFS_COPY_BSS(0x009A39F8)
uint32_t NFS_COPY_NAME(bss_009A39F8) = {};

NFS_COPY_BSS(0x009A39FC)
uint32_t NFS_COPY_NAME(bss_009A39FC) = {};

NFS_COPY_BSS(0x009A3A00)
NfsPtr NFS_COPY_NAME(bss_009A3A00) = {};

NFS_COPY_BSS(0x009A3A04)
uint32_t NFS_COPY_NAME(bss_009A3A04) = {};

NFS_COPY_BSS(0x009A3A08)
uint32_t NFS_COPY_NAME(bss_009A3A08) = {};

NFS_COPY_BSS(0x009A3A0C)
Bss_009A3A0C NFS_COPY_NAME(bss_009A3A0C) = {};

NFS_COPY_BSS(0x009A3A14)
uint32_t NFS_COPY_NAME(bss_009A3A14) = {};

NFS_COPY_BSS(0x009A3A18)
Bss_009A3A18 NFS_COPY_NAME(bss_009A3A18) = {};

NFS_COPY_BSS(0x009A3A2C)
Bss_009A3A2C NFS_COPY_NAME(bss_009A3A2C) = {};

NFS_COPY_BSS(0x009A3A38)
uint32_t NFS_COPY_NAME(bss_009A3A38) = {};

NFS_COPY_BSS(0x009A3A3C)
uint32_t NFS_COPY_NAME(bss_009A3A3C) = {};

NFS_COPY_BSS(0x009A3A40)
uint32_t NFS_COPY_NAME(bss_009A3A40) = {};

NFS_COPY_BSS(0x009A3A44)
uint32_t NFS_COPY_NAME(bss_009A3A44) = {};

NFS_COPY_BSS(0x009A3A4C)
uint32_t NFS_COPY_NAME(bss_009A3A4C) = {};

NFS_COPY_BSS(0x009A3A50)
uint32_t NFS_COPY_NAME(bss_009A3A50) = {};

NFS_COPY_BSS(0x009A3A54)
uint32_t NFS_COPY_NAME(bss_009A3A54) = {};

NFS_COPY_BSS(0x009A3A58)
uint32_t NFS_COPY_NAME(bss_009A3A58) = {};

NFS_COPY_BSS(0x009A3A5C)
uint32_t NFS_COPY_NAME(bss_009A3A5C) = {};

NFS_COPY_BSS(0x009A3A60)
uint32_t NFS_COPY_NAME(bss_009A3A60) = {};

NFS_COPY_BSS(0x009A3A68)
uint32_t NFS_COPY_NAME(bss_009A3A68) = {};

NFS_COPY_BSS(0x009A3A6C)
NfsPtr NFS_COPY_NAME(bss_009A3A6C) = {};

NFS_COPY_BSS(0x009A3A78)
Bss_009A3A78 NFS_COPY_NAME(bss_009A3A78) = {};

NFS_COPY_BSS(0x009A3A80)
uint32_t NFS_COPY_NAME(bss_009A3A80) = {};

NFS_COPY_BSS(0x009A3A84)
uint32_t NFS_COPY_NAME(bss_009A3A84) = {};

// The separate three words following the counters are still named by a data table.
using StreamedMemberTail = uint32_t[3];
NFS_COPY_BSS(0x009A3AAC)
StreamedMemberTail NFS_COPY_NAME(bss_009A3AAC) = {};

NFS_COPY_BSS(0x009A3AB8)
uint32_t NFS_COPY_NAME(bss_009A3AB8) = {};

NFS_COPY_BSS(0x009A3AC4)
NfsPtr NFS_COPY_NAME(bss_009A3AC4) = {};

NFS_COPY_BSS(0x009A3AC8)
NfsPtr NFS_COPY_NAME(bss_009A3AC8) = {};

NFS_COPY_BSS(0x009A3ACC)
uint32_t NFS_COPY_NAME(bss_009A3ACC) = {};

NFS_COPY_BSS(0x009A3B30)
Bss_009A3B30 NFS_COPY_NAME(bss_009A3B30) = {};

NFS_COPY_BSS(0x009AA478)
Bss_009AA478 NFS_COPY_NAME(bss_009AA478) = {};

NFS_COPY_BSS(0x009AA480)
Bss_009AA480 NFS_COPY_NAME(bss_009AA480) = {};

NFS_COPY_BSS(0x009AA48C)
Bss_009AA48C NFS_COPY_NAME(bss_009AA48C) = {};

NFS_COPY_BSS(0x009AA4AC)
Bss_009AA4AC NFS_COPY_NAME(bss_009AA4AC) = {};

NFS_COPY_BSS(0x009AA4C4)
Bss_009AA4C4 NFS_COPY_NAME(bss_009AA4C4) = {};

NFS_COPY_BSS(0x009AA4D0)
Bss_009AA4D0 NFS_COPY_NAME(bss_009AA4D0) = {};

NFS_COPY_BSS(0x009AA4D8)
Bss_009AA4D8 NFS_COPY_NAME(bss_009AA4D8) = {};

NFS_COPY_BSS(0x009AB24C)
Bss_009AB24C NFS_COPY_NAME(bss_009AB24C) = {};

NFS_COPY_BSS(0x009AB254)
float NFS_COPY_NAME(bss_009AB254) = {};

NFS_COPY_BSS(0x009AB678)
Bss_009AB678 NFS_COPY_NAME(bss_009AB678) = {};

NFS_COPY_BSS(0x009AE354)
uint32_t NFS_COPY_NAME(bss_009AE354) = {};

NFS_COPY_BSS(0x009AE358)
uint32_t NFS_COPY_NAME(bss_009AE358) = {};

NFS_COPY_BSS(0x009AE35C)
Bss_009AE35C NFS_COPY_NAME(bss_009AE35C) = {};

NFS_COPY_BSS(0x009AE4A0)
Bss_009AE4A0 NFS_COPY_NAME(bss_009AE4A0) = {};

NFS_COPY_BSS(0x009AF27C)
int32_t NFS_COPY_NAME(bss_009AF27C) = {};

NFS_COPY_BSS(0x009AF280)
uint32_t NFS_COPY_NAME(bss_009AF280) = {};

NFS_COPY_BSS(0x009AF284)
uint32_t NFS_COPY_NAME(bss_009AF284) = {};

NFS_COPY_BSS(0x009AF288)
Bss_009AF288 NFS_COPY_NAME(bss_009AF288) = {};

NFS_COPY_BSS(0x009B0788)
NfsPtr NFS_COPY_NAME(bss_009B0788) = {};

NFS_COPY_BSS(0x009B078C)
Bss_009B078C NFS_COPY_NAME(bss_009B078C) = {};

NFS_COPY_BSS(0x009B085C)
Bss_009B085C NFS_COPY_NAME(bss_009B085C) = {};

NFS_COPY_BSS(0x009B08A4)
uint32_t NFS_COPY_NAME(bss_009B08A4) = {};

NFS_COPY_BSS(0x009B08FC)
Group_009B08FC NFS_COPY_NAME(group_009B08FC) = {};
NFS_COPY_ALIAS(bss_009B08FC, group_009B08FC, 0);
NFS_COPY_ALIAS(bss_009B08FD, group_009B08FC, 1);

NFS_COPY_BSS(0x009B0900)
NfsPtr NFS_COPY_NAME(bss_009B0900) = {};

NFS_COPY_BSS(0x009B0908)
uint32_t NFS_COPY_NAME(bss_009B0908) = {};

NFS_COPY_BSS(0x009B090C)
uint32_t NFS_COPY_NAME(bss_009B090C) = {};

NFS_COPY_BSS(0x009B0920)
Bss_009B0920 NFS_COPY_NAME(bss_009B0920) = {};

NFS_COPY_BSS(0x009B092C)
uint32_t NFS_COPY_NAME(bss_009B092C) = {};

NFS_COPY_BSS(0x009B0930)
uint32_t NFS_COPY_NAME(bss_009B0930) = {};

NFS_COPY_BSS(0x009B0934)
Bss_009B0934 NFS_COPY_NAME(bss_009B0934) = {};

NFS_COPY_BSS(0x009B0940)
Bss_009B0940 NFS_COPY_NAME(bss_009B0940) = {};

NFS_COPY_BSS(0x009B096C)
Bss_009B096C NFS_COPY_NAME(bss_009B096C) = {};

NFS_COPY_BSS(0x009B0974)
uint32_t NFS_COPY_NAME(bss_009B0974) = {};

NFS_COPY_BSS(0x009B0994)
Bss_009B0994 NFS_COPY_NAME(bss_009B0994) = {};

NFS_COPY_BSS(0x009B099C)
float NFS_COPY_NAME(bss_009B099C) = {};

NFS_COPY_BSS(0x009B09B4)
uint32_t NFS_COPY_NAME(bss_009B09B4) = {};

NFS_COPY_BSS(0x009B09B8)
NfsPtr NFS_COPY_NAME(bss_009B09B8) = {};

NFS_COPY_BSS(0x009B0A18)
uint32_t NFS_COPY_NAME(bss_009B0A18) = {};

NFS_COPY_BSS(0x009B0A1C)
Bss_009B0A1C NFS_COPY_NAME(bss_009B0A1C) = {};

NFS_COPY_BSS(0x009B0A30)
uint32_t NFS_COPY_NAME(bss_009B0A30) = {};

NFS_COPY_BSS(0x009B0A34)
float NFS_COPY_NAME(bss_009B0A34) = {};

NFS_COPY_BSS(0x009B0A3C)
float NFS_COPY_NAME(bss_009B0A3C) = {};

NFS_COPY_BSS(0x009B0A40)
Bss_009B0A40 NFS_COPY_NAME(bss_009B0A40) = {};

NFS_COPY_BSS(0x009B0A4C)
uint32_t NFS_COPY_NAME(bss_009B0A4C) = {};

NFS_COPY_BSS(0x009B0A50)
Bss_009B0A50 NFS_COPY_NAME(bss_009B0A50) = {};

NFS_COPY_BSS(0x009B0A58)
Bss_009B0A58 NFS_COPY_NAME(bss_009B0A58) = {};

NFS_COPY_BSS(0x009B0A70)
uint32_t NFS_COPY_NAME(bss_009B0A70) = {};

NFS_COPY_BSS(0x009B0AA0)
float NFS_COPY_NAME(bss_009B0AA0) = {};

NFS_COPY_BSS(0x009B0AA4)
float NFS_COPY_NAME(bss_009B0AA4) = {};

NFS_COPY_BSS(0x009B0AA8)
Bss_009B0AA8 NFS_COPY_NAME(bss_009B0AA8) = {};

NFS_COPY_BSS(0x009B0BC8)
Bss_009B0BC8 NFS_COPY_NAME(bss_009B0BC8) = {};

NFS_COPY_BSS(0x009B0BD0)
float NFS_COPY_NAME(bss_009B0BD0) = {};

NFS_COPY_BSS(0x009B0C3C)
Bss_009B0C3C NFS_COPY_NAME(bss_009B0C3C) = {};

NFS_COPY_BSS(0x009B27E0)
uint32_t NFS_COPY_NAME(bss_009B27E0) = {};

NFS_COPY_BSS(0x009B27E4)
Bss_009B27E4 NFS_COPY_NAME(bss_009B27E4) = {};


NFS_COPY_BSS(0x009B2A10)
Bss_009B2A10 NFS_COPY_NAME(bss_009B2A10) = {};

NFS_COPY_BSS(0x009B2A90)
Bss_009B2A90 NFS_COPY_NAME(bss_009B2A90) = {};


NFS_COPY_BSS(0x009B3504)
Bss_009B3504 NFS_COPY_NAME(bss_009B3504) = {};

NFS_COPY_BSS(0x009B3510)
Bss_009B3510 NFS_COPY_NAME(bss_009B3510) = {};

NFS_COPY_BSS(0x009B3718)
Bss_009B3718 NFS_COPY_NAME(bss_009B3718) = {};

NFS_COPY_BSS(0x009B3720)
Bss_009B3720 NFS_COPY_NAME(bss_009B3720) = {};

NFS_COPY_BSS(0x009B3788)
float NFS_COPY_NAME(bss_009B3788) = {};

NFS_COPY_BSS(0x009B3790)
Bss_009B3790 NFS_COPY_NAME(bss_009B3790) = {};

NFS_COPY_BSS(0x009B37A0)
uint32_t NFS_COPY_NAME(bss_009B37A0) = {};

NFS_COPY_BSS(0x009B37A4)
float NFS_COPY_NAME(bss_009B37A4) = {};

NFS_COPY_BSS(0x009B3828)
Group_009B3828 NFS_COPY_NAME(group_009B3828) = {};
NFS_COPY_ALIAS(bss_009B3828, group_009B3828, 0);
NFS_COPY_ALIAS(bss_009B3829, group_009B3828, 1);

NFS_COPY_BSS(0x009B38E8)
Bss_009B38E8 NFS_COPY_NAME(bss_009B38E8) = {};

NFS_COPY_BSS(0x009B3900)
Bss_009B3900 NFS_COPY_NAME(bss_009B3900) = {};

NFS_COPY_BSS(0x009B3A08)
Bss_009B3A08 NFS_COPY_NAME(bss_009B3A08) = {};

NFS_COPY_BSS(0x009B3A18)
uint32_t NFS_COPY_NAME(bss_009B3A18) = {};

NFS_COPY_BSS(0x009B3A6C)
Bss_009B3A6C NFS_COPY_NAME(bss_009B3A6C) = {};

static_assert(sizeof(Bss_00925B08) == 0x8);
NFS_COPY_BSS(0x00925B08)
constinit Bss_00925B08 NFS_COPY_NAME(bss_00925B08) = {};

NFS_COPY_BSS(0x0092C5B8)
constinit ::nfs::containers::RingLinks NFS_COPY_NAME(streamingBoundsRegistry) = {};
NFS_COPY_ALIAS(bss_0092C5B8, streamingBoundsRegistry, 0);

}  // namespace nfs::copy

namespace nfs::copy {

NFS_COPY_BSS(0x009B0904)
constinit DebugWorldActivity NFS_COPY_NAME(debugWorldActivity) = {};
NFS_COPY_ALIAS(bss_009B0904, debugWorldActivity, 0);

}  // namespace nfs::copy
