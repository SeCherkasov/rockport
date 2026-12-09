#include "game/file/archives/resource_file.h"
#include "game/world/streaming/car_streaming_heap_word.h"
#include "game/world/roads/trackstreamer.h"
#include "game/file/archives/stream_pack_loader_state.h"
#include "platform/debug_break.h"
#include "game/world/render/render_info_refresh.h"
#include "game/file/archives/stream_pack_entry_residency.h"
#include "game/file/archives/stream_pack_lifetime.h"
#include "game/world/streaming/car_loaded_resource_state.h"
#include "game/world/streaming/track_streaming_completion.h"
#include "game/world/streaming/track_streamer_region.h"
#include "game/render/textures/replacement_texture_tables.h"
#include "game/world/streaming/carloader_internal.h"
#include "game/world/streaming/car_loader_pools.h"

namespace nfs::world {
using namespace carloader_detail;

int CarLoader::MakeSpaceInCarMemoryPool(int wanted, int wantedTotal, char settle) {
    int total = wantedTotal;
    if (total == 0) {
        total = wanted;
    }
    int free_bytes = TotalFree();
    int largest = LargestFree();
    if (free_bytes < total || largest < wanted) {
        while (this->RemoveSomethingFromCarMemoryPool(1) != 0) {
            free_bytes = TotalFree();
            largest = LargestFree();
            if (free_bytes >= total && largest >= wanted) {
                break;
            }
        }
    }
    if (free_bytes < total || largest < wanted) {
        return 0;
    }
    if (settle != 0) {
        const unsigned pool = PoolWord();
        unsigned smallest = 0;
        for (int pass = 0; pass < 2; ++pass) {
            auto* const loader = pass == 1 ? file::StreamPackLoaderState::Solid()
                                          : file::StreamPackLoaderState::Texture();
            unsigned char* const head =
                ::nfs::Opaque(reinterpret_cast<unsigned char*>(&loader->packs));
            unsigned char* node = *reinterpret_cast<unsigned char**>(head);
            while (node != head) {
                const unsigned block = At<unsigned>(node, 0x1c);
                if (block != 0 &&
                    ::nfs::CodeAt<AllocationPool>(0x00460b00u)(block) == pool &&
                    (smallest == 0 || At<unsigned>(node, 0x1c) < smallest)) {
                    smallest = At<unsigned>(node, 0x1c);
                }
                node = *reinterpret_cast<unsigned char**>(node);
            }
        }
        ::nfs::Keep(smallest);
        void* const probe = ::nfs::memory::HeapAlloc(
            static_cast<unsigned>(wanted), (PoolWord() & 0xfu) | 0x2040u);
        ::nfs::memory::HeapFree(probe);
    }
    return 1;
}

int CarLoader::UnloadSolidPack(CarSolidPack* record) {
    if (record->references != 0) return 0;
    if (record->state == 2) {
        auto* const resource = record->resource;
        if (resource != nullptr) {
            file::ResourceFile::Unload(resource);
            record->resource = nullptr;
        } else {
            file::StreamPackLifetime::ReleaseSolid(record->name);
        }
    }
    void* const previous = record->link.previous;
    void* const next = record->link.next;
    At<void*>(previous, 0) = next;
    At<void*>(next, 4) = previous;
    CarSolidPack::ReleaseName(record);
    CarLoaderPools::Shared().solidPacks->ReleaseObject(record);
    return 1;
}


int CarLoader::DropSlotRecord(void* slot) {
    if (At<int>(slot, 0x18) == 2) {
        unsigned char* const table = Global<unsigned char*>(NFS_AT(bss_009B09D8));
        unsigned char* const entry = table + At<int>(slot, 0x08) * 0xd0;
        if (At<int>(entry, 0x94) != 2) {
            unsigned described[0x320];
            void* const what = ::nfs::CodeAt<DescribeCar>(0x00752b60u)(
                slot, described, 0x320);
            ::nfs::CodeAt<ReportCar>(0x00501800u)(described, what);
        }
    }
    void* const record = At<void*>(slot, 0x1c);
    At<unsigned short>(record, 0x14) -= 1;
    this->UnloadSolidPack(static_cast<CarSolidPack*>(At<void*>(slot, 0x1c)));
    At<void*>(slot, 0x1c) = nullptr;
    return 1;
}

int CarLoader::UnloadSkinTemporaries(void* record, int force) {
    if (!(static_cast<::nfs::world::LoadedSkin*>(record)->field_d == 2 &&
          static_cast<::nfs::world::LoadedSkin*>(record)->field_e != 0)) {
        if (force == 0) {
            return 0;
        }
    }
    int answer = 0;
    const int count = At<int>(&static_cast<::nfs::world::LoadedSkin*>(record)->field_180, 0);
    if (static_cast<unsigned>(count) > 0x57u) {
        std::abort();
    }
    if (count > 0) {
        void** item = &At<void*>(record, 0x184);
        for (int left = count; left != 0; --left, ++item) {
            if (*item != nullptr) {
                --static_cast<::nfs::world::WheelSlotRuntimePrefix*>(*item)->field_0c;
            }
        }
    }
    unsigned scratch[0x57];
    __asm__ __volatile__("" : : : "memory");
    const int pack_count = At<int>(&static_cast<::nfs::world::LoadedSkin*>(record)->field_180, 0);
    if (static_cast<unsigned>(pack_count) > 0x57u) {
        std::abort();
    }
    const int built = ReleaseUnusedSkinLayers(
        scratch, &At<void*>(record, 0x184), pack_count);
    ::nfs::StoreWord(&static_cast<::nfs::world::LoadedSkin*>(record)->field_180, 0, 0u);
    if (built != 0) {
        ::nfs::file::StreamPackEntryResidency::ReleaseTextureReferences(scratch, built);
        answer = 1;
    }
    if (At<void*>(record, 0x1c) != nullptr) {
        --static_cast<::nfs::world::WheelSlotRuntimePrefix*>(At<void*>(record, 0x1c))->field_0c;
        DropTexturePackIfUnused(static_cast<CarTexturePack*>(At<void*>(record, 0x1c)));
        At<void*>(record, 0x1c) = nullptr;
        ++answer;
    }
    return answer;
}

void CarLoader::UnloadAllSkinTemporaries() {
    void* const self = this;
    auto* const car_loader = static_cast<::nfs::world::CarLoader*>(self);
    void* node = car_loader->rides.next;
    if (node == static_cast<unsigned char*>(self) + 0x58) {
        return;
    }
    unsigned scratch[0x57];
    do {
        void* const record = At<void*>(node, 0x350);
        if (static_cast<::nfs::world::LoadedSkin*>(record)->field_c == 2 &&
            static_cast<::nfs::world::LoadedSkin*>(record)->field_d == 2 &&
            static_cast<::nfs::world::LoadedSkin*>(record)->field_e != 0) {
            const int count = At<int>(&static_cast<::nfs::world::LoadedSkin*>(record)->field_180, 0);
            if (static_cast<unsigned>(count) > 0x57u) {
                std::abort();
            }
            if (count > 0) {
                void** entry = &At<void*>(record, 0x184);
                int left = count;
                do {
                    if (*entry != nullptr) {
                        static_cast<::nfs::world::WheelSlotRuntimePrefix*>(*entry)->field_0c -= 1;
                    }
                    entry += 1;
                    left -= 1;
                } while (left != 0);
            }
            __asm__ __volatile__("" : : : "memory");
            const int pack_count = At<int>(&static_cast<::nfs::world::LoadedSkin*>(record)->field_180, 0);
            if (static_cast<unsigned>(pack_count) > 0x57u) {
                std::abort();
            }
            const int released = ReleaseUnusedSkinLayers(
                scratch, &At<void*>(record, 0x184), pack_count);
            ::nfs::StoreWord(&static_cast<::nfs::world::LoadedSkin*>(record)->field_180, 0, 0u);
            if (released != 0) {
                ::nfs::file::StreamPackEntryResidency::ReleaseTextureReferences(scratch, released);
            }
            if (At<void*>(record, 0x1c) != nullptr) {
                static_cast<::nfs::world::WheelSlotRuntimePrefix*>(At<void*>(record, 0x1c))->field_0c -= 1;
                DropTexturePackIfUnused(static_cast<CarTexturePack*>(At<void*>(record, 0x1c)));
                At<void*>(record, 0x1c) = nullptr;
            }
        } else if (At<unsigned>(node, 0x08) == 0 &&
                   static_cast<::nfs::world::LoadedSkin*>(record)->field_d == 2) {
            this->UnloadSkinTemporaries(record, 1);
        }
        node = At<void*>(node, 0x00);
    } while (node != static_cast<unsigned char*>(self) + 0x58);
}

bool CarLoader::MakeSpaceInPool(unsigned wanted) {
    void* const self = this;
    auto* const car_loader = static_cast<::nfs::world::CarLoader*>(self);
    while (car_loader->pendingState != 0) {
        ::nfs::file::ResourceLoading::Service();
    }
    return this->MakeSpaceInCarMemoryPool(static_cast<int>(wanted), 0, 0) != 0;
}

int CarLoader::UnloadWheel(void* record) {
    using ReportWheel = void(void* subject, int what);
    auto* const wheel_record = static_cast<WheelLoadedRecordRuntimePrefix*>(record);
    void* wheel = wheel_record->wheel_slots[0];
    if (wheel != nullptr) {
        static_cast<WheelSlotRuntimePrefix*>(wheel)->field_0c -= 1;
    }
    wheel = wheel_record->wheel_slots[1];
    if (wheel != nullptr) {
        static_cast<WheelSlotRuntimePrefix*>(wheel)->field_0c -= 1;
    }
    wheel = wheel_record->wheel_slots[2];
    if (wheel != nullptr) {
        static_cast<WheelSlotRuntimePrefix*>(wheel)->field_0c -= 1;
    }
    wheel = wheel_record->wheel_slots[3];
    if (wheel != nullptr) {
        static_cast<WheelSlotRuntimePrefix*>(wheel)->field_0c -= 1;
    }
    unsigned scratch[0x80];
    const int packed = ReleaseUnusedSkinLayers(
        scratch, &wheel_record->wheel_slots[0], 4);
    if (packed != 0) {
        ::nfs::file::StreamPackEntryResidency::ReleaseTextureReferences(scratch, packed);
    }
    if (wheel_record->field_08 == 2) {
        ::nfs::CodeAt<ReportWheel>(0x00501800u)(
            &At<unsigned char>(record, 0x20), 5);
    }
    return 1;
}

int CarLoader::UnloadSkinPerms(void* record) {
    int count = At<int>(&static_cast<::nfs::world::LoadedSkin*>(record)->field_20, 0);
    if (static_cast<unsigned>(count) > 0x57u) {
        std::abort();
    }
    if (count > 0) {
        void** entry = &At<void*>(record, 0x24);
        do {
            if (*entry != nullptr) {
                static_cast<::nfs::world::WheelSlotRuntimePrefix*>(*entry)->field_0c -= 1;
            }
            entry += 1;
            count -= 1;
        } while (count != 0);
    }
    unsigned scratch[0x57];
    asm volatile("" ::: "memory");
    const int pack_count = At<int>(&static_cast<::nfs::world::LoadedSkin*>(record)->field_20, 0);
    if (static_cast<unsigned>(pack_count) > 0x57u) {
        std::abort();
    }
    const int packed = ReleaseUnusedSkinLayers(
        scratch, &At<void*>(record, 0x24), pack_count);
    if (packed == 0) {
        return 0;
    }
    ::nfs::file::StreamPackEntryResidency::ReleaseTextureReferences(scratch, packed);
    ::nfs::StoreWord(&static_cast<::nfs::world::LoadedSkin*>(record)->field_20, 0, 0u);
    return 1;
}

int CarLoader::ReleaseRecordAndHandle(void* record) {
    this->UnloadSkinTemporaries(record, 1);
    this->UnloadSkinPerms(record);
    static_cast<::nfs::world::WheelSlotRuntimePrefix*>(At<void*>(record, 0x18))->field_0c -= 1;
    DropTexturePackIfUnused(static_cast<CarTexturePack*>(At<void*>(record, 0x18)));
    At<void*>(record, 0x18) = nullptr;
    return 1;
}

int CarLoader::UnloadRideInfo(void* link, int ask) {
    void* const self = this;
    auto* const car_loader = static_cast<::nfs::world::CarLoader*>(self);
    if (static_cast<int>(static_cast<::nfs::world::LoadedRideInfo*>(link)->reference_count) > 0 ||
        car_loader->pendingState == 1u) {
        return 0;
    }
    auto* const ride = static_cast<::nfs::world::LoadedRideInfo*>(link);
    auto* const wheel = static_cast<WheelLoadedRecordRuntimePrefix*>(ride->loaded_wheel);
    auto* const skin = static_cast<::nfs::world::LoadedSkin*>(ride->loaded_skin);
    if ((ride->loaded_car != nullptr && At<unsigned>(ride->loaded_car, 0x18) == 1u) ||
        (wheel != nullptr &&
         (wheel->field_08 == 1 || wheel->field_0c == 1 || wheel->field_10 == 1)) ||
        (skin != nullptr && (skin->field_c == 1 || skin->field_d == 1))) {
        return 0;
    }
    void* const record = static_cast<::nfs::world::LoadedRideInfo*>(link)->loaded_skin;
    if (record != nullptr && static_cast<::nfs::world::LoadedSkin*>(record)->field_c == 2 &&
        static_cast<::nfs::world::LoadedSkin*>(record)->field_d == 2 &&
        static_cast<::nfs::world::LoadedSkin*>(record)->field_e != 0 &&
        static_cast<::nfs::world::LoadedSkin*>(record)->field_d == 2 &&
        static_cast<::nfs::world::LoadedSkin*>(record)->field_e != 0) {
        int left = At<int>(&static_cast<::nfs::world::LoadedSkin*>(record)->field_180, 0);
        if (static_cast<unsigned>(left) > 0x57u) {
            std::abort();
        }
        if (left > 0) {
            void** entry = &At<void*>(record, 0x184);
            do {
                if (*entry != nullptr) {
                    static_cast<::nfs::world::WheelSlotRuntimePrefix*>(*entry)->field_0c -= 1;
                }
                entry += 1;
                left -= 1;
            } while (left != 0);
        }
        unsigned scratch[0x57];
        asm volatile("" ::: "memory");
        const int pack_count = At<int>(&static_cast<::nfs::world::LoadedSkin*>(record)->field_180, 0);
        if (static_cast<unsigned>(pack_count) > 0x57u) {
            std::abort();
        }
        const int packed = ReleaseUnusedSkinLayers(
            scratch, &At<void*>(record, 0x184),
            pack_count);
        ::nfs::StoreWord(&static_cast<::nfs::world::LoadedSkin*>(record)->field_180, 0, 0u);
        if (packed != 0) {
            ::nfs::file::StreamPackEntryResidency::ReleaseTextureReferences(scratch, packed);
        }
        if (At<void*>(record, 0x1c) != nullptr) {
            static_cast<::nfs::world::WheelSlotRuntimePrefix*>(At<void*>(record, 0x1c))->field_0c -= 1;
            asm volatile("" ::: "memory");
            DropTexturePackIfUnused(static_cast<CarTexturePack*>(At<void*>(record, 0x1c)));
            At<void*>(record, 0x1c) = nullptr;
        }
    }
    if (ask != 0 && CarLoadedResourceState::IsComplete(
                        static_cast<const CarLoadedResourceLinks*>(link)) != 0) {
        return 0;
    }
    void* const parts = static_cast<::nfs::world::LoadedRideInfo*>(link)->loaded_skin;
    this->UnloadSkinTemporaries(parts, 1);
    this->UnloadSkinPerms(parts);
    static_cast<::nfs::world::WheelSlotRuntimePrefix*>(At<void*>(parts, 0x18))->field_0c -= 1;
    asm volatile("" ::: "memory");
    DropTexturePackIfUnused(static_cast<CarTexturePack*>(At<void*>(parts, 0x18)));
    At<void*>(parts, 0x18) = nullptr;
    this->UnloadWheel(static_cast<WheelQueueLinkRuntimePrefix*>(link)->field_34c);
    this->DropSlotRecord(static_cast<::nfs::world::LoadedRideInfo*>(link)->loaded_car);
    void* const next = static_cast<::nfs::world::LoadedRideInfo*>(link)->next;
    void* const previous = static_cast<::nfs::world::LoadedRideInfo*>(link)->previous;
    At<void*>(previous, 0x00) = next;
    At<void*>(next, 0x04) = previous;
    CarLoaderPools::Shared().rideInfos->ReleaseObject(link);
    At<unsigned>(&car_loader->rideCount, 0) -= 1u;
    At<unsigned>(&car_loader->releaseSerial, 0) += 1u;
    return 1;
}

void CarLoader::ReleaseEveryEntry() {
    void* const self = this;
    auto* const car_loader = static_cast<::nfs::world::CarLoader*>(self);
    void* const head = &car_loader->rides;
    void* link = car_loader->rides.next;
    while (link != head) {
        void* const next = At<void*>(link, 0x00);
        this->UnloadRideInfo(link, 1);
        link = next;
    }
}

int CarLoader::RemoveSomethingFromCarMemoryPool(int deeper) {
    void* const self = this;
    auto* const car_loader = static_cast<::nfs::world::CarLoader*>(self);
    void* const head = &car_loader->rides;
    void* link = car_loader->rides.next;
    while (link != head) {
        if (this->UnloadRideInfo(link, 0) != 0) {
            return 1;
        }
        link = At<void*>(link, 0x00);
    }
    if (static_cast<unsigned char>(deeper) == 0) {
        return 0;
    }
    int held = car_loader->heldBlockCount;
    if (static_cast<unsigned>(held) > 0x10u) {
        std::abort();
    }
    if (held != 0) {
        held -= 1;
        car_loader->heldBlockCount = held;
        ::nfs::memory::HeapFree(
            car_loader->heldBlocks[held]);
        At<unsigned>(&car_loader->releaseSerial, 0) += 1u;
        return 1;
    }
    for (int pass = 0; pass < 2; ++pass) {
        link = car_loader->rides.next;
        while (link != head) {
            if (At<void*>(link, 0x10) == nullptr || pass == 1) {
                void* const record = At<void*>(link, 0x350);
                if (static_cast<::nfs::world::LoadedSkin*>(record)->field_c == 2 &&
                    this->UnloadSkinPerms(record) != 0) {
                    if (car_loader->loadingMode == 0) {
                        ::nfs::platform::BreakIntoDebugger();
                    }
                    ::nfs::render::ReplacementTextureTables::Rebase();
                    RenderInfoRefresh::RefreshMatchingLoaded(__builtin_bit_cast(
                        int, reinterpret_cast<unsigned>(
                            At<void*>(At<void*>(record, 0x08), 0x00))));
                    return 1;
                }
            }
            link = At<void*>(link, 0x00);
        }
    }
    this->PrintMemoryUsage(0);
    ::nfs::platform::BreakIntoDebugger();
    return 0;
}

void CarLoader::UnloadEverything() {
    void* const self = this;
    auto* const car_loader = static_cast<CarLoader*>(self);
    void* const head = &car_loader->rides;
    void* last = nullptr;
    void* link = car_loader->rides.next;
    while (link != head) {
        int age = static_cast<int>(static_cast<::nfs::world::LoadedRideInfo*>(link)->reference_count);
        if (age > 0) {
            age -= 1;
            static_cast<::nfs::world::LoadedRideInfo*>(link)->reference_count = static_cast<unsigned>(age);
            if (age == 0) {
                ::nfs::StoreWord<unsigned>(&car_loader->referencedRideCount, 0,
                    static_cast<unsigned>(car_loader->referencedRideCount) - 1u);
            }
        }
        if (static_cast<::nfs::world::LoadedRideInfo*>(link)->field_10 != 0u) {
            last = link;
        }
        link = At<void*>(link, 0x00);
    }
    if (last != nullptr) {
        void* const next = At<void*>(last, 0x00);
        void* const previous = At<void*>(last, 0x04);
        At<void*>(previous, 0x00) = next;
        At<void*>(next, 0x04) = previous;
        void* const back = car_loader->rides.previous;
        At<void*>(back, 0x00) = last;
        car_loader->rides.previous = last;
        At<void*>(last, 0x04) = back;
        At<void*>(last, 0x00) = head;
    }
    __asm__ __volatile__("" : : : "memory");
    while (car_loader->pendingState != 0) {
        ::nfs::file::ResourceLoading::Service();
    }
    __asm__ __volatile__("" : : : "memory");
    link = car_loader->rides.next;
    while (link != head) {
        void* const next = At<void*>(link, 0x00);
        this->UnloadRideInfo(link, 1);
        link = next;
    }
}

void CarLoader::UnloadUnallocatedRideInfos(int allowed) {
    void* const self = this;
    auto* const carloader = static_cast<::nfs::world::CarLoader*>(self);
    while (carloader->rideCount - carloader->referencedRideCount >= allowed) {
        if (this->RemoveSomethingFromCarMemoryPool(0) == 0) {
            break;
        }
    }
}

void CarLoader::SetMemoryPoolSize(int wanted) {
    void* const self = this;
    auto* const car_loader = static_cast<::nfs::world::CarLoader*>(self);
    if (wanted < 0) {
        return;
    }
    if (car_loader->poolBytes == wanted) {
        return;
    }
    if (car_loader->poolBytes != 0) {
        if (static_cast<unsigned>(car_loader->heldBlockCount) > 0x10u) {
            std::abort();
        }
        if (car_loader->heldBlockCount > 0) {
            int index = 0;
            do {
                if (static_cast<unsigned>(car_loader->heldBlockCount) > 0x10u) {
                    std::abort();
                }
                ::nfs::memory::HeapFree(
                    car_loader->heldBlocks[index]);
                index += 1;
            } while (index < car_loader->heldBlockCount);
        }
        car_loader->heldBlockCount = 0;
        while (car_loader->rideCount - car_loader->referencedRideCount >= 0) {
            if (this->RemoveSomethingFromCarMemoryPool(0) == 0) {
                break;
            }
        }
        if (car_loader->rides.next != &car_loader->rides) {
            return;
        }
        ::nfs::CodeAt<DestroyHeap>(0x00465280u)(Global<void*>(NFS_AT(carStreamingHeapWord)));
        ::nfs::memory::HeapFree(car_loader->poolStorage);
        car_loader->poolStorage = nullptr;
        car_loader->poolBytes = 0;
    }
    if (wanted == 0) {
        return;
    }
    void* const tracker = &::nfs::world::TrackStreamer::Current();
    ::nfs::world::FlushTrackHibernatingSections(
        static_cast<::nfs::world::TrackStreamer*>(tracker));
    ::nfs::world::MakeTrackStreamingSpace(
        static_cast<::nfs::world::TrackStreamer*>(tracker), __builtin_bit_cast(int, wanted), 1u);
    car_loader->poolStorage =
        ::nfs::CodeAt<AllocatePoolMemory>(0x00465a70u)(wanted, 7);
    if (car_loader->poolStorage == nullptr) {
        return;
    }
    car_loader->poolBytes = wanted;
    void* const from = ::nfs::CodeAt<ChooseHeap>(0x00460a10u)();
    Global<void*>(NFS_AT(carStreamingHeapWord)) = from;
    ::nfs::CodeAt<ConstructHeap>(0x00465240u)(
        from, car_loader->poolStorage, car_loader->poolBytes,
        reinterpret_cast<const char*>(NFS_AT(rdata_008B5220)));
    ::nfs::CodeAt<SelectHeap>(0x00460a70u)(Global<void*>(NFS_AT(carStreamingHeapWord)), 0);
    ::nfs::CodeAt<SelectHeap>(0x00460a90u)(Global<void*>(NFS_AT(carStreamingHeapWord)), 1);
    car_loader->heldBlockCount = 0;
}

}
