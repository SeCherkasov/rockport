#include "game/attrib/vaults/gameplay_collections.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::attrib {

// Original5f48e0 carries ECX through recursive calls without dereferencing it.
void NFS_THISCALL CollectKeysUnderAncestor_5f48e0(void*, CollectionHandle* collection,
    void* keys, unsigned ancestorKey) {
    GameplayCollections::CollectDescendantKeys(collection,
        static_cast<containers::NodeList*>(keys), ancestorKey);
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x005f48e0, nfs::attrib::CollectKeysUnderAncestor_5f48e0);
NFS_DIAGNOSTIC_CODE(0x005f48e0, nfs::attrib::CollectKeysUnderAncestor_5f48e0);
