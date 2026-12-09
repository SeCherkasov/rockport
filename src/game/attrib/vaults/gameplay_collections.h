#pragma once

namespace nfs::containers { struct NodeList; }
namespace nfs::attrib {
struct ChunkImage;
struct CollectionHandle;

enum class GameplayCollectionKind {
    MessageHandlers, States, Activities, Characters, Markers, Triggers
};

class GameplayCollections {
public:
    static unsigned Gather(GameplayCollectionKind kind, ChunkImage* const* imageSlot,
        containers::NodeList* keys, unsigned* countOut, unsigned* sizeOut);
    static unsigned Measure(ChunkImage* const* imageSlot, unsigned* countOut);
    static void CollectDescendantKeys(CollectionHandle* collection,
        containers::NodeList* keys, unsigned ancestorKey);
};
}  // namespace nfs::attrib
