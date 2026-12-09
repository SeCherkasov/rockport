#include "game/car/vehicles/vehicle_runtime_names.h"
#include "game/race/status/race_publication.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/race/database/race_database.h"

#include "core/hash.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/attrib/instances/attrib.h"
#include "game/race/objects/gameplay_object.h"
#include "game/race/parameters/race_parameters.h"
#include "game/stl/algorithms/sortedmap.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {
void* NFS_THISCALL InitParamsSpec_4105e0(void*, unsigned, unsigned, unsigned,
    unsigned, unsigned, unsigned, unsigned, unsigned);
}
namespace nfs::stl {
template<class T>
unsigned* NFS_THISCALL MapIndex(TreeOf<T>*, const unsigned*);
}

namespace nfs::attrib {
namespace {
using StockTree = stl::Tree<stl::Node18::Value>;
using StockNode = stl::TreeNode<stl::Node18::Value>;

template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
template<class Function> Function* VirtualMethod(void* object, unsigned offset) {
    return reinterpret_cast<Function**>(*static_cast<void***>(object))[offset / 4u];
}

// InitParamsSpec writes the first three words used by the handler, leaves
// +0xc untouched and fills eight request words at +0x10..+0x2c.
struct VehicleRequest {
    unsigned type;
    unsigned baseKey;
    void* payload;
    unsigned unk_0c;
    unsigned kind;
    unsigned collectionKey;
    const float* forward;
    const float* origin;
    unsigned unk_20;
    GameplayManager* owner;
    unsigned unk_28;
    unsigned unk_2c;
};
static_assert(sizeof(VehicleRequest) == 0x30);
static_assert(offsetof(VehicleRequest, payload) == 8);
static_assert(offsetof(VehicleRequest, owner) == 0x24);
struct __attribute__((may_alias)) VehicleObject {
    void* vtable;
    void* interfaces;
};
struct __attribute__((may_alias)) StockCarChildEntry {
    unsigned key;
    race::GameplayObject* object;
};
static_assert(sizeof(StockCarChildEntry) == 8);
static_assert(offsetof(StockCarChildEntry, object) == 4);
static_assert(offsetof(GameplayManager, raceData) == 0x78);
using ChildCount = unsigned NFS_THISCALL(CollectionHandle*);
}

// S4 is captured as a node, then reused publicly as the child-list handle.
// S8 is tested as a byte, but forwarded recursively as a complete word.
struct __attribute__((may_alias)) GameplayManager::StockCarPreloadArguments {
    void* volatile nodeOrHandle;
    volatile unsigned forced;
};
struct __attribute__((may_alias)) GameplayManager::StockCarActivityArguments {
    volatile unsigned activityOrForced;
};

unsigned GameplayManager::ClearStockCars() {
    StockNode* iterator = tree_8c.head->left;
    while (iterator != tree_8c.head) {
        void* const car = reinterpret_cast<void*>(iterator->value.rest[0]);
        VirtualMethod<void NFS_THISCALL(void*)>(car, 8)(car);
        StockTree::Next<stl::Node18>(&iterator);
    }
    // ReleaseSubtree can call the pool. Read the sentinel again afterwards,
    // and retain the native parent, count, left, right publication order.
    StockTree::ReleaseSubtree<stl::Node18>(tree_8c.head->parent);
    volatile StockTree* const storage = &tree_8c;
    StockNode* head = storage->head;
    static_cast<volatile StockNode*>(head)->parent = head;
    head = storage->head;
    storage->size = 0;
    static_cast<volatile StockNode*>(head)->left = head;
    // Native keeps this second sentinel read in EAX; the final read is ESI.
    const unsigned reply = reinterpret_cast<unsigned>(head);
    head = storage->head;
    static_cast<volatile StockNode*>(head)->right = head;
    return reply;
}

void GameplayManager::ReserveStockCar(GameplayManager* manager, const char* name) {
    // The entry permits a null receiver on these two name-only paths.
    if (name == nullptr || name[0] == '\0') {
        return;
    }
    const unsigned hash = HashString(name);
    auto& cars = manager->tree_8c;
    StockNode* found;
    cars.Find<stl::Node18>(&found, &hash);
    if (found != cars.head) {
        return;
    }
    float origin[3] = {0.0f, 0.0f, 0.0f};
    float forward[3] = {0.0f, 0.0f, 1.0f};
    const unsigned key = HashString(name);
    VehicleRequest request;
    InitParamsSpec_4105e0(&request, reinterpret_cast<unsigned>(manager), 4u, key,
        reinterpret_cast<unsigned>(forward), reinterpret_cast<unsigned>(origin),
        0u, 0u, 0u);
    // The existing dispatcher reads three request words and does not consume
    // the extra unwritten stack word present at the native call site.
    using CreateVehicle = void*(unsigned, unsigned, unsigned, void*);
    auto* const made = static_cast<VehicleObject*>(CodeAt<CreateVehicle>(0x0041cb10u)(
        HashString(reinterpret_cast<const char*>(NFS_AT(pVehicleFactoryName))),
        request.type, request.baseKey, request.payload));
    if (made == nullptr) {
        return;
    }
    void* const vehicle = stl::SortedFindValue8(made->interfaces, CodeAddress(0x004040e0u));
    if (vehicle != nullptr) {
        VirtualMethod<void NFS_THISCALL(void*)>(vehicle, 0x84)(vehicle);
    }
    *stl::MapIndex<stl::Node18>(&cars, &hash) = reinterpret_cast<unsigned>(made);
}

unsigned GameplayManager::PreloadStockCars(void* activity) {
    StockCarActivityArguments arguments{reinterpret_cast<unsigned>(activity)};
    return PreloadStockCarsBorrowed(this, &arguments);
}

unsigned GameplayManager::PreloadStockCarsBorrowed(
    GameplayManager* manager, StockCarActivityArguments* arguments) {
    static_assert(sizeof(StockCarActivityArguments) == 4);
    const unsigned cleared = manager->ClearStockCars();
    // Clear can invoke callbacks before the public activity cell is read.
    void* const activity = reinterpret_cast<void*>(arguments->activityOrForced);
    if (activity == nullptr) {
        return cleared;
    }
    void* const database = Global<void*>(::nfs::race::PublishedRaceDatabase::Address());
    // Preserve the upper three bytes of the public activity word, reused as
    // the recursive forced word. Callback writes to this cell remain visible.
    volatile unsigned char* const pursuit =
        reinterpret_cast<volatile unsigned char*>(&arguments->activityOrForced);
    *pursuit = 0;
    auto* const attributes = reinterpret_cast<CollectionHandle*>(
        reinterpret_cast<unsigned>(activity) + 4u);
    const unsigned key = attributes->Key();
    auto* const parameters = static_cast<race::RaceParameters*>(
        static_cast<race::RaceDatabase*>(database)->FindByCollectionKey(key));
    if (parameters != nullptr && parameters->RaceType() == 2) {
        *pursuit = 1;
    }
    if (Global<unsigned char>(NFS_AT(bss_009260B2)) != 0 && parameters != nullptr) {
        parameters->EventID();
    }
    const unsigned forced = arguments->activityOrForced;
    return PreloadStockCarTreeEntry(manager, static_cast<race::GameplayObject*>(activity), forced);
}

unsigned __attribute__((naked, noipa)) NFS_THISCALL
GameplayManager::PreloadStockCarsEntry(GameplayManager*, void*) {
    __asm__ volatile(
        "lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
        "add $8,%%esp\n\tret $4"
        :: "i"(&GameplayManager::PreloadStockCarsBorrowed));
}

unsigned GameplayManager::PreloadStockCarTree(race::GameplayObject* node, unsigned forced) {
    StockCarPreloadArguments arguments{node, forced};
    return PreloadStockCarTreeBorrowed(this, &arguments);
}

unsigned GameplayManager::PreloadStockCarTreeBorrowed(
    GameplayManager* manager, StockCarPreloadArguments* arguments) {
    static_assert(sizeof(StockCarPreloadArguments) == 8);
    static_assert(offsetof(StockCarPreloadArguments, forced) == 4);
    auto* const node = static_cast<race::GameplayObject*>(arguments->nodeOrHandle);
    if (VirtualMethod<int NFS_THISCALL(void*)>(node, 4)(node) == 1) {
        CollectionHandle* const own = &node->attributes;
        void* type = GetValuePtr(own, 0xf833c06fu, 0);
        if (type == nullptr) type = DefaultValuePtr(4);
        // The name is held across the two following attribute callbacks.
        const char* const name = reinterpret_cast<const char*>(
            *static_cast<const unsigned*>(type));
        void* dropped = GetValuePtr(own, 0xfd3cf790u, 0);
        if (dropped == nullptr) dropped = DefaultValuePtr(4);
        (void)dropped;
        void* marked = GetValuePtr(own, 0x9652af0fu, 0);
        if (marked == nullptr) marked = DefaultValuePtr(1);
        if (*static_cast<const unsigned char*>(marked) != 0 ||
            *reinterpret_cast<const volatile unsigned char*>(&arguments->forced) != 0) {
            ReserveStockCar(manager, name);
        }
    }

    CollectionHandle* handle = &node->attributes;
    arguments->nodeOrHandle = handle;
    unsigned index = 0;
    // This existing count specialization remains an explicit dependency.
    unsigned count = CodeAt<ChildCount>(0x005d9ab0u)(handle);
    while (index < count) {
        void* child = GetValuePtr(handle, 0x916e0e78u, static_cast<int>(index));
        if (child == nullptr) child = DefaultValuePtr(4);
        const unsigned rawKey = *static_cast<const unsigned*>(child);
        const volatile GameplayManager* const storage = manager;
        const unsigned shift = storage->field_60;
        const unsigned limit = storage->field_74;
        const unsigned key = rawKey >> (shift & 31u);
        const unsigned mask = storage->field_70;
        auto* const table = static_cast<const volatile StockCarChildEntry*>(storage->raceData);
        unsigned slot = key & mask;
        unsigned probes = 0;
        for (;;) {
            if (table[slot].key == key) {
                race::GameplayObject* const found = table[slot].object;
                if (found != nullptr) {
                    const unsigned forced = arguments->forced;
                    PreloadStockCarTreeEntry(manager, found, forced);
                }
                break;
            }
            slot = (slot + 1u) & mask;
            ++probes;
            if (probes > limit) break;
        }
        // Both reads are of the reused public S4 cell: one before Count,
        // then another after its callback, only when another child is read.
        handle = static_cast<CollectionHandle*>(arguments->nodeOrHandle);
        ++index;
        count = CodeAt<ChildCount>(0x005d9ab0u)(handle);
        if (index < count) {
            handle = static_cast<CollectionHandle*>(arguments->nodeOrHandle);
        }
    }
    return count;
}

unsigned __attribute__((naked, noipa)) NFS_THISCALL
GameplayManager::PreloadStockCarTreeEntry(GameplayManager*, race::GameplayObject*, unsigned) {
    __asm__ volatile(
        "lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
        "add $8,%%esp\n\tret $8"
        :: "i"(&GameplayManager::PreloadStockCarTreeBorrowed));
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x005f7880, nfs::attrib::GameplayManager::PreloadStockCarTreeEntry);
NFS_DIAGNOSTIC_CODE(0x005f7880, nfs::attrib::GameplayManager::PreloadStockCarTreeEntry);
NFS_BIND_CODE(0x00602990, nfs::attrib::GameplayManager::PreloadStockCarsEntry);
NFS_DIAGNOSTIC_CODE(0x00602990, nfs::attrib::GameplayManager::PreloadStockCarsEntry);
