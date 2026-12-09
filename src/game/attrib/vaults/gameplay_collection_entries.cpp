#include "game/attrib/vaults/gameplay_collections.h"
#include "game/attrib/images/chunk_image.h"
#include "game/containers/linked_list.h"
#include "core/hook.h"

namespace nfs::shape37 {
struct ListLinks { ListLinks* next; ListLinks* prev; };
struct ListHead { void* unknown_00; ListLinks* head; unsigned size; };

template<unsigned KeyGlobal, unsigned PerEntry>
unsigned GatherCollectionsOfClass(attrib::ChunkImage* const* imageSlot,
    ListHead* keys, unsigned* countOut, unsigned* sizeOut) {
    constexpr attrib::GameplayCollectionKind kind = [] {
        if constexpr (KeyGlobal == 0x008f5c50u) return attrib::GameplayCollectionKind::MessageHandlers;
        else if constexpr (KeyGlobal == 0x008f5c70u) return attrib::GameplayCollectionKind::States;
        else if constexpr (KeyGlobal == 0x008f5c78u) return attrib::GameplayCollectionKind::Activities;
        else if constexpr (KeyGlobal == 0x008f5c94u) return attrib::GameplayCollectionKind::Characters;
        else if constexpr (KeyGlobal == 0x008f5cb4u) return attrib::GameplayCollectionKind::Markers;
        else { static_assert(KeyGlobal == 0x008f5cd4u); return attrib::GameplayCollectionKind::Triggers; }
    }();
    return attrib::GameplayCollections::Gather(kind, imageSlot,
        reinterpret_cast<containers::NodeList*>(keys), countOut, sizeOut);
}
}  // namespace nfs::shape37

namespace nfs::attrib {
unsigned TotalGatherSize_5f51a0(void* imageSlot, unsigned* countOut) {
    return GameplayCollections::Measure(static_cast<ChunkImage* const*>(imageSlot), countOut);
}
}  // namespace nfs::attrib

// Gameplay_GatherMessageHandlers
NFS_BIND_CODE(0x005f3d90,
            nfs::shape37::GatherCollectionsOfClass<0x008f5c50u, 0x30u>);
NFS_DIAGNOSTIC_CODE(0x005f3d90,
            nfs::shape37::GatherCollectionsOfClass<0x008f5c50u, 0x30u>);
// Gameplay_GatherStates
NFS_BIND_CODE(0x005f3f10,
            nfs::shape37::GatherCollectionsOfClass<0x008f5c70u, 0x30u>);
NFS_DIAGNOSTIC_CODE(0x005f3f10,
            nfs::shape37::GatherCollectionsOfClass<0x008f5c70u, 0x30u>);
// Gameplay_GatherActivities
NFS_BIND_CODE(0x005f4090,
            nfs::shape37::GatherCollectionsOfClass<0x008f5c78u, 0x40u>);
NFS_DIAGNOSTIC_CODE(0x005f4090,
            nfs::shape37::GatherCollectionsOfClass<0x008f5c78u, 0x40u>);
// Gameplay_GatherCharacters
NFS_BIND_CODE(0x005f4210,
            nfs::shape37::GatherCollectionsOfClass<0x008f5c94u, 0x80u>);
NFS_DIAGNOSTIC_CODE(0x005f4210,
            nfs::shape37::GatherCollectionsOfClass<0x008f5c94u, 0x80u>);
// Gameplay_GatherMarkers
NFS_BIND_CODE(0x005f4390,
            nfs::shape37::GatherCollectionsOfClass<0x008f5cb4u, 0x40u>);
NFS_DIAGNOSTIC_CODE(0x005f4390,
            nfs::shape37::GatherCollectionsOfClass<0x008f5cb4u, 0x40u>);
// Gameplay_GatherTriggers
NFS_BIND_CODE(0x005f4510,
            nfs::shape37::GatherCollectionsOfClass<0x008f5cd4u, 0xd0u>);
NFS_DIAGNOSTIC_CODE(0x005f4510,
            nfs::shape37::GatherCollectionsOfClass<0x008f5cd4u, 0xd0u>);

NFS_BIND_CODE(0x005f51a0, nfs::attrib::TotalGatherSize_5f51a0);
NFS_DIAGNOSTIC_CODE(0x005f51a0, nfs::attrib::TotalGatherSize_5f51a0);
