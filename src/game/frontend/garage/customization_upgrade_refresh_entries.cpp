#include "game/frontend/garage/carcustomizemanager.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend::customization_upgrade_refresh {
void NFS_THISCALL Refresh(CarCustomizeManager* owner) {
    owner->RefreshUpgradeSelections();
}
} // namespace nfs::frontend::customization_upgrade_refresh

NFS_BIND_CODE(0x007B5BB0, nfs::frontend::customization_upgrade_refresh::Refresh);
NFS_DIAGNOSTIC_CODE(0x007B5BB0, nfs::frontend::customization_upgrade_refresh::Refresh);
