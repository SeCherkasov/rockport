#include "game/world/streaming/car_loader_completion.h"
#include "game/world/streaming/car_streaming_heap_word.h"
#include "game/file/archives/stream_pack_loader_state.h"
#include "game/world/streaming/carloader_internal.h"
#include "game/file/archives/stream_entry_requests.h"
#include "game/world/legacy/skinlayer.h"

namespace nfs::file {
unsigned NFS_THISCALL eStreamPackLoader_TestLoadStreamingEntry(void*, const unsigned*, int,
                                                            unsigned, unsigned);
}
namespace nfs::world {
int NFS_THISCALL GetTextureHashes_7528d0(void*, unsigned*, unsigned, int);

int CarLoader::LoadAllTexturesFromPack(void* context, int mode) {
    auto* const car_loader = this;
    unsigned keys[0x80];
    unsigned collected[0x200];
    constexpr int capacity = sizeof(car_loader->usedTextures) / sizeof(void*);
    // A corrupt count cannot describe a safe array or a releasable batch.
    // Keep its pending ownership intact and let the caller defer this step.
    if (static_cast<unsigned>(car_loader->usedTextureCount) > capacity) return 1;

    void* const head = static_cast<void*>(&rides);
    void* node = rides.next;
gather_more:
    while (node != head) {
        if (static_cast<int>(static_cast<::nfs::world::LoadedRideInfo*>(node)->reference_count) > 0 && static_cast<::nfs::world::LoadedRideInfo*>(node)->load_state == 0) {
            const int key_count = GetTextureHashes_7528d0(
                static_cast<::nfs::world::LoadedRideInfo*>(node)->loaded_skin, keys, 0x80, mode);
            // GetTextureHashes rejects the entire run on a capacity failure.
            // Do not treat that result as an empty, successfully loaded set.
            if (key_count < 0) return 1;
            const int count = car_loader->usedTextureCount;
            if (static_cast<unsigned>(count) > capacity) return 1;
            // Do not partially acquire a run: its request stays at state 0
            // and will be retried after the existing batch releases its refs.
            if (key_count > capacity) return 1;
            if (key_count > capacity - count) break;
            const int added = CarLoader::AcquireSkinLayers(
                this, keys, key_count,
                car_loader->usedTextures + count,
                capacity - count, static_cast<const char*>(context));
            car_loader->usedTextureCount = static_cast<int>(
                static_cast<unsigned>(car_loader->usedTextureCount) +
                static_cast<unsigned>(added));
        }
        node = static_cast<::nfs::world::LoadedRideInfo*>(node)->next;
    }

    int gathered = 0;
    int count = car_loader->usedTextureCount;
    if (static_cast<unsigned>(count) > capacity) return 1;
    if (count > 0) {
        void** entry = car_loader->usedTextures;
        for (int left = count; left != 0; --left) {
            auto* const item = static_cast<::nfs::world::SkinLayerPrefix*>(*entry);
            if (item != nullptr && item->state_0e == 0u) {
                item->state_0e = 1u;
                collected[gathered] = item->texture_key;
                ++gathered;
            }
            ++entry;
        }
    }

    if (gathered == 0) {
        count = car_loader->usedTextureCount;
        if (static_cast<unsigned>(count) > capacity) return 1;
        if (count > 0) {
            void** entry = car_loader->usedTextures;
            for (int left = count; left != 0; --left) {
                auto* const item = static_cast<::nfs::world::SkinLayerPrefix*>(*entry);
                if (item != nullptr) {
                    --item->reference_count;
                }
                ++entry;
            }
        }
        car_loader->usedTextureCount = 0;
        // Already loaded layers need no callback. Continue at the deferred
        // node rather than recollecting the same full batch from the head.
        if (node != head) goto gather_more;
        return 0;
    }

    unsigned token = 0;
    if (mode != 0 || static_cast<int>(car_loader->loadingMode) == 2) {
        const unsigned first = *reinterpret_cast<unsigned*>(NFS_AT(carStreamingHeapWord));
        token = first;
        if (file::eStreamPackLoader_TestLoadStreamingEntry(
                ::nfs::file::StreamPackLoaderState::Texture(), collected, gathered,
                first, 1) != 0) {
            while (RemoveSomethingFromCarMemoryPool(1) != 0) {
                if (file::eStreamPackLoader_TestLoadStreamingEntry(
                        ::nfs::file::StreamPackLoaderState::Texture(), collected,
                        gathered, *reinterpret_cast<unsigned*>(NFS_AT(carStreamingHeapWord)), 1) ==
                    0) {
                    break;
                }
            }
        }
    }

    car_loader->pendingState = 1u;
    file::StreamEntryRequests::LoadTextures(collected, gathered,
        &CarLoaderCompletion::PendingTexturesCallback, nullptr, static_cast<int>(token));
    return 1;
}

}  // namespace nfs::world
