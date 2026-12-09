// Zero-filled .data: camera.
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
#include "game/camera/original_data/camera_mover_slots.h"
#include "game/camera/original_data/objects.h"
#include "game/camera/controllers/camera_director_action_registry.h"
#include "game/camera/controllers/camera_director_name_record.h"
#include "game/camera/controllers/camera_frame_state.h"
#include "game/camera/controllers/camera_registry_storage.h"
#include "game/camera/movers/input_driven_camera_mover.h"

namespace nfs::camera {

NFS_COPY_BSS(0x00911024)
constinit unsigned NFS_COPY_NAME(nisStreamingCameraGate) = {};
NFS_COPY_ALIAS(bss_00911024, nisStreamingCameraGate, 0);

NFS_COPY_BSS(0x0091102C)
constinit CameraServerLookupState NFS_COPY_NAME(cameraServerLookupState) = {};
NFS_COPY_ALIAS(bss_0091102C, cameraServerLookupState, 0);

NFS_COPY_BSS(0x00911050)
constinit CameraMembershipList* NFS_COPY_NAME(cameraMembershipList) = {};
NFS_COPY_ALIAS(bss_00911050, cameraMembershipList, 0);

NFS_COPY_BSS(0x00911054)
constinit DriveCameraState NFS_COPY_NAME(driveCameraState) = {};
NFS_COPY_ALIAS(bss_00911054, driveCameraState, 0);
NFS_COPY_ALIAS(bss_00911055, driveCameraState, 1);
NFS_COPY_ALIAS(bss_00911056, driveCameraState, 2);

NFS_COPY_BSS(0x009110A0)
constinit CameraTrackDisplayState NFS_COPY_NAME(cameraTrackDisplayState) = {};
NFS_COPY_ALIAS(bss_009110A0, cameraTrackDisplayState, 0);
NFS_COPY_ALIAS(bss_009110A1, cameraTrackDisplayState, 1);

NFS_COPY_BSS(0x009112FC)
constinit CameraDirectorRegistryStorage NFS_COPY_NAME(cameraDirectorRegistry) = {};
NFS_COPY_ALIAS(bss_009112FC, cameraDirectorRegistry, 0);

NFS_COPY_BSS(0x00911098)
constinit unsigned NFS_COPY_NAME(primaryCameraSpeedModifier) = {};
NFS_COPY_ALIAS(bss_00911098, primaryCameraSpeedModifier, 0);

NFS_COPY_BSS(0x0091109C)
constinit unsigned NFS_COPY_NAME(secondaryCameraSpeedModifier) = {};
NFS_COPY_ALIAS(bss_0091109C, secondaryCameraSpeedModifier, 0);

NFS_COPY_BSS(0x00911110)
constinit DirectorActionRegistration NFS_COPY_NAME(driveActionRegistration) = {};
NFS_COPY_ALIAS(bss_00911110, driveActionRegistration, 0x00);
NFS_COPY_ALIAS(bss_00911114, driveActionRegistration, 0x04);
NFS_COPY_ALIAS(bss_00911118, driveActionRegistration, 0x08);

NFS_COPY_BSS(0x0091111C)
constinit DirectorActionRegistration NFS_COPY_NAME(debugWatchCarActionRegistration) = {};
NFS_COPY_ALIAS(bss_0091111C, debugWatchCarActionRegistration, 0x00);
NFS_COPY_ALIAS(bss_00911120, debugWatchCarActionRegistration, 0x04);
NFS_COPY_ALIAS(bss_00911124, debugWatchCarActionRegistration, 0x08);

NFS_COPY_BSS(0x0091113C)
constinit DirectorActionRegistration NFS_COPY_NAME(trackCarActionRegistration) = {};
NFS_COPY_ALIAS(bss_0091113C, trackCarActionRegistration, 0x00);
NFS_COPY_ALIAS(bss_00911140, trackCarActionRegistration, 0x04);
NFS_COPY_ALIAS(bss_00911144, trackCarActionRegistration, 0x08);

NFS_COPY_BSS(0x00911148)
constinit DirectorActionRegistration NFS_COPY_NAME(trackCopActionRegistration) = {};
NFS_COPY_ALIAS(bss_00911148, trackCopActionRegistration, 0x00);
NFS_COPY_ALIAS(bss_0091114C, trackCopActionRegistration, 0x04);
NFS_COPY_ALIAS(bss_00911150, trackCopActionRegistration, 0x08);

NFS_COPY_BSS(0x00911154)
constinit DirectorActionRegistration NFS_COPY_NAME(iceActionRegistration) = {};
NFS_COPY_ALIAS(bss_00911154, iceActionRegistration, 0x00);
NFS_COPY_ALIAS(bss_00911158, iceActionRegistration, 0x04);
NFS_COPY_ALIAS(bss_0091115C, iceActionRegistration, 0x08);

NFS_COPY_BSS(0x00911164)
constinit DirectorActionRegistration NFS_COPY_NAME(showcaseActionRegistration) = {};
NFS_COPY_ALIAS(bss_00911164, showcaseActionRegistration, 0x00);
NFS_COPY_ALIAS(bss_00911168, showcaseActionRegistration, 0x04);
NFS_COPY_ALIAS(bss_0091116C, showcaseActionRegistration, 0x08);

NFS_COPY_BSS(0x00911170)
constinit DirectorActionRegistration NFS_COPY_NAME(debugActionRegistration) = {};
NFS_COPY_ALIAS(bss_00911170, debugActionRegistration, 0x00);
NFS_COPY_ALIAS(bss_00911174, debugActionRegistration, 0x04);
NFS_COPY_ALIAS(bss_00911178, debugActionRegistration, 0x08);

NFS_COPY_BSS(0x00911238)
constinit DirectorActionNameStorage<1> NFS_COPY_NAME(showcaseActionNameStorage) = {};
NFS_COPY_ALIAS(bss_00911238, showcaseActionNameStorage, 0x00);
NFS_COPY_ALIAS(bss_0091123C, showcaseActionNameStorage, 0x04);
NFS_COPY_ALIAS(bss_00911240, showcaseActionNameStorage, 0x08);
NFS_COPY_ALIAS(bss_00911244, showcaseActionNameStorage, 0x0c);
NFS_COPY_ALIAS(bss_00911248, showcaseActionNameStorage, 0x10);

NFS_COPY_BSS(0x00911250)
constinit DirectorActionNameStorage<3> NFS_COPY_NAME(iceActionNameStorage) = {};
NFS_COPY_ALIAS(bss_00911250, iceActionNameStorage, 0x00);
NFS_COPY_ALIAS(bss_00911254, iceActionNameStorage, 0x04);
NFS_COPY_ALIAS(bss_00911258, iceActionNameStorage, 0x08);
NFS_COPY_ALIAS(bss_0091125C, iceActionNameStorage, 0x0c);
NFS_COPY_ALIAS(bss_00911260, iceActionNameStorage, 0x10);

NFS_COPY_BSS(0x00911288)
constinit DirectorActionNameStorage<1> NFS_COPY_NAME(driveActionNameStorage) = {};
NFS_COPY_ALIAS(bss_00911288, driveActionNameStorage, 0x00);
NFS_COPY_ALIAS(bss_0091128C, driveActionNameStorage, 0x04);
NFS_COPY_ALIAS(bss_00911290, driveActionNameStorage, 0x08);
NFS_COPY_ALIAS(bss_00911294, driveActionNameStorage, 0x0c);
NFS_COPY_ALIAS(bss_00911298, driveActionNameStorage, 0x10);

NFS_COPY_BSS(0x009112A0)
constinit DirectorActionNameStorage<1> NFS_COPY_NAME(trackCarActionNameStorage) = {};
NFS_COPY_ALIAS(bss_009112A0, trackCarActionNameStorage, 0x00);
NFS_COPY_ALIAS(bss_009112A4, trackCarActionNameStorage, 0x04);
NFS_COPY_ALIAS(bss_009112A8, trackCarActionNameStorage, 0x08);
NFS_COPY_ALIAS(bss_009112AC, trackCarActionNameStorage, 0x0c);
NFS_COPY_ALIAS(bss_009112B0, trackCarActionNameStorage, 0x10);

NFS_COPY_BSS(0x009112B8)
constinit DirectorActionNameStorage<1> NFS_COPY_NAME(trackCopActionNameStorage) = {};
NFS_COPY_ALIAS(bss_009112B8, trackCopActionNameStorage, 0x00);
NFS_COPY_ALIAS(bss_009112BC, trackCopActionNameStorage, 0x04);
NFS_COPY_ALIAS(bss_009112C0, trackCopActionNameStorage, 0x08);
NFS_COPY_ALIAS(bss_009112C4, trackCopActionNameStorage, 0x0c);
NFS_COPY_ALIAS(bss_009112C8, trackCopActionNameStorage, 0x10);

NFS_COPY_BSS(0x009112D0)
constinit DirectorActionNameStorage<1> NFS_COPY_NAME(debugActionNameStorage) = {};
NFS_COPY_ALIAS(bss_009112D0, debugActionNameStorage, 0x00);
NFS_COPY_ALIAS(bss_009112D4, debugActionNameStorage, 0x04);
NFS_COPY_ALIAS(bss_009112D8, debugActionNameStorage, 0x08);
NFS_COPY_ALIAS(bss_009112DC, debugActionNameStorage, 0x0c);
NFS_COPY_ALIAS(bss_009112E0, debugActionNameStorage, 0x10);

NFS_COPY_BSS(0x009112E8)
constinit DirectorActionNameRecord NFS_COPY_NAME(debugWatchCarActionNameStorage) = {};
NFS_COPY_ALIAS(bss_009112E8, debugWatchCarActionNameStorage, 0x00);
NFS_COPY_ALIAS(bss_009112EC, debugWatchCarActionNameStorage, 0x04);
NFS_COPY_ALIAS(bss_009112F0, debugWatchCarActionNameStorage, 0x08);
NFS_COPY_ALIAS(bss_009112F4, debugWatchCarActionNameStorage, 0x0c);
NFS_COPY_ALIAS(bss_009112F8, debugWatchCarActionNameStorage, 0x10);

} // namespace nfs::camera

namespace nfs::copy {

NFS_COPY_BSS(0x00911038)
Group_00911038 NFS_COPY_NAME(group_00911038) = {};
NFS_COPY_ALIAS(bss_00911038, group_00911038, 0);
NFS_COPY_ALIAS(bss_00911039, group_00911038, 1);
NFS_COPY_ALIAS(bss_0091103A, group_00911038, 2);

NFS_COPY_BSS(0x00911058)
uint32_t NFS_COPY_NAME(bss_00911058) = {};

NFS_COPY_BSS(0x0091105C)
uint32_t NFS_COPY_NAME(bss_0091105C) = {};

NFS_COPY_BSS(0x00911060)
Group_00911060 NFS_COPY_NAME(group_00911060) = {};
NFS_COPY_ALIAS(bss_00911060, group_00911060, 0);
NFS_COPY_ALIAS(bss_00911092, group_00911060, 50);
NFS_COPY_ALIAS(bss_00911093, group_00911060, 51);

NFS_COPY_BSS(0x00911094)
Bss_00911094 NFS_COPY_NAME(bss_00911094) = {};

NFS_COPY_BSS(0x009110B0)
constinit RoadsideCameraEyeStorage NFS_COPY_NAME(roadsideCameraLastEye) = {};
NFS_COPY_ALIAS(bss_009110B0, roadsideCameraLastEye, 0);

NFS_COPY_BSS(0x009110C0)
float NFS_COPY_NAME(bss_009110C0) = {};

NFS_COPY_BSS(0x009110C4)
uint32_t NFS_COPY_NAME(bss_009110C4) = {};

NFS_COPY_BSS(0x009110C8)
Bss_009110C8 NFS_COPY_NAME(bss_009110C8) = {};

NFS_COPY_BSS(0x009110D0)
float NFS_COPY_NAME(bss_009110D0) = {};

NFS_COPY_BSS(0x009110D4)
uint32_t NFS_COPY_NAME(bss_009110D4) = {};

NFS_COPY_BSS(0x009110D8)
Bss_009110D8 NFS_COPY_NAME(bss_009110D8) = {};

NFS_COPY_BSS(0x009110E0)
float NFS_COPY_NAME(bss_009110E0) = {};

NFS_COPY_BSS(0x009110E4)
float NFS_COPY_NAME(bss_009110E4) = {};

NFS_COPY_BSS(0x009110E8)
Bss_009110E8 NFS_COPY_NAME(bss_009110E8) = {};

NFS_COPY_BSS(0x009110F0)
float NFS_COPY_NAME(bss_009110F0) = {};

NFS_COPY_BSS(0x009110F4)
float NFS_COPY_NAME(bss_009110F4) = {};

NFS_COPY_BSS(0x009110F8)
Bss_009110F8 NFS_COPY_NAME(bss_009110F8) = {};

NFS_COPY_BSS(0x0091112C)
uint32_t NFS_COPY_NAME(bss_0091112C) = {};

NFS_COPY_BSS(0x009111E0)
constinit float NFS_COPY_NAME(cubicCameraAccelerationThreshold) = {};
NFS_COPY_ALIAS(bss_009111E0, cubicCameraAccelerationThreshold, 0);

NFS_COPY_BSS(0x009111E4)
constinit uint32_t NFS_COPY_NAME(cubicCameraDefaultTurnWord) = {};
NFS_COPY_ALIAS(bss_009111E4, cubicCameraDefaultTurnWord, 0);

NFS_COPY_BSS(0x009111EC)
Bss_009111EC NFS_COPY_NAME(bss_009111EC) = {};

NFS_COPY_BSS(0x009111FC)
NfsPtr NFS_COPY_NAME(bss_009111FC) = {};

NFS_COPY_BSS(0x00911200)
Bss_00911200 NFS_COPY_NAME(bss_00911200) = {};

NFS_COPY_BSS(0x00911210)
uint32_t NFS_COPY_NAME(bss_00911210) = {};

NFS_COPY_BSS(0x009B0890)
constinit uint32_t NFS_COPY_NAME(cubicCameraDefaultBasisOverride) = {};
NFS_COPY_ALIAS(bss_009B0890, cubicCameraDefaultBasisOverride, 0);

}  // namespace nfs::copy
