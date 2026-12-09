#include "game/file/archives/stream_pack_lifetime.h"
#include "game/world/streaming/carloader_internal.h"
#include "game/world/streaming/car_loader_pools.h"
#include "game/world/legacy/skinlayer.h"
#include "game/string/shared_string_pool.h"

namespace nfs::world {
using namespace carloader_detail;

CarTexturePack* CarTexturePack::Construct(void* storage, const char* name,
                                          unsigned requiredBytes) {
    auto* const record = ::new (storage) CarTexturePack;
    record->name = str::SharedStringPool::Current().Allocate(name);
    record->references = 0;
    record->state = 0;
    record->unk_0f = 0;
    record->requiredBytes = requiredBytes;
    record->streamedPack = nullptr;
    if (file::GetSize(record->name) == 0) record->state = 2;
    return record;
}

CarTexturePack* CarLoader::AllocateTexturePack(const char* name, unsigned requiredBytes) {
    if (auto* const record = FindLoadedTexturePack(name)) {
        ++record->references;
        return record;
    }
    struct Construction {
        CarLoader* loader;
        const char* name;
        unsigned requiredBytes;
        void* storage;
        CarTexturePack* record;
        bool armed;
    } state{this, name, requiredBytes, nullptr, nullptr, false};
    platform::RunWithRuntimeCleanup(
        [](void* payload) {
            auto& state = *static_cast<Construction*>(payload);
            state.storage = CarLoaderPools::Shared().texturePacks->Allocate();
            // 752f3b arms state 0 after allocation, including the null path.
            state.armed = true;
            state.record = state.storage != nullptr
                ? CarTexturePack::Construct(state.storage, state.name, state.requiredBytes)
                : nullptr;
            auto* const record = Opaque(state.record);
            void* const tail = state.loader->texturePacks.previous;
            StoreWord(tail, 0, record);
            state.loader->texturePacks.previous = record;
            StoreWord(record, 4, tail);
            StoreWord(record, 0, static_cast<void*>(&state.loader->texturePacks));
            ++record->references;
            state.armed = false;
        },
        [](void* payload) {
            auto& state = *static_cast<Construction*>(payload);
            if (state.armed) {
                // 880ec0 -> 73a200 refetches the current pool and frees the raw slot.
                CarLoaderPools::Shared().texturePacks->ReleaseObject(state.storage);
            }
        }, &state);
    return state.record;
}

int CarLoader::DropTexturePackIfUnused(CarTexturePack* record) {
    if (record->references != 0) return 0;
    if (record->state == 2 && record->streamedPack != nullptr) {
        file::StreamPackLifetime::ReleaseTexture(record->name);
    }
    void* const previous = record->link.previous;
    void* const next = record->link.next;
    StoreWord(previous, 0, next);
    StoreWord(next, 4, previous);
    CarTexturePack::ReleaseName(record);
    CarLoaderPools::Shared().texturePacks->ReleaseObject(record);
    return 1;
}

int CarLoader::ReleaseUnusedSkinLayers(void* textureKeys, void** entries, int count) {
    int written = 0;
    for (int index = 0; index < count; ++index) {
        auto* const record = static_cast<SkinLayerPrefix*>(entries[index]);
        if (record == nullptr || record->reference_count != 0) continue;
        if (record->state_0e == 2) {
            const unsigned key = record->texture_key;
            // The output may alias the records or the input pointer array.
            __builtin_memcpy(static_cast<unsigned char*>(textureKeys) + written * 4u,
                             &key, sizeof(key));
            ++written;
        }
        void* const previous = record->previous;
        void* const next = record->next;
        StoreWord(previous, 0, next);
        StoreWord(next, 4, previous);
        CarLoaderPools::Shared().skinLayers->ReleaseObject(record);
    }
    return written;
}
}  // namespace nfs::world
