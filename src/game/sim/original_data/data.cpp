// .data: sim.
//
// The original's .data, one definition per object of the `make
// globals` map, at the place the linker gives it: every object is in its
// own subsection `.odata$0x<address>`, which cmake/win32_layout.ld
// concatenates sorted by name, that is by the original's address, each
// aligned to four as the original laid them out. The symbol is the
// object's label: `nfs_data_N` resolves to it (tools/nfsre/datanames.py),
// and `make datasrc` compares the built executable with the original image
// object by object, a pointer by what it points at. `field_XX` has a type
// the original's own reads prove (tools/nfsre/datatypes.py); `unk_XX` is a
// word or byte nothing proves a type for. Only the self-boot executable
// builds this file: the ASI module reads the same bytes inside speed.exe.

#define NFS_COPY_DEFINITIONS
#include "game/sim/game_speed.h"
#include "game/sim/original_data/objects.h"

#include "game/sim/creation_factory_storage.h"
#include "game/sim/clock_storage.h"

namespace nfs::sim {

NFS_COPY_DATA(0x008F8308)
constinit WorldClockState NFS_COPY_NAME(worldClockState) = {1.0f, 1, 1, 0x000186a0u, 1u};
NFS_COPY_ALIAS(data_008F8308, worldClockState, 0x00);
NFS_COPY_ALIAS(data_008F830C, worldClockState, 0x04);
NFS_COPY_ALIAS(data_008F8310, worldClockState, 0x08);
NFS_COPY_ALIAS(data_008F8314, worldClockState, 0x0c);
NFS_COPY_ALIAS(data_008F8318, worldClockState, 0x10);

static_assert(sizeof(CreationRegistry::Entry) == 0xc);

NFS_COPY_DATA(0x0090D718)
CreationRegistry::Entry NFS_COPY_NAME(aiTrafficManagerFactoryEntry) = {};
NFS_COPY_ALIAS(data_0090D718, aiTrafficManagerFactoryEntry, 0);
NFS_COPY_ALIAS(data_0090D71C, aiTrafficManagerFactoryEntry, 4);
NFS_COPY_ALIAS(data_0090D720, aiTrafficManagerFactoryEntry, 8);

NFS_COPY_DATA(0x0090D79C)
CreationRegistry::Entry NFS_COPY_NAME(aiRoadBlockFactoryEntry) = {};
NFS_COPY_ALIAS(data_0090D79C, aiRoadBlockFactoryEntry, 0);
NFS_COPY_ALIAS(data_0090D7A0, aiRoadBlockFactoryEntry, 4);
NFS_COPY_ALIAS(data_0090D7A4, aiRoadBlockFactoryEntry, 8);

NFS_COPY_DATA(0x0090D848)
CreationRegistry::Entry NFS_COPY_NAME(gpsFactoryEntry) = {};
NFS_COPY_ALIAS(data_0090D848, gpsFactoryEntry, 0);
NFS_COPY_ALIAS(data_0090D84C, gpsFactoryEntry, 4);
NFS_COPY_ALIAS(data_0090D850, gpsFactoryEntry, 8);

NFS_COPY_DATA(0x0090D8B0)
CreationRegistry::Entry NFS_COPY_NAME(aiPursuitFactoryEntry) = {};
NFS_COPY_ALIAS(data_0090D8B0, aiPursuitFactoryEntry, 0);
NFS_COPY_ALIAS(data_0090D8B4, aiPursuitFactoryEntry, 4);
NFS_COPY_ALIAS(data_0090D8B8, aiPursuitFactoryEntry, 8);

NFS_COPY_DATA(0x0090D8BC)
CreationRegistry::Entry NFS_COPY_NAME(aiCopManagerFactoryEntry) = {};
NFS_COPY_ALIAS(data_0090D8BC, aiCopManagerFactoryEntry, 0);
NFS_COPY_ALIAS(data_0090D8C0, aiCopManagerFactoryEntry, 4);
NFS_COPY_ALIAS(data_0090D8C4, aiCopManagerFactoryEntry, 8);

NFS_COPY_DATA(0x0090D8CC)
CreationRegistry::Entry NFS_COPY_NAME(avoidableManagerFactoryEntry) = {};
NFS_COPY_ALIAS(data_0090D8CC, avoidableManagerFactoryEntry, 0);
NFS_COPY_ALIAS(data_0090D8D0, avoidableManagerFactoryEntry, 4);
NFS_COPY_ALIAS(data_0090D8D4, avoidableManagerFactoryEntry, 8);

NFS_COPY_DATA(0x0090DAB0)
CreationRegistry::Entry NFS_COPY_NAME(nisListenerActivityFactoryEntry) = {};
NFS_COPY_ALIAS(data_0090DAB0, nisListenerActivityFactoryEntry, 0);
NFS_COPY_ALIAS(data_0090DAB4, nisListenerActivityFactoryEntry, 4);
NFS_COPY_ALIAS(data_0090DAB8, nisListenerActivityFactoryEntry, 8);

}  // namespace nfs::sim

namespace nfs::copy {

NFS_COPY_DATA(0x008F86E0)
uint32_t NFS_COPY_NAME(data_008F86E0) = 0x00000001u;

NFS_COPY_DATA(0x008F8920)
SceneryModelNameSlotImage NFS_COPY_NAME(data_008F8920) = {};

NFS_COPY_DATA(0x00901AE0)
uint32_t NFS_COPY_NAME(data_00901AE0) = 0x00000001u;

NFS_COPY_DATA(0x00901AE4)
float NFS_COPY_NAME(data_00901AE4) = 25.0f;

NFS_COPY_DATA(0x00901AE8)
float NFS_COPY_NAME(data_00901AE8) = 100.0f;

}  // namespace nfs::copy

namespace nfs::sim {

NFS_COPY_DATA(0x00901B1C)
constinit float NFS_COPY_NAME(gameSpeedOverride) = 1.0f;
NFS_COPY_ALIAS(data_00901B1C, gameSpeedOverride, 0);

}  // namespace nfs::sim
