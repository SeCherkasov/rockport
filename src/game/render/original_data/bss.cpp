#define NFS_COPY_DEFINITIONS
#include "game/render/original_data/screenshot_request_slot.h"
#include "game/render/resources/pending_solid_resources.h"
#include "game/render/scene/scene_view_layout.h"
#include "game/render/geometry/frame_arena_storage.h"
#include "game/render/geometry/render_pools.h"
#include "game/render/lighting/sun_resources.h"
#include "game/render/resources/keyed_render_records.h"
#include "game/render/resources/render_resource_fixups.h"
// Zero-filled .data: render.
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

#include "game/render/resources/geometry_record_ring.h"
#include "game/render/scene/sky_rotation_storage.h"
#include "game/render/resources/retirement.h"
#include "game/render/device/vertex_declarations.h"
#include "game/render/particles/emittersystem.h"
#include "game/render/postprocess/visual_treatment.h"
#include "game/render/scene/frame_counters.h"
#include "game/render/scene/render_frame_stamp.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::copy {

NFS_COPY_BSS(0x00982BF8)
constinit uint32_t NFS_COPY_NAME(screenshotRequested) = {};
NFS_COPY_ALIAS(bss_00982BF8, screenshotRequested, 0);

}  // namespace nfs::copy

namespace nfs::render {

static_assert(sizeof(ResourceLink) == 8);
static_assert(offsetof(ResourceLink, previous) == 4);
NFS_COPY_BSS(0x00987AF0)
constinit ResourceLink NFS_COPY_NAME(geometryRecordRing) = {};
NFS_COPY_ALIAS(bss_00987AF0, geometryRecordRing, 0);

NFS_COPY_BSS(0x00988574)
constinit SkyRotationStorage NFS_COPY_NAME(skyRotationStorage) = {};
NFS_COPY_ALIAS(bss_00988574, skyRotationStorage, 0);

}  // namespace nfs::render

namespace nfs::render {

NFS_COPY_BSS(0x00917400)
constinit PendingSolidResources NFS_COPY_NAME(pendingSolidResources) = {};
NFS_COPY_ALIAS(bss_00917400, pendingSolidResources, 0x00);

namespace detail {

NFS_COPY_BSS(0x00915FB4)
constinit memory::SlotPool* NFS_COPY_NAME(renderModelPool) = {};
NFS_COPY_ALIAS(bss_00915FB4, renderModelPool, 0);

NFS_COPY_BSS(0x00916044)
constinit memory::SlotPool* NFS_COPY_NAME(renderTexturePackPool) = {};
NFS_COPY_ALIAS(bss_00916044, renderTexturePackPool, 0);

NFS_COPY_BSS(0x00916054)
constinit SunRecord* NFS_COPY_NAME(currentSunRecord) = {};
NFS_COPY_ALIAS(bss_00916054, currentSunRecord, 0);

NFS_COPY_BSS(0x00916064)
constinit memory::SlotPool* NFS_COPY_NAME(renderEmitterPool) = {};
NFS_COPY_ALIAS(bss_00916064, renderEmitterPool, 0);

NFS_COPY_BSS(0x00916068)
constinit memory::SlotPool* NFS_COPY_NAME(renderEmitterGroupPool) = {};
NFS_COPY_ALIAS(bss_00916068, renderEmitterGroupPool, 0);

}  // namespace detail
namespace detail {

NFS_COPY_BSS(0x00915FE0)
constinit unsigned NFS_COPY_NAME(renderObjectPackagesDirty) = {};
NFS_COPY_ALIAS(bss_00915FE0, renderObjectPackagesDirty, 0);

NFS_COPY_BSS(0x00915FE4)
constinit unsigned NFS_COPY_NAME(renderTextureBindingsDirty) = {};
NFS_COPY_ALIAS(bss_00915FE4, renderTextureBindingsDirty, 0);

}  // namespace detail

NFS_COPY_BSS(0x00982B78)
constinit unsigned NFS_COPY_NAME(renderFrameStamp) = {};
NFS_COPY_ALIAS(bss_00982B78, renderFrameStamp, 0x00);

NFS_COPY_BSS(0x00915F84)
constinit unsigned NFS_COPY_NAME(frameArenaCursor) = {};
NFS_COPY_ALIAS(bss_00915F84, frameArenaCursor, 0x00);

NFS_COPY_BSS(0x00915F88)
constinit FrameArenaLimitStorage NFS_COPY_NAME(frameArenaLimit) = {};
NFS_COPY_ALIAS(bss_00915F88, frameArenaLimit, 0x00);

NFS_COPY_BSS(0x00915F94)
constinit unsigned NFS_COPY_NAME(frameArenaOverflowFlag) = {};
NFS_COPY_ALIAS(bss_00915F94, frameArenaOverflowFlag, 0x00);

NFS_COPY_BSS(0x00915F98)
constinit unsigned NFS_COPY_NAME(frameArenaOverflowBytes) = {};
NFS_COPY_ALIAS(bss_00915F98, frameArenaOverflowBytes, 0x00);

NFS_COPY_BSS(0x00916058)
constinit KeyedRenderRecord* volatile NFS_COPY_NAME(keyedRenderRecordsFirst) = {};
NFS_COPY_ALIAS(bss_00916058, keyedRenderRecordsFirst, 0x00);

NFS_COPY_BSS(0x0091605C)
constinit int volatile NFS_COPY_NAME(keyedRenderRecordsCount) = {};
NFS_COPY_ALIAS(bss_0091605C, keyedRenderRecordsCount, 0x00);

NFS_COPY_BSS(0x00982B3C)
constinit volatile unsigned NFS_COPY_NAME(requestedCameraMode) = {};
NFS_COPY_ALIAS(bss_00982B3C, requestedCameraMode, 0x00);

NFS_COPY_BSS(0x0093CC60)
constinit void* NFS_COPY_NAME(transformedVertexDeclaration) = {};
NFS_COPY_ALIAS(bss_0093CC60, transformedVertexDeclaration, 0);

NFS_COPY_BSS(0x00915110)
constinit std::uint32_t NFS_COPY_NAME(secondDisplayCounterSnapshot) = {};
NFS_COPY_ALIAS(bss_00915110, secondDisplayCounterSnapshot, 0);

NFS_COPY_BSS(0x0091606C)
constinit EmitterCinematicState NFS_COPY_NAME(emitterCinematicState) = {};
NFS_COPY_ALIAS(bss_0091606C, emitterCinematicState, 0);

NFS_COPY_BSS(0x00982AF0)
constinit VisualTreatment* NFS_COPY_NAME(visualTreatmentPublication) = {};
NFS_COPY_ALIAS(bss_00982AF0, visualTreatmentPublication, 0);

}  // namespace nfs::render

namespace nfs::copy {

NFS_COPY_BSS(0x00915114)
Bss_00915114 NFS_COPY_NAME(bss_00915114) = {};

NFS_COPY_BSS(0x00915120)
uint32_t NFS_COPY_NAME(bss_00915120) = {};

NFS_COPY_BSS(0x00915124)
uint32_t NFS_COPY_NAME(bss_00915124) = {};

NFS_COPY_BSS(0x00915128)
NfsPtr NFS_COPY_NAME(bss_00915128) = {};

NFS_COPY_BSS(0x0091512C)
NfsPtr NFS_COPY_NAME(bss_0091512C) = {};

NFS_COPY_BSS(0x00915998)
uint32_t NFS_COPY_NAME(bss_00915998) = {};

NFS_COPY_BSS(0x0091599C)
float NFS_COPY_NAME(bss_0091599C) = {};

NFS_COPY_BSS(0x009159A0)
Bss_009159A0 NFS_COPY_NAME(bss_009159A0) = {};

NFS_COPY_BSS(0x00915A30)
Bss_00915A30 NFS_COPY_NAME(bss_00915A30) = {};

NFS_COPY_BSS(0x00915F74)
NfsPtr NFS_COPY_NAME(bss_00915F74) = {};

NFS_COPY_BSS(0x00915F7C)
uint32_t NFS_COPY_NAME(bss_00915F7C) = {};

NFS_COPY_BSS(0x00915F80)
uint32_t NFS_COPY_NAME(bss_00915F80) = {};

NFS_COPY_BSS(0x00915F90)
uint32_t NFS_COPY_NAME(bss_00915F90) = {};

NFS_COPY_BSS(0x00915F9C)
uint32_t NFS_COPY_NAME(bss_00915F9C) = {};

NFS_COPY_BSS(0x00915FA0)
uint32_t NFS_COPY_NAME(bss_00915FA0) = {};

NFS_COPY_BSS(0x00915FA4)
uint32_t NFS_COPY_NAME(bss_00915FA4) = {};

NFS_COPY_BSS(0x00915FA8)
uint32_t NFS_COPY_NAME(bss_00915FA8) = {};

NFS_COPY_BSS(0x00915FDC)
uint32_t NFS_COPY_NAME(bss_00915FDC) = {};

NFS_COPY_BSS(0x00915FE8)
Bss_00915FE8 NFS_COPY_NAME(bss_00915FE8) = {};

NFS_COPY_BSS(0x00916038)
Bss_00916038 NFS_COPY_NAME(bss_00916038) = {};

NFS_COPY_BSS(0x0091604C)
NfsPtr NFS_COPY_NAME(bss_0091604C) = {};

NFS_COPY_BSS(0x00916050)
uint32_t NFS_COPY_NAME(bss_00916050) = {};

NFS_COPY_BSS(0x00916060)
NfsPtr NFS_COPY_NAME(bss_00916060) = {};

NFS_COPY_BSS(0x00917574)
Bss_00917574 NFS_COPY_NAME(bss_00917574) = {};

NFS_COPY_BSS(0x0091757C)
Bss_0091757C NFS_COPY_NAME(bss_0091757C) = {};

NFS_COPY_BSS(0x0093D068)
Bss_0093D068 NFS_COPY_NAME(bss_0093D068) = {};

// The following word is outside the 0x130-byte device capability packet.
NFS_COPY_BSS(0x0093DA48)
uint32_t NFS_COPY_NAME(bss_0093DA48) = {};

NFS_COPY_BSS(0x0093DA4C)
Bss_0093DA4C NFS_COPY_NAME(bss_0093DA4C) = {};

NFS_COPY_BSS(0x0093DAA4)
uint32_t NFS_COPY_NAME(bss_0093DAA4) = {};

NFS_COPY_BSS(0x0093DAA8)
uint32_t NFS_COPY_NAME(bss_0093DAA8) = {};

NFS_COPY_BSS(0x0093DAAC)
uint32_t NFS_COPY_NAME(bss_0093DAAC) = {};

NFS_COPY_BSS(0x0093DAB0)
Bss_0093DAB0 NFS_COPY_NAME(bss_0093DAB0) = {};

NFS_COPY_BSS(0x0093E00C)
Bss_0093E00C NFS_COPY_NAME(bss_0093E00C) = {};

NFS_COPY_BSS(0x0093E7B8)
NfsPtr NFS_COPY_NAME(bss_0093E7B8) = {};

NFS_COPY_BSS(0x0093E7BC)
Bss_0093E7BC NFS_COPY_NAME(bss_0093E7BC) = {};

NFS_COPY_BSS(0x0093E86C)
Bss_0093E86C NFS_COPY_NAME(bss_0093E86C) = {};

NFS_COPY_BSS(0x009828C0)
Bss_009828C0 NFS_COPY_NAME(bss_009828C0) = {};

NFS_COPY_BSS(0x00982960)
NfsPtr NFS_COPY_NAME(bss_00982960) = {};

NFS_COPY_BSS(0x0098298C)
NfsPtr NFS_COPY_NAME(bss_0098298C) = {};

// The runtime catalogue points at +0x4c of this independent tail.
NFS_COPY_BSS(0x009829A0)
Bss_009829A0 NFS_COPY_NAME(bss_009829A0) = {};

NFS_COPY_BSS(0x00982A14)
NfsPtr NFS_COPY_NAME(bss_00982A14) = {};

NFS_COPY_BSS(0x00982A18)
Bss_00982A18 NFS_COPY_NAME(bss_00982A18) = {};

NFS_COPY_BSS(0x00982A20)
NfsPtr NFS_COPY_NAME(bss_00982A20) = {};

NFS_COPY_BSS(0x00982A7C)
NfsPtr NFS_COPY_NAME(bss_00982A7C) = {};

NFS_COPY_BSS(0x00982A80)
NfsPtr NFS_COPY_NAME(bss_00982A80) = {};

NFS_COPY_BSS(0x00982A84)
Bss_00982A84 NFS_COPY_NAME(bss_00982A84) = {};

NFS_COPY_BSS(0x00982A8C)
NfsPtr NFS_COPY_NAME(bss_00982A8C) = {};

NFS_COPY_BSS(0x00982AC0)
NfsPtr NFS_COPY_NAME(bss_00982AC0) = {};

NFS_COPY_BSS(0x00982AD4)
uint32_t NFS_COPY_NAME(bss_00982AD4) = {};

NFS_COPY_BSS(0x00982AD8)
uint32_t NFS_COPY_NAME(bss_00982AD8) = {};

NFS_COPY_BSS(0x00982ADC)
NfsPtr NFS_COPY_NAME(bss_00982ADC) = {};

NFS_COPY_BSS(0x00982AE0)
Bss_00982AE0 NFS_COPY_NAME(bss_00982AE0) = {};

NFS_COPY_BSS(0x00982AE8)
Bss_00982AE8 NFS_COPY_NAME(bss_00982AE8) = {};

NFS_COPY_BSS(0x00982AF4)
Bss_00982AF4 NFS_COPY_NAME(bss_00982AF4) = {};

NFS_COPY_BSS(0x00982B14)
uint32_t NFS_COPY_NAME(bss_00982B14) = {};

NFS_COPY_BSS(0x00982B18)
Bss_00982B18 NFS_COPY_NAME(bss_00982B18) = {};

NFS_COPY_BSS(0x00982B24)
Group_00982B24 NFS_COPY_NAME(group_00982B24) = {};
NFS_COPY_ALIAS(bss_00982B24, group_00982B24, 0);
NFS_COPY_ALIAS(bss_00982B25, group_00982B24, 1);
NFS_COPY_ALIAS(bss_00982B26, group_00982B24, 2);
NFS_COPY_ALIAS(bss_00982B27, group_00982B24, 3);
NFS_COPY_ALIAS(bss_00982B29, group_00982B24, 5);
NFS_COPY_ALIAS(bss_00982B2A, group_00982B24, 6);

NFS_COPY_BSS(0x00982B2C)
uint32_t NFS_COPY_NAME(bss_00982B2C) = {};

NFS_COPY_BSS(0x00982B30)
Bss_00982B30 NFS_COPY_NAME(bss_00982B30) = {};

NFS_COPY_BSS(0x00982B34)
uint32_t NFS_COPY_NAME(bss_00982B34) = {};

NFS_COPY_BSS(0x00982B38)
uint32_t NFS_COPY_NAME(bss_00982B38) = {};

NFS_COPY_BSS(0x00982B40)
uint32_t NFS_COPY_NAME(bss_00982B40) = {};

NFS_COPY_BSS(0x00982B44)
uint32_t NFS_COPY_NAME(bss_00982B44) = {};

NFS_COPY_BSS(0x00982B48)
NfsPtr NFS_COPY_NAME(bss_00982B48) = {};

NFS_COPY_BSS(0x00982B4C)
NfsPtr NFS_COPY_NAME(bss_00982B4C) = {};

NFS_COPY_BSS(0x00982B50)
NfsPtr NFS_COPY_NAME(bss_00982B50) = {};

NFS_COPY_BSS(0x00982B54)
Bss_00982B54 NFS_COPY_NAME(bss_00982B54) = {};

NFS_COPY_BSS(0x00982B7C)
uint32_t NFS_COPY_NAME(bss_00982B7C) = {};

NFS_COPY_BSS(0x00982B80)
Bss_00982B80 NFS_COPY_NAME(bss_00982B80) = {};

NFS_COPY_BSS(0x00982B8C)
Bss_00982B8C NFS_COPY_NAME(bss_00982B8C) = {};

NFS_COPY_BSS(0x00982B90)
uint32_t NFS_COPY_NAME(bss_00982B90) = {};

NFS_COPY_BSS(0x00982B94)
uint32_t NFS_COPY_NAME(bss_00982B94) = {};

NFS_COPY_BSS(0x00982B98)
uint32_t NFS_COPY_NAME(bss_00982B98) = {};

NFS_COPY_BSS(0x00982BA4)
uint32_t NFS_COPY_NAME(bss_00982BA4) = {};

NFS_COPY_BSS(0x00982BA8)
float NFS_COPY_NAME(bss_00982BA8) = {};

NFS_COPY_BSS(0x00982BB0)
uint32_t NFS_COPY_NAME(bss_00982BB0) = {};

NFS_COPY_BSS(0x00982BB4)
uint32_t NFS_COPY_NAME(bss_00982BB4) = {};

NFS_COPY_BSS(0x00982BB8)
uint32_t NFS_COPY_NAME(bss_00982BB8) = {};

NFS_COPY_BSS(0x00982BBC)
uint32_t NFS_COPY_NAME(bss_00982BBC) = {};

NFS_COPY_BSS(0x00982BC0)
uint32_t NFS_COPY_NAME(bss_00982BC0) = {};

NFS_COPY_BSS(0x00982BC4)
uint32_t NFS_COPY_NAME(bss_00982BC4) = {};

NFS_COPY_BSS(0x00982BC8)
NfsPtr NFS_COPY_NAME(bss_00982BC8) = {};

NFS_COPY_BSS(0x00982BCC)
Bss_00982BCC NFS_COPY_NAME(bss_00982BCC) = {};

NFS_COPY_BSS(0x00982BD4)
Bss_00982BD4 NFS_COPY_NAME(bss_00982BD4) = {};

NFS_COPY_BSS(0x00982BFC)
uint32_t NFS_COPY_NAME(bss_00982BFC) = {};

NFS_COPY_BSS(0x00982C04)
uint32_t NFS_COPY_NAME(bss_00982C04) = {};

NFS_COPY_BSS(0x00982C34)
uint32_t NFS_COPY_NAME(bss_00982C34) = {};

NFS_COPY_BSS(0x00982C3C)
uint32_t NFS_COPY_NAME(bss_00982C3C) = {};

NFS_COPY_BSS(0x00982C44)
uint32_t NFS_COPY_NAME(bss_00982C44) = {};

NFS_COPY_BSS(0x00982C58)
float NFS_COPY_NAME(bss_00982C58) = {};

NFS_COPY_BSS(0x00982C5C)
float NFS_COPY_NAME(bss_00982C5C) = {};

NFS_COPY_BSS(0x00982C60)
uint32_t NFS_COPY_NAME(bss_00982C60) = {};

NFS_COPY_BSS(0x00982C64)
NfsPtr NFS_COPY_NAME(bss_00982C64) = {};

NFS_COPY_BSS(0x00982C68)
NfsPtr NFS_COPY_NAME(bss_00982C68) = {};

NFS_COPY_BSS(0x00982C6C)
float NFS_COPY_NAME(bss_00982C6C) = {};

NFS_COPY_BSS(0x00982C7C)
Bss_00982C7C NFS_COPY_NAME(bss_00982C7C) = {};

NFS_COPY_BSS(0x00982C84)
NfsPtr NFS_COPY_NAME(bss_00982C84) = {};

NFS_COPY_BSS(0x00982C88)
Bss_00982C88 NFS_COPY_NAME(bss_00982C88) = {};

NFS_COPY_BSS(0x00982C90)
Bss_00982C90 NFS_COPY_NAME(bss_00982C90) = {};

NFS_COPY_BSS(0x00982CE4)
Bss_00982CE4 NFS_COPY_NAME(bss_00982CE4) = {};

NFS_COPY_BSS(0x00982CFC)
uint32_t NFS_COPY_NAME(bss_00982CFC) = {};

NFS_COPY_BSS(0x00982D04)
uint32_t NFS_COPY_NAME(bss_00982D04) = {};

NFS_COPY_BSS(0x00982D08)
uint32_t NFS_COPY_NAME(bss_00982D08) = {};

NFS_COPY_BSS(0x00982D0C)
Bss_00982D0C NFS_COPY_NAME(bss_00982D0C) = {};

NFS_COPY_BSS(0x00982D1C)
NfsPtr NFS_COPY_NAME(bss_00982D1C) = {};

NFS_COPY_BSS(0x00982D40)
Bss_00982D40 NFS_COPY_NAME(bss_00982D40) = {};

NFS_COPY_BSS(0x00986F50)
Bss_00986F50 NFS_COPY_NAME(bss_00986F50) = {};

// Only the startup word and its four trailing bytes remain here.
NFS_COPY_BSS(0x00986F68)
Bss_00986F68 NFS_COPY_NAME(bss_00986F68) = {};

NFS_COPY_BSS(0x009877E8)
Bss_009877E8 NFS_COPY_NAME(bss_009877E8) = {};

NFS_COPY_BSS(0x009877F0)
Bss_009877F0 NFS_COPY_NAME(bss_009877F0) = {};

NFS_COPY_BSS(0x00988000)
float NFS_COPY_NAME(bss_00988000) = {};

NFS_COPY_BSS(0x00988004)
float NFS_COPY_NAME(bss_00988004) = {};

NFS_COPY_BSS(0x00988008)
Bss_00988008 NFS_COPY_NAME(bss_00988008) = {};

NFS_COPY_BSS(0x00988050)
Bss_00988050 NFS_COPY_NAME(bss_00988050) = {};

NFS_COPY_BSS(0x009880E0)
Bss_009880E0 NFS_COPY_NAME(bss_009880E0) = {};

NFS_COPY_BSS(0x00988540)
Bss_00988540 NFS_COPY_NAME(bss_00988540) = {};

NFS_COPY_BSS(0x00988548)
float NFS_COPY_NAME(bss_00988548) = {};

NFS_COPY_BSS(0x0098854C)
uint32_t NFS_COPY_NAME(bss_0098854C) = {};

NFS_COPY_BSS(0x00988550)
uint32_t NFS_COPY_NAME(bss_00988550) = {};

NFS_COPY_BSS(0x00988554)
uint32_t NFS_COPY_NAME(bss_00988554) = {};

NFS_COPY_BSS(0x00988558)
uint32_t NFS_COPY_NAME(bss_00988558) = {};

NFS_COPY_BSS(0x0098855C)
float NFS_COPY_NAME(bss_0098855C) = {};

NFS_COPY_BSS(0x00988560)
Bss_00988560 NFS_COPY_NAME(bss_00988560) = {};

NFS_COPY_BSS(0x0098856C)
uint32_t NFS_COPY_NAME(bss_0098856C) = {};

NFS_COPY_BSS(0x00988570)
Bss_00988570 NFS_COPY_NAME(bss_00988570) = {};

NFS_COPY_BSS(0x009885B8)
uint32_t NFS_COPY_NAME(bss_009885B8) = {};

NFS_COPY_BSS(0x009885BC)
float NFS_COPY_NAME(bss_009885BC) = {};

NFS_COPY_BSS(0x009885C0)
float NFS_COPY_NAME(bss_009885C0) = {};

NFS_COPY_BSS(0x009885C4)
uint32_t NFS_COPY_NAME(bss_009885C4) = {};

NFS_COPY_BSS(0x009A3A34)
uint32_t NFS_COPY_NAME(bss_009A3A34) = {};

NFS_COPY_BSS(0x009AE364)
Bss_009AE364 NFS_COPY_NAME(bss_009AE364) = {};

NFS_COPY_BSS(0x009AE498)
Bss_009AE498 NFS_COPY_NAME(bss_009AE498) = {};

NFS_COPY_BSS(0x009B0AC0)
Bss_009B0AC0 NFS_COPY_NAME(bss_009B0AC0) = {};

NFS_COPY_BSS(0x009B27D0)
float NFS_COPY_NAME(bss_009B27D0) = {};

NFS_COPY_BSS(0x009B27D4)
float NFS_COPY_NAME(bss_009B27D4) = {};

NFS_COPY_BSS(0x009B3780)
uint32_t NFS_COPY_NAME(bss_009B3780) = {};

NFS_COPY_BSS(0x0093DBEC)
constinit uint32_t NFS_COPY_NAME(bss_0093DBEC) = {};

NFS_COPY_BSS(0x00982900)
constinit NfsPtr NFS_COPY_NAME(bss_00982900) = {};

NFS_COPY_BSS(0x009829FC)
constinit uint32_t NFS_COPY_NAME(bss_009829FC) = {};

NFS_COPY_BSS(0x00982A24)
constinit NfsPtr NFS_COPY_NAME(bss_00982A24) = {};

NFS_COPY_BSS(0x00982A28)
constinit NfsPtr NFS_COPY_NAME(bss_00982A28) = {};

NFS_COPY_BSS(0x00982A2C)
constinit NfsPtr NFS_COPY_NAME(bss_00982A2C) = {};

static_assert(sizeof(Bss_00982AC4) == 0x8);
NFS_COPY_BSS(0x00982AC4)
constinit Bss_00982AC4 NFS_COPY_NAME(bss_00982AC4) = {};

NFS_COPY_BSS(0x00982ACC)
constinit NfsPtr NFS_COPY_NAME(bss_00982ACC) = {};

NFS_COPY_BSS(0x00982AD0)
constinit uint32_t NFS_COPY_NAME(bss_00982AD0) = {};

NFS_COPY_BSS(0x00982B9C)
constinit uint32_t NFS_COPY_NAME(bss_00982B9C) = {};

NFS_COPY_BSS(0x00982BA0)
constinit uint32_t NFS_COPY_NAME(bss_00982BA0) = {};

NFS_COPY_BSS(0x00982BD8)
constinit NfsPtr NFS_COPY_NAME(bss_00982BD8) = {};

static_assert(sizeof(Bss_00982BDC) == 0x8);
NFS_COPY_BSS(0x00982BDC)
constinit Bss_00982BDC NFS_COPY_NAME(bss_00982BDC) = {};

NFS_COPY_BSS(0x00982BE4)
constinit int32_t NFS_COPY_NAME(bss_00982BE4) = {};

NFS_COPY_BSS(0x00982BE8)
constinit int32_t NFS_COPY_NAME(bss_00982BE8) = {};

NFS_COPY_BSS(0x00982BF0)
constinit uint32_t NFS_COPY_NAME(bss_00982BF0) = {};

NFS_COPY_BSS(0x00982BF4)
constinit uint32_t NFS_COPY_NAME(bss_00982BF4) = {};

NFS_COPY_BSS(0x00982C00)
constinit int32_t NFS_COPY_NAME(bss_00982C00) = {};

static_assert(sizeof(Bss_00982C08) == 0xc);
NFS_COPY_BSS(0x00982C08)
constinit Bss_00982C08 NFS_COPY_NAME(bss_00982C08) = {};

NFS_COPY_BSS(0x00982C14)
constinit uint32_t NFS_COPY_NAME(bss_00982C14) = {};

static_assert(sizeof(Bss_00982C40) == 0x4);
NFS_COPY_BSS(0x00982C40)
constinit Bss_00982C40 NFS_COPY_NAME(bss_00982C40) = {};

NFS_COPY_BSS(0x00982C74)
constinit float NFS_COPY_NAME(bss_00982C74) = {};

NFS_COPY_BSS(0x00982C78)
constinit int32_t NFS_COPY_NAME(bss_00982C78) = {};

NFS_COPY_BSS(0x00982C80)
constinit NfsPtr NFS_COPY_NAME(bss_00982C80) = {};

NFS_COPY_BSS(0x00982D10)
constinit NfsPtr NFS_COPY_NAME(bss_00982D10) = {};

static_assert(sizeof(Bss_009877CC) == 0x1c);
NFS_COPY_BSS(0x009877CC)
constinit Bss_009877CC NFS_COPY_NAME(bss_009877CC) = {};

static_assert(sizeof(Bss_00987FC0) == 0x40);
NFS_COPY_BSS(0x00987FC0)
constinit Bss_00987FC0 NFS_COPY_NAME(bss_00987FC0) = {};

}  // namespace nfs::copy
