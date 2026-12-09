#include "game/frontend/garage/carcustomizemanager.h"
#include "core/hook.h"

namespace nfs::frontend::customization_cart_settlement_entries {
int NFS_THISCALL Cost(CarCustomizeManager* self, int mode) {
    return self->PendingPartsCost(mode);
}
void NFS_THISCALL Apply(CarCustomizeManager* self) {
    self->ApplyPendingParts();
}
} // namespace nfs::frontend::customization_cart_settlement_entries

NFS_BIND_CODE(0x007AED80, nfs::frontend::customization_cart_settlement_entries::Cost);
NFS_DIAGNOSTIC_CODE(0x007AED80, nfs::frontend::customization_cart_settlement_entries::Cost);
NFS_BIND_CODE(0x007BAB60, nfs::frontend::customization_cart_settlement_entries::Apply);
NFS_DIAGNOSTIC_CODE(0x007BAB60, nfs::frontend::customization_cart_settlement_entries::Apply);
