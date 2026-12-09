#include "game/world/original_data/objects.h"
#include "game/world/streaming/carloader_internal.h"
#include "game/world/streaming/car_loader_pools.h"
#include "game/file/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/file/archives/stream_pack_entry_residency.h"

namespace nfs::car { void RunPendingLoad_73aa90(void* loader); }

namespace nfs::world {
using namespace carloader_detail;

void CarLoader::ServiceLoading() {
    void* const self = this;
    auto* const car_loader = static_cast<CarLoader*>(self);
    int outstanding = static_cast<int>(static_cast<unsigned>(car_loader->rideCount) -
                                       static_cast<unsigned>(car_loader->referencedRideCount));
    if (outstanding > 0) {
        const int span = static_cast<int>(::nfs::memory::bCountFreeSlots(
            CarLoaderPools::Shared().rideInfos));
        if (span < 0x14) {
            int room = static_cast<int>(0x14u - static_cast<unsigned>(span));
            if (room > outstanding) {
                room = outstanding;
            }
            outstanding = static_cast<int>(static_cast<unsigned>(outstanding) -
                                           static_cast<unsigned>(room));
            this->UnloadUnallocatedRideInfos(outstanding);
        }
    }
    Global<unsigned>(::nfs::world::kCarLoaderContextDepth.Address()) += 1u;
    const int chosen = Global<int>(NFS_AT(defaultStreamingPriority));
    Global<int>(NFS_AT(defaultStreamingPriority)) = 4;
    if (this->LoadAllWheelModels() != 0) {
        Global<unsigned>(::nfs::world::kCarLoaderContextDepth.Address()) -= 1u;
        Global<int>(NFS_AT(defaultStreamingPriority)) = chosen;
        return;
    }
    if (this->LoadAllWheelTextures() != 0) {
        Global<unsigned>(::nfs::world::kCarLoaderContextDepth.Address()) -= 1u;
        Global<int>(NFS_AT(defaultStreamingPriority)) = chosen;
        return;
    }
    if (LoadAllTexturesFromPack(
            reinterpret_cast<void*>(NFS_AT(rdata_008A869C)), 1) != 0) {
        Global<unsigned>(::nfs::world::kCarLoaderContextDepth.Address()) -= 1u;
        Global<int>(NFS_AT(defaultStreamingPriority)) = chosen;
        return;
    }
    Link* const head =
        reinterpret_cast<Link*>(&car_loader->rides);
    for (Link* node = head->next; node != head; node = node->next) {
        if (static_cast<int>(reinterpret_cast<::nfs::world::LoadedRideInfo*>(node)->reference_count) <= 0) {
            continue;
        }
        if (reinterpret_cast<::nfs::world::LoadedRideInfo*>(node)->load_state == 2) {
            continue;
        }
        const bool seeded = reinterpret_cast<::nfs::world::LoadedRideInfo*>(node)->seeded != 0;
        reinterpret_cast<::nfs::world::LoadedRideInfo*>(node)->load_state = 1;
        if (!seeded) {
            reinterpret_cast<::nfs::world::LoadedRideInfo*>(node)->seeded = 1;
        }
        void* const request = reinterpret_cast<::nfs::world::LoadedRideInfo*>(node)->loaded_car;
        void* const source = At<void*>(request, 0x1c);
        if (At<unsigned char>(source, 0x16) == 0) {
            const unsigned row = At<unsigned>(request, 0x8) * 0xd0u;
            unsigned char* const table = Global<unsigned char*>(NFS_AT(bss_009B09D8));
            const int state = At<int>(table + row, 0x94);
            this->LoadSolidPack(static_cast<CarSolidPack*>(source), (state != 2 ? 1 : 0) != 0);
            Global<unsigned>(::nfs::world::kCarLoaderContextDepth.Address()) -= 1u;
            Global<int>(NFS_AT(defaultStreamingPriority)) = chosen;
            return;
        }
        if (At<int>(request, 0x18) == 0) {
            if (CarLoader::LoadCar(this, static_cast<CarLoadRequest*>(request)) != 0) {
                Global<unsigned>(::nfs::world::kCarLoaderContextDepth.Address()) -= 1u;
                Global<int>(NFS_AT(defaultStreamingPriority)) = chosen;
                return;
            }
        }
        void* const entry = reinterpret_cast<::nfs::world::LoadedRideInfo*>(node)->loaded_skin;
        if (static_cast<::nfs::world::LoadedSkin*>(entry)->field_c == 0) {
            void* const record = At<void*>(entry, 0x18);
            if (static_cast<::nfs::world::WheelSlotRuntimePrefix*>(record)->field_0e == 0) {
                if (this->LoadTexturePack(static_cast<CarTexturePack*>(record), (1) != 0) != 0) {
                    Global<unsigned>(::nfs::world::kCarLoaderContextDepth.Address()) -= 1u;
                    Global<int>(NFS_AT(defaultStreamingPriority)) = chosen;
                    return;
                }
            }
            if (this->LoadSkin(entry, 1) != 0) {
                Global<unsigned>(::nfs::world::kCarLoaderContextDepth.Address()) -= 1u;
                Global<int>(NFS_AT(defaultStreamingPriority)) = chosen;
                return;
            }
        }
        if (static_cast<::nfs::world::LoadedSkin*>(entry)->field_d == 0) {
            if (car_loader->loadingMode == 0) {
                this->UnloadAllSkinTemporaries();
            }
            void* const held = At<void*>(entry, 0x1c);
            if (held != nullptr && static_cast<::nfs::world::WheelSlotRuntimePrefix*>(held)->field_0e == 0) {
                this->LoadTexturePack(static_cast<CarTexturePack*>(At<void*>(entry, 0x1c)), (car_loader->loadingMode == 2 ? 1 : 0) != 0);
                Global<unsigned>(::nfs::world::kCarLoaderContextDepth.Address()) -= 1u;
                Global<int>(NFS_AT(defaultStreamingPriority)) = chosen;
                return;
            }
            if (this->LoadSkin(entry, 0) != 0) {
                Global<unsigned>(::nfs::world::kCarLoaderContextDepth.Address()) -= 1u;
                Global<int>(NFS_AT(defaultStreamingPriority)) = chosen;
                return;
            }
        }
        if (static_cast<::nfs::world::LoadedSkin*>(entry)->field_e == 0) {
            this->CompositeSkin(entry);
        }
        if (car_loader->loadingMode != 0 && static_cast<::nfs::world::LoadedSkin*>(entry)->field_d == 2 &&
            static_cast<::nfs::world::LoadedSkin*>(entry)->field_e != 0) {
            void** const handles =
                reinterpret_cast<void**>(static_cast<unsigned char*>(entry) +
                                         0x184);
            const int count = At<int>(&static_cast<::nfs::world::LoadedSkin*>(entry)->field_180, 0);
            if (static_cast<unsigned>(count) > 0x57u) {
                std::abort();
            }
            if (count > 0) {
                void** walk = handles;
                int left = count;
                do {
                    void* const handle = *walk;
                    if (handle != nullptr) {
                        --static_cast<::nfs::world::WheelSlotRuntimePrefix*>(handle)->field_0c;
                    }
                    walk += 1;
                    left -= 1;
                } while (left != 0);
            }
            unsigned scratch[kScratchSlots];
            const int remaining = At<int>(&static_cast<::nfs::world::LoadedSkin*>(entry)->field_180, 0);
            if (static_cast<unsigned>(remaining) > 0x57u) {
                std::abort();
            }
            const int packed = ReleaseUnusedSkinLayers(
                scratch, handles, remaining);
            ::nfs::StoreWord(&static_cast<::nfs::world::LoadedSkin*>(entry)->field_180, 0, 0u);
            if (packed != 0) {
                ::nfs::file::StreamPackEntryResidency::ReleaseTextureReferences(scratch, packed);
            }
            void* const own = At<void*>(entry, 0x1c);
            if (own != nullptr) {
                --static_cast<::nfs::world::WheelSlotRuntimePrefix*>(own)->field_0c;
                asm volatile("" ::: "memory");
                DropTexturePackIfUnused(static_cast<CarTexturePack*>(At<void*>(entry, 0x1c)));
                At<void*>(entry, 0x1c) = nullptr;
            }
        }
        reinterpret_cast<::nfs::world::LoadedRideInfo*>(node)->load_state = 2;
    }
    if (car_loader->completion != nullptr) {
        car_loader->pendingState = 2u;
        ::nfs::file::DeferredFileCallbackQueue::Enqueue(
            reinterpret_cast<::nfs::file::DeferredFileCallback*>(&::nfs::car::RunPendingLoad_73aa90),
            reinterpret_cast<unsigned>(self));
    }
    Global<unsigned>(::nfs::world::kCarLoaderContextDepth.Address()) -= 1u;
    Global<int>(NFS_AT(defaultStreamingPriority)) = chosen;
}

void CarLoader::RunPendingLoad() {
    void* const loader = this;
    auto* const carloader = static_cast<::nfs::world::CarLoader*>(loader);
    const unsigned state = carloader->pendingState;
    carloader->pendingState = 0u;
    if (state == 1) {
        this->ServiceLoading();
        return;
    }
    auto* const callback =
        reinterpret_cast<LoadCompletion*>(carloader->completion);
    carloader->completion = nullptr;
    callback(carloader->completionContext);
}

}
