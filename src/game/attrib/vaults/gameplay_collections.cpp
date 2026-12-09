#include "game/attrib/vaults/gameplay_collections.h"

#include "core/hash.h"
#include "core/original.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/attrib/images/chunk_image.h"
#include "game/containers/linked_list.h"
#include "platform/runtime_cleanup.h"
#include "game/attrib/original_data/objects.h"

namespace nfs::attrib {
bool BelongsUnderCollection_5e5220(CollectionHandle* candidate, CollectionHandle* wanted);
unsigned CountGameplayCollectionKeys_5e5330(unsigned key);

namespace {

constexpr unsigned kGameplayClass = 0x5cea9d46u;

struct CollectionCategory {
    const unsigned* key;
    unsigned recordBytes;
};

CollectionCategory Category(GameplayCollectionKind kind) {
    switch (kind) {
    case GameplayCollectionKind::MessageHandlers:
        return {reinterpret_cast<const unsigned*>(NFS_AT_INT(data_008F5C50)), 0x30};
    case GameplayCollectionKind::States:
        return {reinterpret_cast<const unsigned*>(NFS_AT_INT(data_008F5C70)), 0x30};
    case GameplayCollectionKind::Activities:
        return {reinterpret_cast<const unsigned*>(NFS_AT_INT(data_008F5C78)), 0x40};
    case GameplayCollectionKind::Characters:
        return {reinterpret_cast<const unsigned*>(NFS_AT_INT(data_008F5C94)), 0x80};
    case GameplayCollectionKind::Markers:
        return {reinterpret_cast<const unsigned*>(NFS_AT_INT(data_008F5CB4)), 0x40};
    case GameplayCollectionKind::Triggers:
        return {reinterpret_cast<const unsigned*>(NFS_AT_INT(data_008F5CD4)), 0xd0};
    }
    __builtin_unreachable();
}

struct GatherOperation {
    CollectionCategory category;
    ChunkImage* const* imageSlot;
    containers::NodeList* keys;
    unsigned* countOut;
    unsigned* sizeOut;
    CollectionHandle wanted;
    CollectionHandle candidate;
    bool wantedArmed;
    bool candidateArmed;
    unsigned result;
};

void GatherImage(void* payload) {
    auto& operation = *static_cast<GatherOperation*>(payload);
    operation.wanted.BindByKey(kGameplayClass, *operation.category.key, 8);
    operation.wantedArmed = true;
    ChunkImage* const image = *operation.imageSlot;
    const unsigned loadData = HashString(
        reinterpret_cast<const char*>(NFS_AT(rdata_00893D20)));
    const unsigned exports = image->ExportCount();
    unsigned found = 0;
    unsigned measured = 0;
    for (unsigned index = 0; index < exports; ++index) {
        if (image->ExportTypeKey(index) != loadData) {
            continue;
        }
        unsigned key = Collection::Key(static_cast<Collection*>(image->ExportObject(index)));
        operation.candidate.BindByKey(kGameplayClass, key, 8);
        operation.candidateArmed = true;
        if (BelongsUnderCollection_5e5220(&operation.candidate, &operation.wanted)) {
            if (operation.keys != nullptr) {
                containers::RingLinks* const sentinel = operation.keys->head;
                auto* const node = reinterpret_cast<containers::RingLinks*>(
                    containers::NodeList::CreateValueNode(sentinel, sentinel->previous, &key));
                operation.keys->AddSize(1);
                sentinel->previous = node;
                static_cast<containers::RingLinks*>(node->previous)->next = node;
            }
            measured += CountGameplayCollectionKeys_5e5330(key);
            ++found;
        }
        // All six originals return to state0 BEFORE releasing the candidate.
        operation.candidateArmed = false;
        operation.candidate.Release();
    }
    if (operation.countOut != nullptr) {
        *operation.countOut += found;
    }
    if (operation.sizeOut != nullptr) {
        *operation.sizeOut += measured;
    }
    operation.result = (found * operation.category.recordBytes + measured * 8u + 15u) & ~15u;
    operation.wantedArmed = false;
    operation.wanted.Release();
}

void ReleaseWanted(void* payload) {
    auto& operation = *static_cast<GatherOperation*>(payload);
    if (operation.wantedArmed) {
        operation.wantedArmed = false;
        operation.wanted.Release();
    }
}

void ReleaseCandidate(void* payload) {
    auto& operation = *static_cast<GatherOperation*>(payload);
    operation.candidateArmed = false;
    operation.candidate.Release();
}

void ReleaseFailedGather(void* payload) {
    auto& operation = *static_cast<GatherOperation*>(payload);
    if (operation.candidateArmed) {
        // Native state1 unwinds to state0 even if candidate cleanup throws.
        platform::RunWithRuntimeCleanup(ReleaseCandidate, ReleaseWanted, payload);
    }
    ReleaseWanted(payload);
}

}  // namespace

unsigned GameplayCollections::Gather(GameplayCollectionKind kind,
    ChunkImage* const* imageSlot, containers::NodeList* keys,
    unsigned* countOut, unsigned* sizeOut) {
    GatherOperation operation;
    operation.category = Category(kind);
    operation.imageSlot = imageSlot;
    operation.keys = keys;
    operation.countOut = countOut;
    operation.sizeOut = sizeOut;
    operation.wantedArmed = false;
    operation.candidateArmed = false;
    platform::RunWithRuntimeCleanup(GatherImage, ReleaseFailedGather, &operation);
    return operation.result;
}

unsigned GameplayCollections::Measure(ChunkImage* const* imageSlot, unsigned* countOut) {
    unsigned count = 0;
    unsigned bytes = Gather(GameplayCollectionKind::MessageHandlers, imageSlot, nullptr, &count, nullptr);
    bytes += Gather(GameplayCollectionKind::States, imageSlot, nullptr, &count, nullptr);
    bytes += Gather(GameplayCollectionKind::Activities, imageSlot, nullptr, &count, nullptr);
    bytes += Gather(GameplayCollectionKind::Characters, imageSlot, nullptr, &count, nullptr);
    bytes += Gather(GameplayCollectionKind::Markers, imageSlot, nullptr, &count, nullptr);
    bytes += Gather(GameplayCollectionKind::Triggers, imageSlot, nullptr, &count, nullptr);
    if (countOut != nullptr) {
        *countOut = count;
    }
    return bytes;
}

}  // namespace nfs::attrib
