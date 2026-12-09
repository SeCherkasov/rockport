#include "game/audio/banks/aems_manager.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::audio {

PendingLoadNode* PendingLoads::RemoveAssetReferences(void* asset) {
    AemsLoadRequest request;
    auto* const fields = static_cast<volatile PendingLoads*>(this);
    for (;;) {
        PendingLoadNode* const sentinel = fields->head;
        PendingLoadNode* node = static_cast<volatile PendingLoadNode*>(sentinel)->next;
        bool removed = false;
        while (node != sentinel) {
            // The native walk copies every visited request before comparing
            // its asset. CopyRequest leaves description+4 and padding intact.
            node->CopyRequest(&request);
            if (static_cast<volatile PendingLoadNode*>(node)->value.asset == asset) {
                RemoveMatching(&request);
                removed = true;
                break;
            }
            node = static_cast<volatile PendingLoadNode*>(node)->next;
        }
        // Removal can replace the sentinel: start again from a fresh head.
        if (!removed) return sentinel;
    }
}

__attribute__((force_align_arg_pointer))
PendingLoadNode* NFS_THISCALL RemovePendingAssetReferences(PendingLoads* pending,
                                                         void* asset) {
    return pending->RemoveAssetReferences(asset);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004ca430, nfs::audio::RemovePendingAssetReferences);
NFS_DIAGNOSTIC_CODE(0x004ca430, nfs::audio::RemovePendingAssetReferences);
