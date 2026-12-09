#include "game/frontend/garage/state_storage.h"
#include "game/frontend/garage/carcustomizemanager.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend::customization_pending {
// 7B6EC0 is cdecl0: the shopping-cart caller's ECX is not an input.
void PruneGlobalPendingParts() {
    auto* const owner = reinterpret_cast<CarCustomizeManager*>(NFS_AT(carCustomizationStorage));
    owner->PruneUnretainedParts();
}
}  // namespace nfs::frontend::customization_pending

NFS_BIND_CODE(0x007B6EC0, nfs::frontend::customization_pending::PruneGlobalPendingParts);
NFS_DIAGNOSTIC_CODE(0x007B6EC0, nfs::frontend::customization_pending::PruneGlobalPendingParts);
