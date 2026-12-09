// Zero-filled .data: sim.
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
#include "game/sim/interface_list_storage.h"
#include "game/sim/cinematic_storage.h"
#include "game/time/published_clock_ticks.h"
#include "game/sim/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/sim/object_lists.h"
#include "game/sim/bound_interface_registry.h"
#include "game/sim/clock_storage.h"
#include "game/sim/system_publication.h"

namespace nfs::sim {

NFS_COPY_BSS(0x009885C8)
constinit CinematicDirectorStorage NFS_COPY_NAME(cinematicDirectorStorage) = {};
NFS_COPY_ALIAS(bss_009885C8, cinematicDirectorStorage, 0);

NFS_COPY_BSS(0x009885D8)
constinit float NFS_COPY_NAME(cinematicClockSeconds) = {};
NFS_COPY_ALIAS(bss_009885D8, cinematicClockSeconds, 0);

}  // namespace nfs::sim

namespace nfs::sim::detail {

NFS_COPY_BSS(0x00934D90)
constinit VehicleObjectListStorage NFS_COPY_NAME(vehicleObjectLists) = {};
NFS_COPY_ALIAS(bss_00934D90, vehicleObjectLists, 0);

NFS_COPY_BSS(0x00988F20)
constinit ActivityObjectListStorage NFS_COPY_NAME(activityObjectLists) = {};
NFS_COPY_ALIAS(bss_00988F20, activityObjectLists, 0);

NFS_COPY_BSS(0x00989270)
constinit ModelObjectListStorage NFS_COPY_NAME(modelObjectLists) = {};
NFS_COPY_ALIAS(bss_00989270, modelObjectLists, 0);

}  // namespace nfs::sim::detail

namespace nfs::sim {
NFS_COPY_BSS(0x009203B0)
constinit Scheduler* NFS_COPY_NAME(publishedScheduler) = {};
NFS_COPY_ALIAS(bss_009203B0, publishedScheduler, 0);

NFS_COPY_BSS(0x0092596C)
constinit WorldStep NFS_COPY_NAME(worldStep) = {};
NFS_COPY_ALIAS(bss_0092596C, worldStep, 0x00);
NFS_COPY_ALIAS(bss_00925970, worldStep, 0x04);
NFS_COPY_ALIAS(bss_00925974, worldStep, 0x08);

NFS_COPY_BSS(0x0092FEB0)
constinit BoundInterfaceRegistryStorage NFS_COPY_NAME(boundInterfaceRegistryStorage) = {};
NFS_COPY_ALIAS(bss_0092FEB0, boundInterfaceRegistryStorage, 0);

NFS_COPY_BSS(0x009885D0)
constinit SimTask* volatile NFS_COPY_NAME(simTaskQueueHead) = {};
NFS_COPY_ALIAS(bss_009885D0, simTaskQueueHead, 0x00);

NFS_COPY_BSS(0x00988ED0)
constinit volatile unsigned NFS_COPY_NAME(simTaskQueueCount) = {};
NFS_COPY_ALIAS(bss_00988ED0, simTaskQueueCount, 0);

NFS_COPY_BSS(0x009885E0)
constinit SimSystem* NFS_COPY_NAME(publishedSimSystem) = {};
NFS_COPY_ALIAS(bss_009885E0, publishedSimSystem, 0x00);
}  // namespace nfs::sim

#include "game/sim/creation_factory_storage.h"

namespace nfs::sim {

static_assert(sizeof(CreationRegistry::Entry) == 0xc);

NFS_COPY_BSS(0x0092C530)
CreationRegistry::Entry NFS_COPY_NAME(pVehicleFactoryEntry) = {};
NFS_COPY_ALIAS(bss_0092C530, pVehicleFactoryEntry, 0);
NFS_COPY_ALIAS(bss_0092C534, pVehicleFactoryEntry, 4);
NFS_COPY_ALIAS(bss_0092C538, pVehicleFactoryEntry, 8);

NFS_COPY_BSS(0x0092C5AC)
CreationRegistry::Entry NFS_COPY_NAME(smackableFactoryEntry) = {};
NFS_COPY_ALIAS(bss_0092C5AC, smackableFactoryEntry, 0);
NFS_COPY_ALIAS(bss_0092C5B0, smackableFactoryEntry, 4);
NFS_COPY_ALIAS(bss_0092C5B4, smackableFactoryEntry, 8);

NFS_COPY_BSS(0x0092C640)
ExplosionFactoryEntryStorage NFS_COPY_NAME(explosionFactoryEntry) = {};
NFS_COPY_ALIAS(bss_0092C640, explosionFactoryEntry, 0);
NFS_COPY_ALIAS(bss_0092C644, explosionFactoryEntry, 4);
NFS_COPY_ALIAS(bss_0092C648, explosionFactoryEntry, 8);

NFS_COPY_BSS(0x00988E20)
CreationRegistry::Entry NFS_COPY_NAME(onlineGameFactoryEntry) = {};
NFS_COPY_ALIAS(bss_00988E20, onlineGameFactoryEntry, 0);
NFS_COPY_ALIAS(bss_00988E24, onlineGameFactoryEntry, 4);
NFS_COPY_ALIAS(bss_00988E28, onlineGameFactoryEntry, 8);

NFS_COPY_BSS(0x00988E2C)
CreationRegistry::Entry NFS_COPY_NAME(careerGameFactoryEntry) = {};
NFS_COPY_ALIAS(bss_00988E2C, careerGameFactoryEntry, 0);
NFS_COPY_ALIAS(bss_00988E30, careerGameFactoryEntry, 4);
NFS_COPY_ALIAS(bss_00988E34, careerGameFactoryEntry, 8);

NFS_COPY_BSS(0x00988E44)
CreationRegistry::Entry NFS_COPY_NAME(quickGameFactoryEntry) = {};
NFS_COPY_ALIAS(bss_00988E44, quickGameFactoryEntry, 0);
NFS_COPY_ALIAS(bss_00988E48, quickGameFactoryEntry, 4);
NFS_COPY_ALIAS(bss_00988E4C, quickGameFactoryEntry, 8);

NFS_COPY_BSS(0x00988E50)
CreationRegistry::Entry NFS_COPY_NAME(nisActivityFactoryEntry) = {};
NFS_COPY_ALIAS(bss_00988E50, nisActivityFactoryEntry, 0);
NFS_COPY_ALIAS(bss_00988E54, nisActivityFactoryEntry, 4);
NFS_COPY_ALIAS(bss_00988E58, nisActivityFactoryEntry, 8);

NFS_COPY_BSS(0x00988E68)
CreationRegistry::Entry NFS_COPY_NAME(gameplayActivityFactoryEntry) = {};
NFS_COPY_ALIAS(bss_00988E68, gameplayActivityFactoryEntry, 0);
NFS_COPY_ALIAS(bss_00988E6C, gameplayActivityFactoryEntry, 4);
NFS_COPY_ALIAS(bss_00988E70, gameplayActivityFactoryEntry, 8);

NFS_COPY_BSS(0x009926E8)
CreationRegistry::Entry NFS_COPY_NAME(soundAIFactoryEntry) = {};
NFS_COPY_ALIAS(bss_009926E8, soundAIFactoryEntry, 0);
NFS_COPY_ALIAS(bss_009926EC, soundAIFactoryEntry, 4);
NFS_COPY_ALIAS(bss_009926F0, soundAIFactoryEntry, 8);

NFS_COPY_BSS(0x009B3954)
CreationRegistry::Entry NFS_COPY_NAME(pathFinderFactoryEntry) = {};
NFS_COPY_ALIAS(bss_009B3954, pathFinderFactoryEntry, 0);
NFS_COPY_ALIAS(bss_009B3958, pathFinderFactoryEntry, 4);
NFS_COPY_ALIAS(bss_009B395C, pathFinderFactoryEntry, 8);

}  // namespace nfs::sim

namespace nfs::copy {

NFS_COPY_BSS(0x009303C0)
constinit InterfaceListStorage<0x150, IdRegistryEntry> NFS_COPY_NAME(activityIdRegistry) = {};
NFS_COPY_ALIAS(bss_009303C0, activityIdRegistry, 0);

NFS_COPY_BSS(0x0092FDA0)
constinit InterfaceListStorage<0x80> NFS_COPY_NAME(vehicleCacheMembershipRegistry) = {};
NFS_COPY_ALIAS(bss_0092FDA0, vehicleCacheMembershipRegistry, 0);

NFS_COPY_BSS(0x0092FD88)
constinit InterfaceListStorage<0x18> NFS_COPY_NAME(loadReceiverRegistry) = {};
NFS_COPY_ALIAS(bss_0092FD88, loadReceiverRegistry, 0);

// WorldClock::Advance (0x006540b0) publishes the current simulation stamp.
NFS_COPY_BSS(0x00925AE8)
constinit int32_t NFS_COPY_NAME(publishedWorldClockTicks) = {};
NFS_COPY_ALIAS(bss_00925AE8, publishedWorldClockTicks, 0);

NFS_COPY_BSS(0x00926078)
uint32_t NFS_COPY_NAME(bss_00926078) = {};

NFS_COPY_BSS(0x009885D4)
uint32_t NFS_COPY_NAME(bss_009885D4) = {};

NFS_COPY_BSS(0x009885DC)
uint32_t NFS_COPY_NAME(bss_009885DC) = {};

NFS_COPY_BSS(0x009885E4)
float NFS_COPY_NAME(bss_009885E4) = {};

NFS_COPY_BSS(0x00988DE8)
uint32_t NFS_COPY_NAME(bss_00988DE8) = {};

NFS_COPY_BSS(0x00988DEC)
float NFS_COPY_NAME(bss_00988DEC) = {};

NFS_COPY_BSS(0x00988DF0)
uint32_t NFS_COPY_NAME(bss_00988DF0) = {};

NFS_COPY_BSS(0x00988DF4)
Bss_00988DF4 NFS_COPY_NAME(bss_00988DF4) = {};

NFS_COPY_BSS(0x00988E1C)
Group_00988E1C NFS_COPY_NAME(group_00988E1C) = {};
NFS_COPY_ALIAS(bss_00988E1C, group_00988E1C, 0);
NFS_COPY_ALIAS(bss_00988E1D, group_00988E1C, 1);
NFS_COPY_ALIAS(bss_00988E1E, group_00988E1C, 2);

NFS_COPY_BSS(0x00988EB8)
uint32_t NFS_COPY_NAME(bss_00988EB8) = {};

NFS_COPY_BSS(0x00988EBC)
NfsPtr NFS_COPY_NAME(bss_00988EBC) = {};

NFS_COPY_BSS(0x00988EC0)
NfsPtr NFS_COPY_NAME(bss_00988EC0) = {};

NFS_COPY_BSS(0x00988EC8)
uint32_t NFS_COPY_NAME(bss_00988EC8) = {};

NFS_COPY_BSS(0x00988F0C)
Bss_00988F0C NFS_COPY_NAME(bss_00988F0C) = {};

NFS_COPY_BSS(0x00988F1C)
uint32_t NFS_COPY_NAME(bss_00988F1C) = {};

static_assert(sizeof(Bss_00926068) == 0x10);
NFS_COPY_BSS(0x00926068)
constinit Bss_00926068 NFS_COPY_NAME(bss_00926068) = {};

NFS_COPY_BSS(0x00926080)
constinit uint32_t NFS_COPY_NAME(bss_00926080) = {};

NFS_COPY_BSS(0x00926084)
constinit uint32_t NFS_COPY_NAME(bss_00926084) = {};

NFS_COPY_BSS(0x00926088)
constinit uint32_t NFS_COPY_NAME(bss_00926088) = {};

NFS_COPY_BSS(0x0092608C)
constinit uint32_t NFS_COPY_NAME(bss_0092608C) = {};

NFS_COPY_BSS(0x00926090)
constinit int32_t NFS_COPY_NAME(bss_00926090) = {};

NFS_COPY_BSS(0x00926094)
constinit uint32_t NFS_COPY_NAME(bss_00926094) = {};

NFS_COPY_BSS(0x00926098)
constinit uint32_t NFS_COPY_NAME(bss_00926098) = {};

NFS_COPY_BSS(0x0092C668)
constinit NfsPtr NFS_COPY_NAME(bss_0092C668) = {};

NFS_COPY_BSS(0x0092C66C)
constinit NfsPtr NFS_COPY_NAME(bss_0092C66C) = {};

NFS_COPY_BSS(0x0092C678)
constinit NfsPtr NFS_COPY_NAME(bss_0092C678) = {};

NFS_COPY_BSS(0x00988E04)
constinit uint32_t NFS_COPY_NAME(bss_00988E04) = {};

NFS_COPY_BSS(0x00988EC4)
constinit NfsPtr NFS_COPY_NAME(bss_00988EC4) = {};

NFS_COPY_BSS(0x00988ECC)
constinit NfsPtr NFS_COPY_NAME(bss_00988ECC) = {};

}  // namespace nfs::copy
