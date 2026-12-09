#include "game/frontend/garage/custom_hud_texture_packs.h"

namespace nfs::frontend {

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
constinit CustomHudTexturePacks CustomHudTexturePacks::storage_{};
#endif

}  // namespace nfs::frontend
