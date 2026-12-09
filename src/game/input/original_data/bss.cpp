// Zero-filled .data: input.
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
#include "game/input/original_data/objects.h"
#include "game/input/bindings/action_binding_storage.h"
#include "game/input/bindings/pad_registrations.h"
#include "game/input/devices/device_binding.h"
#include "game/input/devices/device_classification.h"
#include "game/input/devices/device_factory.h"
#include "game/input/devices/device_runtime_slots.h"
#include "game/input/replay/replay_runtime_slots.h"

namespace nfs::message {

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
NFS_COPY_BSS(0x0092043C)
constinit DeviceFactory NFS_COPY_NAME(gameDeviceFactory){};
NFS_COPY_ALIAS(bss_0092043C, gameDeviceFactory, 0);
NFS_COPY_ALIAS(bss_00920440, gameDeviceFactory, 4);
NFS_COPY_ALIAS(bss_00920444, gameDeviceFactory, 8);
#endif

}  // namespace nfs::message

namespace nfs::input {

NFS_COPY_BSS(0x0091F1D8)
constinit DeviceRegistrationPrefix* NFS_COPY_NAME(keyboardRegistration) = {};
NFS_COPY_ALIAS(bss_0091F1D8, keyboardRegistration, 0);

NFS_COPY_BSS(0x009203B4)
constinit DeviceManager* NFS_COPY_NAME(actionDispatcherSlot) = {};
NFS_COPY_ALIAS(bss_009203B4, actionDispatcherSlot, 0);

NFS_COPY_BSS(0x009203C4)
constinit SteeringDevice* NFS_COPY_NAME(steeringDeviceSlot) = {};
NFS_COPY_ALIAS(bss_009203C4, steeringDeviceSlot, 0);

NFS_COPY_BSS(0x0091F1E0)
constinit KindTwoDeviceRegistration NFS_COPY_NAME(kindTwoDeviceRegistration) = {};
NFS_COPY_ALIAS(bss_0091F1E0, kindTwoDeviceRegistration, 0);

NFS_COPY_BSS(0x00982D14)
constinit void* NFS_COPY_NAME(directInputDriver) = {};
NFS_COPY_ALIAS(bss_00982D14, directInputDriver, 0);

NFS_COPY_BSS(0x0091F150)
PadRegistrations NFS_COPY_NAME(padRegistrations) = {};
NFS_COPY_ALIAS(bss_0091F150, padRegistrations, 0x00);
NFS_COPY_ALIAS(bss_0091F154, padRegistrations, 0x04);
NFS_COPY_ALIAS(bss_0091F158, padRegistrations, 0x08);
NFS_COPY_ALIAS(bss_0091F15C, padRegistrations, 0x0c);
NFS_COPY_ALIAS(bss_0091F160, padRegistrations, 0x10);
NFS_COPY_ALIAS(bss_0091F164, padRegistrations, 0x14);
NFS_COPY_ALIAS(bss_0091F168, padRegistrations, 0x18);
NFS_COPY_ALIAS(bss_0091F16C, padRegistrations, 0x1c);
}  // namespace nfs::input

namespace nfs::copy {

NFS_COPY_BSS(0x0091F148)
uint32_t NFS_COPY_NAME(bss_0091F148) = {};

NFS_COPY_BSS(0x0091F14C)
Group_0091F14C NFS_COPY_NAME(group_0091F14C) = {};
NFS_COPY_ALIAS(bss_0091F14C, group_0091F14C, 0);
NFS_COPY_ALIAS(bss_0091F14D, group_0091F14C, 1);
NFS_COPY_ALIAS(bss_0091F14E, group_0091F14C, 2);

NFS_COPY_BSS(0x0091F1D4)
Group_0091F1D4 NFS_COPY_NAME(group_0091F1D4) = {};
NFS_COPY_ALIAS(bss_0091F1D4, group_0091F1D4, 0);
NFS_COPY_ALIAS(bss_0091F1D5, group_0091F1D4, 1);
NFS_COPY_ALIAS(bss_0091F1D6, group_0091F1D4, 2);

NFS_COPY_BSS(0x0091F1DC)
Group_0091F1DC NFS_COPY_NAME(group_0091F1DC) = {};
NFS_COPY_ALIAS(bss_0091F1DC, group_0091F1DC, 0);
NFS_COPY_ALIAS(bss_0091F1DD, group_0091F1DC, 1);
NFS_COPY_ALIAS(bss_0091F1DE, group_0091F1DC, 2);

NFS_COPY_BSS(0x009203C0)
uint32_t NFS_COPY_NAME(bss_009203C0) = {};

NFS_COPY_BSS(0x00920464)
NfsPtr NFS_COPY_NAME(bss_00920464) = {};

NFS_COPY_BSS(0x009258C8)
uint32_t NFS_COPY_NAME(bss_009258C8) = {};

NFS_COPY_BSS(0x00926014)
uint32_t NFS_COPY_NAME(bss_00926014) = {};

NFS_COPY_BSS(0x0093CC34)
[[maybe_unused]] static const uint8_t forceAxisCountAlignment[4]{};

NFS_COPY_BSS(0x0093CC58)
uint32_t NFS_COPY_NAME(bss_0093CC58) = {};

NFS_COPY_BSS(0x0093D904)
uint32_t NFS_COPY_NAME(bss_0093D904) = {};

NFS_COPY_BSS(0x00982904)
[[maybe_unused]] static const uint8_t joystickClassAlignment[12]{};

}  // namespace nfs::copy

namespace nfs::input {

NFS_COPY_BSS(0x0091F1E8)
CaptureSnapshot NFS_COPY_NAME(captureSnapshot) = {};
NFS_COPY_ALIAS(bss_0091F1E8, captureSnapshot, 0x000);
NFS_COPY_ALIAS(bss_0091F1EC, captureSnapshot, 0x004);
NFS_COPY_ALIAS(bss_0091F1F0, captureSnapshot, 0x008);
NFS_COPY_ALIAS(bss_0091F3F4, captureSnapshot, 0x20c);
NFS_COPY_ALIAS(bss_0091F3F8, captureSnapshot, 0x210);
NFS_COPY_ALIAS(bss_0091F3FC, captureSnapshot, 0x214);

NFS_COPY_BSS(0x0091F418)
ActionBindingStorage NFS_COPY_NAME(actionBindingStorage) = {};
NFS_COPY_ALIAS(bss_0091F418, actionBindingStorage, 0x000);
NFS_COPY_ALIAS(bss_0091F41C, actionBindingStorage, 0x004);
NFS_COPY_ALIAS(bss_0091F420, actionBindingStorage, 0x008);
NFS_COPY_ALIAS(bss_0091F424, actionBindingStorage, 0x00c);
NFS_COPY_ALIAS(bss_0091F428, actionBindingStorage, 0x010);
NFS_COPY_ALIAS(bss_0091F42C, actionBindingStorage, 0x014);
NFS_COPY_ALIAS(bss_0091F430, actionBindingStorage, 0x018);
NFS_COPY_ALIAS(bss_00920389, actionBindingStorage, 0xf71);
NFS_COPY_ALIAS(bss_0092038A, actionBindingStorage, 0xf72);

}  // namespace nfs::input

namespace nfs::input::device_classification {

NFS_COPY_BSS(0x0093CC5C)
constinit unsigned NFS_COPY_NAME(secondaryDrivingDevice) = {};
NFS_COPY_ALIAS(bss_0093CC5C, secondaryDrivingDevice, 0);

NFS_COPY_BSS(0x0093D908)
constinit unsigned NFS_COPY_NAME(secondaryGamepad) = {};
NFS_COPY_ALIAS(bss_0093D908, secondaryGamepad, 0);

}  // namespace nfs::input::device_classification

namespace nfs::replay {

NFS_COPY_BSS(0x009258D4)
constinit unsigned NFS_COPY_NAME(replayPlaybackState) = {};
NFS_COPY_ALIAS(bss_009258D4, replayPlaybackState, 0);

NFS_COPY_BSS(0x009258D8)
constinit unsigned NFS_COPY_NAME(replayCaptureState) = {};
NFS_COPY_ALIAS(bss_009258D8, replayCaptureState, 0);

NFS_COPY_BSS(0x009258DC)
constinit JoylogBuffer* NFS_COPY_NAME(replayPlaybackBuffer) = {};
NFS_COPY_ALIAS(bss_009258DC, replayPlaybackBuffer, 0);

NFS_COPY_BSS(0x009258E0)
constinit JoylogBuffer* NFS_COPY_NAME(replayCaptureBuffer) = {};
NFS_COPY_ALIAS(bss_009258E0, replayCaptureBuffer, 0);

NFS_COPY_BSS(0x009258E4)
constinit int NFS_COPY_NAME(replayPrintEnd) = {};
NFS_COPY_ALIAS(bss_009258E4, replayPrintEnd, 0);

NFS_COPY_BSS(0x009258EC)
constinit ReplayPrintStorage NFS_COPY_NAME(replayPrintStorage) = {};
NFS_COPY_ALIAS(bss_009258EC, replayPrintStorage, 0);

}  // namespace nfs::replay
