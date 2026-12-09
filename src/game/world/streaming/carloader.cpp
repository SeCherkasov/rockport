#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "game/world/original_data/world_object_slots.h"
#include "game/car/render/car_render_record_catalog.h"
#include "game/world/streaming/car_streaming_heap_word.h"
#include "game/world/streaming/carloader_internal.h"
#include "game/memory/runtime_memory.h"
#include "game/runtime/exit_registry.h"
#include "core/hook.h"

namespace nfs::stl {
void NFS_THISCALL Drain_74c720(void* self);
void NFS_THISCALL Drain_74c760(void* self);
}

namespace nfs::world {
using namespace carloader_detail;

CarSolidPack* CarLoader::FindLoadedSolidPack(const char* name) {
    void* const end = &solidPacks;
    for (auto* pack = static_cast<CarSolidPack*>(solidPacks.next); pack != end;
         pack = static_cast<CarSolidPack*>(pack->link.next)) {
        if (str::Compare(pack->name, name) == 0) return pack;
    }
    return nullptr;
}


CarTexturePack* CarLoader::FindLoadedTexturePack(const char* name) {
    void* const end = &texturePacks;
    for (auto* pack = static_cast<CarTexturePack*>(texturePacks.next); pack != end;
         pack = static_cast<CarTexturePack*>(pack->link.next)) {
        if (str::Compare(pack->name, name) == 0) return pack;
    }
    return nullptr;
}


void CarLoader::PrintMemoryUsage(int) {
    void* const self = this;
    auto* const car_loader = static_cast<::nfs::world::CarLoader*>(self);
    const long double now = ::nfs::world::FrameBudget_65c770();
    if (now - NFS_OBJ(bss_009B37A4) < Constant(NFS_AT(earlySharedFloat2p5))) {
        return;
    }
    NFS_OBJ(bss_009B37A4) =
        static_cast<float>(::nfs::world::FrameBudget_65c770());
    void* table[0x300];
    unsigned char tally[0x400];
    void* scratch[0x100];
    const int count = ::nfs::CodeAt<CollectAllocations>(0x004646f0u)(
        NFS_OBJ(carStreamingHeapWord), table, 0xc00);
    ::nfs::ZeroWordsBlock(tally, 0x100u);
    unsigned char* const marks = ::nfs::Opaque(tally);
    void* const sentinel = &car_loader->rides;
    for (void* node = car_loader->rides.previous; node != sentinel;
         node = At<void*>(node, 4u)) {
        int gathered = ::nfs::CodeAt<GatherAllocations>(0x00753250u)(
            self, At<int>(node, 0x348u), scratch, 0);
        gathered = ::nfs::CodeAt<GatherAllocations>(0x00748700u)(
            self, At<int>(node, 0x350u), scratch, gathered);
        gathered = ::nfs::CodeAt<GatherAllocations>(0x007485b0u)(
            self, At<int>(node, 0x34cu), scratch, gathered);
        for (int index = 0; index < gathered; ++index) {
            void* const entry = scratch[index];
            ::nfs::memory::bGetMallocSize(entry);
            for (int slot = 0; slot < count; ++slot) {
                if (table[slot] == entry) {
                    ++marks[slot];
                    break;
                }
            }
        }
        // The original third outgoing word is not read by the cost routine.
        const unsigned unusedMode = *reinterpret_cast<const volatile unsigned*>(
            reinterpret_cast<const unsigned char*>(car_loader) + 0x10);
        (void)unusedMode;
        ::nfs::car::CarRenderRecordCatalog::ResourceCost(
            At<int>(node, 0x1cu), At<void*>(node, 0x18u) != nullptr ? 1 : 0);
    }
    const int named = car_loader->heldBlockCount;
    if (static_cast<unsigned>(named) > 0x10u) {
        std::abort();
    }
    void** const names = car_loader->heldBlocks;
    for (int slot = 0; slot < count; ++slot) {
        void* const entry = table[slot];
        for (int index = 0; index < named; ++index) {
            if (names[index] == entry) {
                marks[slot] = 1;
            }
        }
    }
}

void CarLoader::SetLoadingMode(unsigned mode, unsigned option) {
    void* const self = this;
    auto* const carloader = static_cast<::nfs::world::CarLoader*>(self);
    const unsigned empty = mode == 0 ? 1u : 0u;
    carloader->loadingMode = mode;
    carloader->unk_10 = option;
    carloader->modeIsZero = empty;
}

int CarLoader::ReleaseRideInfo(void* block) {
    void* const self = this;
    if (--At<unsigned>(block, 0x8) != 0u) {
        return 0;
    }
    auto* const carloader = static_cast<::nfs::world::CarLoader*>(self);
    ::nfs::StoreWord(self, offsetof(::nfs::world::CarLoader, referencedRideCount),
                     static_cast<unsigned>(carloader->referencedRideCount) - 1u);
    return 1;
}

CarLoader* CarLoader::Construct(void* storage) {
    auto* const loader = ::new (storage) CarLoader;
    loader->Initialize();
    return loader;
}

void CarLoader::Initialize() {
    void* const self = this;
    auto* const loader = static_cast<CarLoader*>(self);
    EmptyHead(loader->solidPacks.next, loader->solidPacks.previous);
    EmptyHead(loader->texturePacks.next, loader->texturePacks.previous);
    EmptyHead(loader->unk_38.next, loader->unk_38.previous);
    EmptyHead(loader->unk_40.next, loader->unk_40.previous);
    EmptyHead(loader->unk_48.next, loader->unk_48.previous);
    EmptyHead(loader->unk_50.next, loader->unk_50.previous);
    EmptyHead(loader->rides.next, loader->rides.previous);
    loader->pendingState = 0u;
    loader->loadingMode = 0u;
    loader->modeIsZero = 0u;
    loader->unk_10 = 0u;
    ::nfs::StoreWord(self, offsetof(CarLoader, unk_18), 0u);
    loader->rideCount = 0;
    loader->referencedRideCount = 0;
    loader->releaseSerial = 0;
    loader->completion = nullptr;
    loader->poolStorage = nullptr;
    loader->poolBytes = 0;
    loader->heldBlockCount = 0;
    loader->usedTextureCount = 0;
}

}

namespace nfs::world {
CarLoader& CarLoader::Current() {
    return *reinterpret_cast<CarLoader*>(NFS_AT(carLoaderStorage));
}
namespace {

void ReleaseRingNodes(CarLoaderLink& head) {
    for (void* node = head.next; node != &head; node = head.next) {
        void* const after = At<void*>(node, 0x0);
        void* const before = At<void*>(node, 0x4);
        At<void*>(before, 0x0) = after;
        At<void*>(after, 0x4) = before;
        memory::runtime::Release(node);
    }
}

}  // namespace

// Original destructor 0x007572C0 releases in member order, from +0x58 to +0x28.
void CarLoader::ReleaseStorage() {
    using DrainPool = void NFS_THISCALL(void*);
    CodeAt<DrainPool>(0x00754660u)(&rides);
    ReleaseRingNodes(unk_50);
    ReleaseRingNodes(unk_48);
    ReleaseRingNodes(unk_40);
    CodeAt<DrainPool>(0x00754590u)(&unk_38);
    stl::Drain_74c760(&texturePacks);
    stl::Drain_74c720(&solidPacks);
}

void NFS_THISCALL ReleaseCarLoaderStorage(CarLoader* loader) {
    loader->ReleaseStorage();
}

void ReleaseSharedCarLoader() {
    CarLoader::Current().ReleaseStorage();
}

// Startup slot 0x008EB014 constructs the list heads in the original storage.
int InitializeSharedCarLoader() {
    CarLoader::Construct(reinterpret_cast<void*>(NFS_AT(carLoaderStorage)));
    return runtime::ExitRegistry::RegisterAtExit(ReleaseSharedCarLoader);
}

void CarLoader::ClearAndService() {
    pendingState = 0;
    ServiceLoading();
}
void CarLoader::LoadedCar(void* task) {
    carloader_detail::At<unsigned>(task, 0x18) = 2;
    Current().pendingState = 0;
    Current().ServiceLoading();
}
}

NFS_BIND_CODE(0x007572c0, nfs::world::ReleaseCarLoaderStorage);
NFS_DIAGNOSTIC_CODE(0x007572c0, nfs::world::ReleaseCarLoaderStorage);
NFS_BIND_CODE(0x0088c570, nfs::world::InitializeSharedCarLoader);
NFS_DIAGNOSTIC_CODE(0x0088c570, nfs::world::InitializeSharedCarLoader);
NFS_BIND_CODE(0x0088edb0, nfs::world::ReleaseSharedCarLoader);
NFS_DIAGNOSTIC_CODE(0x0088edb0, nfs::world::ReleaseSharedCarLoader);
