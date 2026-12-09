#include "game/frontend/garage/customization_cart_detail.h"

namespace nfs::frontend::customization_cart_entries {
void NFS_THISCALL Replace(void* self, void* selected) {
    static_cast<CarCustomizeManager*>(self)->ReplacePendingPart(
        static_cast<SelectablePartRecord*>(selected));
}
bool NFS_THISCALL Remove(void* self, void* node) {
    return static_cast<CarCustomizeManager*>(self)->RemovePendingPart(
        static_cast<SelectedPartNode*>(node));
}
void NFS_THISCALL ReleasePreview(void* self) {
    static_cast<CarCustomizeManager*>(self)->ReleaseAttachedPreview();
}
} // namespace nfs::frontend::customization_cart_entries

NFS_BIND_CODE(0x007B5870, nfs::frontend::customization_cart_entries::Replace);
NFS_DIAGNOSTIC_CODE(0x007B5870, nfs::frontend::customization_cart_entries::Replace);
NFS_BIND_CODE(0x007AEB60, nfs::frontend::customization_cart_entries::Remove);
NFS_DIAGNOSTIC_CODE(0x007AEB60, nfs::frontend::customization_cart_entries::Remove);
NFS_BIND_CODE(0x007AEB10, nfs::frontend::customization_cart_entries::ReleasePreview);
NFS_DIAGNOSTIC_CODE(0x007AEB10, nfs::frontend::customization_cart_entries::ReleasePreview);
