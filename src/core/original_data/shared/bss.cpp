// Shared zero-initialized objects from the original image. Historical subsection
// names identify comparison records. Keep related fields in one typed object;
// separate objects have no guaranteed order or distance.

#define NFS_COPY_DEFINITIONS
#include "core/original_data/shared/race_effect_mode_override.h"
#include "core/original_data/shared/view_state_publication_gate.h"
#include "core/original_data/shared/intro_scene_gate.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "core/original_data/shared/objects.h"

namespace nfs {


NFS_COPY_BSS(0x009260C0)
constinit IntroSceneGateStorage NFS_COPY_NAME(introSceneGateStorage) = {};
NFS_COPY_ALIAS(bss_009260C0, introSceneGateStorage, 0);

}  // namespace nfs

namespace nfs::copy {

NFS_COPY_BSS(0x00911020)
constinit std::uint32_t NFS_COPY_NAME(viewStatePublicationGate) = 0;
NFS_COPY_ALIAS(bss_00911020, viewStatePublicationGate, 0);

NFS_COPY_BSS(0x0091DDBC)
uint32_t NFS_COPY_NAME(sharedNullGameKey) = {};
NFS_COPY_ALIAS(bss_0091DDBC, sharedNullGameKey, 0);

// Preserve the adjacent four unknown bytes at their original offset.
NFS_COPY_BSS(0x0091E010)
static uint8_t unknownAfterGameplayManager[4] = {};


NFS_COPY_BSS(0x009B0894)
constinit std::uint32_t NFS_COPY_NAME(raceEffectModeOverride) = 0;
NFS_COPY_ALIAS(bss_009B0894, raceEffectModeOverride, 0);


}  // namespace nfs::copy
