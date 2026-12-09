#include "game/car/original_data/car_resource_slots.h"
#include "game/file/archives/stream_entry_requests.h"
#include "game/world/streaming/car_streaming_heap_word.h"
#include "game/file/archives/stream_pack_loader_state.h"
#include "game/world/original_data/objects.h"
#include "game/string/shared_string_pool.h"
#include "game/car/render/car_skin_compositor.h"
#include "game/world/streaming/carloader_internal.h"
#include "game/world/streaming/car_loader_pools.h"
#include "game/world/vehicles/car_texture_usage.h"
#include "game/world/streaming/car_loader_completion.h"
#include "game/world/streaming/car_loader_pack_usage.h"
#include "game/file/archives/stream_pack_registry.h"

namespace nfs::world {
using namespace carloader_detail;

void* CarLoader::AllocateRideInfo(void* first, void* second) {
    void* const self = this;
    auto* const car_loader = static_cast<::nfs::world::CarLoader*>(self);
    while (CarLoaderPools::Shared().rideInfos->IsFull() != 0) {
        while (car_loader->pendingState != 0u) {
            ::nfs::file::ResourceLoading::Service();
        }
        this->RemoveSomethingFromCarMemoryPool(1);
    }
    struct Construction {
        CarLoader* loader;
        void* slot;
        void* first;
        void* second;
        void* entry;
        void* name;
        void* opened;
        bool armed;
    } state{this, CarLoaderPools::Shared().rideInfos->Allocate(),
            first, second, nullptr, nullptr, nullptr, true};
    // Preserve the pre-existing null-result path of this implementation.
    if (state.slot == nullptr) return nullptr;
    platform::RunWithRuntimeCleanup(
        [](void* payload) {
            auto& state = *static_cast<Construction*>(payload);
            CarLoader* const loader = state.loader;
            // Borrow the original four incoming cells in the typed ride constructor.
            state.entry = LoadedRideInfo::Construct(
                static_cast<LoadedRideInfo*>(state.slot),
                static_cast<const unsigned*>(state.first),
                reinterpret_cast<void*>(loader->modeIsZero),
                reinterpret_cast<void*>(loader->unk_10), state.second);
            void* const entry = state.entry;
            void* const tail = loader->rides.previous;
            At<void*>(tail, 0) = entry;
            loader->rides.previous = entry;
            StoreWord(Opaque(entry), 0, static_cast<void*>(&loader->rides));
            StoreWord(entry, 4, tail);
            StoreWord(&loader->rideCount, 0, static_cast<unsigned>(loader->rideCount) + 1u);
            state.name = At<void*>(entry, 0x32c);
            state.opened = At<void*>(entry, 0x348);
            // 75bc11 disarms state 0 immediately before AllocateSolidPack.
            state.armed = false;
        },
        [](void* payload) {
            auto& state = *static_cast<Construction*>(payload);
            if (state.armed) {
                CarLoaderPools::Shared().rideInfos->ReleaseObject(state.slot);
            }
        }, &state);
    void* const entry = state.entry;
    void* const name_record = state.name;
    void* const opened = state.opened;
    At<void*>(opened, 0x1cu) = this->AllocateSolidPack(static_cast<const char*>(Member(name_record, 0x20u)));
    void* const pair = At<void*>(entry, 0x34cu);
    CarLoader::AcquireSkinLayers(this, static_cast<const unsigned*>(Member(pair, 0x34u)), 4,
        static_cast<void**>(Member(pair, 0x54u)), 4, nullptr);
    void* const record = At<void*>(entry, 0x350u);
    char textures[0x48];
    ::nfs::str::Format(textures, Text(NFS_AT(rdata_008B5208)),
                                         name_record);
    At<void*>(record, 0x18u) =
        AllocateTexturePack(textures, 0x8000u);
    const unsigned char kind = At<unsigned char>(first, 0x7u);
    if (kind != 0u) {
        char vinyls[0x48];
        if (NFS_OBJ(alternateVinylResourceMode) != 0u) {
            ::nfs::str::Format(vinyls, Text(NFS_AT(rdata_008B51F0)),
                                                 name_record);
        } else if (kind == 2u) {
            ::nfs::str::Format(vinyls, Text(NFS_AT(rdata_008B51F0)),
                                                 name_record);
        } else {
            ::nfs::str::Format(vinyls, Text(NFS_AT(rdata_008B51DC)),
                                                 name_record);
        }
        if (::nfs::file::Exists(vinyls) != 0) {
            At<void*>(record, 0x1cu) =
                AllocateTexturePack(vinyls, 0x19000u);
        }
    }
    unsigned scratch[0x80];
    alignas(CarTextureUsageRecord) unsigned char info_first[kInfoSize];
    ::nfs::ZeroWordsBlock(scratch, 0x80u);
    CarTextureUsage::BuildForRide(reinterpret_cast<CarTextureUsageRecord*>(info_first),
        static_cast<::nfs::world::LoadedSkin*>(record)->field_8,
        static_cast<int>(reinterpret_cast<unsigned>(
            static_cast<::nfs::world::LoadedSkin*>(record)->field_14)));
    const unsigned first_count = At<unsigned>(info_first, kFirstCount);
    ::nfs::CopyWords(scratch, Member(info_first, kFirstArray), first_count);
    static_cast<::nfs::world::LoadedSkin*>(record)->field_20 = first_count;
    CarLoader::AcquireSkinLayers(this, scratch, static_cast<int>(first_count),
        static_cast<void**>(Member(record, 0x24u)), static_cast<int>(first_count), nullptr);
    alignas(CarTextureUsageRecord) unsigned char info_second[kInfoSize];
    ::nfs::ZeroWordsBlock(scratch, 0x80u);
    CarTextureUsage::BuildForRide(reinterpret_cast<CarTextureUsageRecord*>(info_second),
        static_cast<::nfs::world::LoadedSkin*>(record)->field_8,
        static_cast<int>(reinterpret_cast<unsigned>(
            static_cast<::nfs::world::LoadedSkin*>(record)->field_14)));
    const unsigned second_count = At<unsigned>(info_second, kSecondCount);
    ::nfs::CopyWords(scratch, Member(info_second, kSecondArray), second_count);
    static_cast<::nfs::world::LoadedSkin*>(record)->field_180 = second_count;
    CarLoader::AcquireSkinLayers(this, scratch, static_cast<int>(second_count),
        static_cast<void**>(Member(record, 0x184u)), static_cast<int>(second_count), nullptr);
    if (static_cast<::nfs::world::LoadedRideInfo*>(entry)->reference_count == 0u) {
        ::nfs::StoreWord(self, offsetof(CarLoader, referencedRideCount),
                         static_cast<unsigned>(car_loader->referencedRideCount) + 1u);
    }
    static_cast<::nfs::world::LoadedRideInfo*>(entry)->reference_count += 1u;
    return entry;
}

void CarLoader::LoadedSkin(void* record) {
    void* const self = this;
    unsigned char* const at = static_cast<unsigned char*>(record);
    if (static_cast<::nfs::world::LoadedSkin*>(record)->field_c == 1) {
        const int count = At<int>(&static_cast<::nfs::world::LoadedSkin*>(record)->field_20, 0);
        if (static_cast<unsigned>(count) > 0x57u) {
            std::abort();
        }
        static_cast<::nfs::world::LoadedSkin*>(record)->field_c = 2;
        CarLoaderPackUsage::CompletePending(
            reinterpret_cast<CarSkinLayerPointer const*>(at + 0x24), count);
    }
    if (static_cast<::nfs::world::LoadedSkin*>(record)->field_d == 1) {
        const int count = At<int>(&static_cast<::nfs::world::LoadedSkin*>(record)->field_180, 0);
        if (static_cast<unsigned>(count) > 0x57u) {
            std::abort();
        }
        static_cast<::nfs::world::LoadedSkin*>(record)->field_d = 2;
        CarLoaderPackUsage::CompletePending(
            reinterpret_cast<CarSkinLayerPointer const*>(at + 0x184), count);
    }
    static_cast<::nfs::world::CarLoader*>(self)->pendingState = 0u;
    this->ServiceLoading();
}

CarSolidPack* CarLoader::AllocateSolidPack(const char* name) {
    CarSolidPack* entry = FindLoadedSolidPack(name);
    if (entry == nullptr) {
        auto* const pool = CarLoaderPools::Shared().solidPacks;
        auto* const block = static_cast<CarSolidPack*>(pool->Allocate());
        if (block != nullptr) {
            ::new (block) CarSolidPack;
            block->name = str::SharedStringPool::Current().Allocate(name);
            block->streamedPack = nullptr;
            block->resource = nullptr;
            block->references = 0;
            block->state = 0;
            entry = block;
        }
        void* const tail = solidPacks.previous;
        At<void*>(tail, 0) = entry;
        solidPacks.previous = entry;
        entry->link.previous = tail;
        entry->link.next = &solidPacks;
    }
    entry->references = static_cast<unsigned short>(entry->references + 1u);
    return entry;
}


int CarLoader::LoadTexturePack(CarTexturePack* record, bool reload) {
    void* driver = nullptr;
    if (reload) {
        const unsigned wanted = record->requiredBytes;
        driver = Global<void*>(NFS_AT(carStreamingHeapWord));
        MakeSpaceInCarMemoryPool(static_cast<int>(wanted), 0, 1);
    }
    pendingState = 1;
    record->state = 1;
    // 507dc0 remains the external texture-streamer callback boundary.
    CodeAt<void(const char*, void*, void*, void*)>(0x00507dc0u)(
        record->name, reinterpret_cast<void*>(&CarLoaderCompletion::TextureCallback), record, driver);
    record->streamedPack = file::StreamPackRegistry::FindByNameThenPromote(
        ::nfs::file::StreamPackLoaderState::Texture(), record->name);
    return 1;
}


void CarLoader::LoadSolidPack(CarSolidPack* request, bool source) {
    using Publish = void(const char*, const void*, void*, unsigned);
    if (source) {
        MakeSpaceInCarMemoryPool(0x8000, 0, 1);
        request->state = 1;
        pendingState = 1;
        CodeAt<Publish>(0x00507700u)(request->name,
            reinterpret_cast<const void*>(&CarLoaderCompletion::StreamedSolidCallback), request, NFS_OBJ(carStreamingHeapWord));
        void* const handle = file::StreamPackRegistry::FindByNameThenPromote(
            ::nfs::file::StreamPackLoaderState::Solid(), request->name);
        request->streamedPack = handle;
        if (handle == nullptr) {
            request->state = 2;
            Current().pendingState = 0;
            Current().ServiceLoading();
        }
        return;
    }
    auto* const resource = file::ResourceFile::Create(request->name, 6, 0, 0, 0);
    request->resource = resource;
    const unsigned bytes = static_cast<unsigned>(file::GetSize(request->name));
    unsigned mode = 0;
    if (MakeSpaceInCarMemoryPool(static_cast<int>(bytes), 0, 0) != 0) {
        mode = NFS_OBJ(carStreamingHeapWord);
    }
    mode = (mode & 0xfu) | 0x2000u;
    request->resource->SetAllocation(mode, request->name);
    request->state = 1;
    pendingState = 1;
    request->resource->BeginLoad(
        &CarLoaderCompletion::FileSolidCallback,
        reinterpret_cast<unsigned>(request));
}


void CarLoader::LoadedWheelModels() {
    void* const self = this;
    auto* const car_loader = static_cast<CarLoader*>(self);
    void* sentinel = &car_loader->rides;
    void* node = car_loader->rides.next;
    while (node != sentinel) {
        auto* const link = static_cast<::nfs::world::WheelQueueLinkRuntimePrefix*>(node);
        auto* const rec = link->field_34c;
        if (rec->field_08 == 1) {
            rec->field_08 = 2;
        }
        node = link->links.next;
    }
    car_loader->pendingState = 0;
    this->ServiceLoading();
}

void CarLoader::LoadedWheelTextures() {
    void* const self = this;
    auto* const car_loader = static_cast<CarLoader*>(self);
    void* sentinel = &car_loader->rides;
    void* node = car_loader->rides.next;
    while (node != sentinel) {
        auto* const link = static_cast<::nfs::world::WheelQueueLinkRuntimePrefix*>(node);
        auto* const rec = link->field_34c;
        if (rec->field_0c == 1) {
            rec->field_0c = 2;
            MarkIfOne(rec->wheel_slots[0]);
            MarkIfOne(rec->wheel_slots[1]);
            MarkIfOne(rec->wheel_slots[2]);
            MarkIfOne(rec->wheel_slots[3]);
        }
        if (rec->field_10 == 1) {
            rec->field_10 = 2;
            MarkIfOne(rec->wheel_slots[4]);
            MarkIfOne(rec->wheel_slots[5]);
            MarkIfOne(rec->wheel_slots[6]);
            MarkIfOne(rec->wheel_slots[7]);
        }
        node = link->links.next;
    }
    car_loader->pendingState = 0;
    this->ServiceLoading();
}

int CarLoader::LoadAllWheelModels() {
    void* const self = this;
    auto* const car_loader = static_cast<::nfs::world::CarLoader*>(self);
    void* const head = &car_loader->rides;
    void* items[0x80];
    int count = 0;
    void* link = car_loader->rides.next;
    while (link != head) {
        if (At<void*>(link, 0x08) != nullptr) {
            auto* const wheel_link = static_cast<WheelQueueLinkRuntimePrefix*>(link);
            auto* const wheel_record = wheel_link->field_34c;
            void* const record = wheel_record;
            if (wheel_record->field_08 == 0) {
                wheel_record->field_08 = 1;
                At<int>(link, 0x0c) = 1;
                int index = wheel_record->field_74;
                while (index <= wheel_record->field_78) {
                    void* const word =
                        (&At<void*>(record, 0x20))[index];
                    if (word != nullptr) {
                        items[count] = word;
                        count += 1;
                    }
                    index += 1;
                }
            }
        }
        link = At<void*>(link, 0x00);
    }
    if (count <= 0) {
        return 0;
    }
    void* const owner = ::nfs::file::StreamPackLoaderState::Solid();
    while (::nfs::CodeAt<TryQueueResourceBatch>(0x005087a0u)(
               owner, items, count, Global<void*>(NFS_AT(carStreamingHeapWord)), 1) != 0) {
        if (this->RemoveSomethingFromCarMemoryPool(1) == 0) {
            break;
        }
    }
    car_loader->pendingState = 1;
    ::nfs::CodeAt<QueueResourceBatch>(0x00508ae0u)(items, count,
        CodeAddress<void*>(0x00748ab0u),
                                        nullptr, Global<void*>(NFS_AT(carStreamingHeapWord)));
    return 1;
}

int CarLoader::LoadAllWheelTextures() {
    void* const self = this;
    auto* const car_loader = static_cast<::nfs::world::CarLoader*>(self);
    void* const head = &car_loader->rides;
    void* items[0x80];
    int count = 0;
    void* link = car_loader->rides.next;
    while (link != head) {
        if (At<void*>(link, 0x08) != nullptr) {
            auto* const wheel_link = static_cast<WheelQueueLinkRuntimePrefix*>(link);
            auto* const wheel_record = wheel_link->field_34c;
            if (wheel_record->field_0c == 0) {
                int taken = 0;
                void* wheel = wheel_record->wheel_slots[0];
                if (wheel != nullptr && static_cast<WheelSlotRuntimePrefix*>(wheel)->field_0e == 0) {
                    items[count] = static_cast<WheelSlotRuntimePrefix*>(wheel)->field_08;
                    static_cast<WheelSlotRuntimePrefix*>(wheel)->field_0e = 1;
                    taken = 1;
                }
                wheel = wheel_record->wheel_slots[1];
                if (wheel != nullptr && static_cast<WheelSlotRuntimePrefix*>(wheel)->field_0e == 0) {
                    static_cast<WheelSlotRuntimePrefix*>(wheel)->field_0e = 1;
                    items[taken + count] = static_cast<WheelSlotRuntimePrefix*>(wheel)->field_08;
                    taken += 1;
                }
                wheel = wheel_record->wheel_slots[2];
                if (wheel != nullptr && static_cast<WheelSlotRuntimePrefix*>(wheel)->field_0e == 0) {
                    static_cast<WheelSlotRuntimePrefix*>(wheel)->field_0e = 1;
                    items[taken + count] = static_cast<WheelSlotRuntimePrefix*>(wheel)->field_08;
                    taken += 1;
                }
                wheel = wheel_record->wheel_slots[3];
                if (wheel != nullptr && static_cast<WheelSlotRuntimePrefix*>(wheel)->field_0e == 0) {
                    static_cast<WheelSlotRuntimePrefix*>(wheel)->field_0e = 1;
                    items[taken + count] = static_cast<WheelSlotRuntimePrefix*>(wheel)->field_08;
                    taken += 1;
                }
                wheel_record->field_0c = (taken == 0) ? 2 : 1;
                At<int>(link, 0x0c) = 1;
                count += taken;
            }
            if (wheel_record->field_10 == 0) {
                wheel_record->field_10 = 2;
            }
        }
        link = At<void*>(link, 0x00);
    }
    if (count <= 0) {
        return 0;
    }
    void* const first = Global<void*>(NFS_AT(carStreamingHeapWord));
    void* const owner = ::nfs::file::StreamPackLoaderState::Texture();
    while (::nfs::CodeAt<TryQueueResourceBatch>(0x005087a0u)(
               owner, items, count, Global<void*>(NFS_AT(carStreamingHeapWord)), 1) != 0) {
        if (this->RemoveSomethingFromCarMemoryPool(1) == 0) {
            break;
        }
    }
    car_loader->pendingState = 1;
    ::nfs::CodeAt<QueueResourceBatch>(0x00508b10u)(items, count,
        CodeAddress<void*>(0x00748ac0u),
                                        nullptr, first);
    return 1;
}

int CarLoader::LoadSkin(void* record, int own) {
    void* const self = this;
    auto* const car_loader = static_cast<::nfs::world::CarLoader*>(self);
    void* items[0x57];
    int count;
    if (own != 0) {
        const int selected = At<int>(&static_cast<::nfs::world::LoadedSkin*>(record)->field_20, 0);
        if (static_cast<unsigned>(selected) > 0x57u) {
            std::abort();
        }
        count = CarLoaderPackUsage::CollectPending(
            items, 0x57, reinterpret_cast<CarSkinLayerPointer const*>(
                &At<void*>(record, 0x24)), selected);
        static_cast<::nfs::world::LoadedSkin*>(record)->field_c =
            static_cast<unsigned char>((count == 0) ? 2 : 1);
    } else {
        const int selected = At<int>(&static_cast<::nfs::world::LoadedSkin*>(record)->field_180, 0);
        if (static_cast<unsigned>(selected) > 0x57u) {
            std::abort();
        }
        count = CarLoaderPackUsage::CollectPending(
            items, 0x57, reinterpret_cast<CarSkinLayerPointer const*>(
                &At<void*>(record, 0x184)), selected);
        static_cast<::nfs::world::LoadedSkin*>(record)->field_d =
            static_cast<unsigned char>((count == 0) ? 2 : 1);
    }
    if (count <= 0) {
        return 0;
    }
    void* last = nullptr;
    bool queued = false;
    if (own != 0) {
        queued = true;
    } else {
        const int mode = static_cast<int>(car_loader->loadingMode);
        if (mode == 2) {
            queued = true;
        } else if (mode == 1) {
            last = reinterpret_cast<void*>(7u);
        }
    }
    if (queued) {
        void* const owner = ::nfs::file::StreamPackLoaderState::Texture();
        last = Global<void*>(NFS_AT(carStreamingHeapWord));
        while (::nfs::CodeAt<TryQueueResourceBatch>(0x005087a0u)(
                   owner, items, count, Global<void*>(NFS_AT(carStreamingHeapWord)), 1) != 0) {
            if (this->RemoveSomethingFromCarMemoryPool(1) == 0) {
                break;
            }
        }
    }
    car_loader->pendingState = 1;
    file::StreamEntryRequests::LoadTextures(reinterpret_cast<const unsigned*>(items), count,
        &CarLoaderCompletion::SkinCallback, record,
        __builtin_bit_cast(int, reinterpret_cast<unsigned>(last)));
    return 1;
}

void CarLoader::CompositeSkin(void* link) {
    void* const self = this;
    auto* const car_loader = static_cast<::nfs::world::CarLoader*>(self);
    void* const held = At<void*>(link, 0x08);
    if (At<void*>(held, 0x3c) == nullptr) {
        At<unsigned char>(link, 0x0e) = 1;
        return;
    }
    if (car_loader->loadingMode == 2 &&
        ::nfs::CodeAt<HeapFreeSpace>(0x00464050u)(
            Global<void*>(NFS_AT(carStreamingHeapWord))) < 0x80000 &&
        ::nfs::CodeAt<HeapFreeSpace>(0x00464050u)(
            Global<void*>(NFS_AT(carStreamingHeapWord))) < 0x80000) {
        do {
            if (this->RemoveSomethingFromCarMemoryPool(0) == 0) {
                break;
            }
        } while (::nfs::CodeAt<HeapFreeSpace>(0x00464050u)(
                     Global<void*>(NFS_AT(carStreamingHeapWord))) < 0x80000);
    }
    ::nfs::car::CarSkinCompositor::Compose(At<void*>(link, 0x08));
    At<unsigned char>(link, 0x0e) = 1;
}

}
