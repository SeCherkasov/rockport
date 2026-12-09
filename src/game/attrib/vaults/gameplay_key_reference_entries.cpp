#include "game/attrib/vaults/gameplay_manager.h"
#include "game/attrib/vaults/gameplay_entry_refs.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::attrib {
void NFS_THISCALL CollectCollectionKeyRefs_5e4210(
    void* self, void* output, CollectionHandle* source) {
    GameplayManager::CollectCollectionKeyRefs(static_cast<GameplayManager*>(self),
        static_cast<GameplayEntryReferences*>(output), source);
}
void NFS_THISCALL MeasureKeyWidth_5f2f60(void* self) {
    static_cast<GameplayManager*>(self)->MeasureKeyWidth();
}
}
namespace nfs::sweep27 {
void NFS_THISCALL CollectStreamNames_5e43d0(void* self, void* output) {
    attrib::GameplayManager::CollectStreamNames(
        static_cast<attrib::GameplayManager*>(self),
        static_cast<attrib::GameplayEntryReferences*>(output));
}
}

NFS_BIND_CODE(0x005e4210, nfs::attrib::CollectCollectionKeyRefs_5e4210);
NFS_DIAGNOSTIC_CODE(0x005e4210, nfs::attrib::CollectCollectionKeyRefs_5e4210);
NFS_BIND_CODE(0x005e43d0, nfs::sweep27::CollectStreamNames_5e43d0);
NFS_DIAGNOSTIC_CODE(0x005e43d0, nfs::sweep27::CollectStreamNames_5e43d0);
NFS_BIND_CODE(0x005f2f60, nfs::attrib::MeasureKeyWidth_5f2f60);
NFS_DIAGNOSTIC_CODE(0x005f2f60, nfs::attrib::MeasureKeyWidth_5f2f60);
