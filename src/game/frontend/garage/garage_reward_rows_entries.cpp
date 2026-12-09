#include "game/frontend/screens/garage_screen.h"
#include "core/hook.h"

namespace nfs::frontend::garage_reward_rows {
void NFS_THISCALL Populate(GarageScreen* screen) {
    screen->BuildRewardRows();
}
}  // namespace nfs::frontend::garage_reward_rows

NFS_BIND_CODE(0x007B4F60, nfs::frontend::garage_reward_rows::Populate);
NFS_DIAGNOSTIC_CODE(0x007B4F60, nfs::frontend::garage_reward_rows::Populate);
