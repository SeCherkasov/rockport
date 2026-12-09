#include "game/attrib/vaults/gameplay_manager.h"

#include "core/hash.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::attrib {
namespace {
using StockTree = stl::Tree<stl::Node18::Value>;
using StockNode = stl::TreeNode<stl::Node18::Value>;

// Hash before probing the borrowed tree; the sentinel is checked after Find.
StockNode* FindNamedStockCar(StockTree& cars, const char* name) {
    const unsigned key = HashString(name);
    StockNode* found;
    cars.Find<stl::Node18>(&found, &key);
    return found;
}

// Erasing may release the node through the pool. Keep the car, not its slot.
void* DetachStockCar(StockTree& cars, StockNode* found) {
    void* const car = reinterpret_cast<void*>(found->value.rest[0]);
    StockNode* next;
    cars.Erase<stl::Node18>(&next, found);
    return car;
}

static_assert(offsetof(StockNode, value) +
              offsetof(stl::Node18::Value, rest) == 0x10);
static_assert(offsetof(StockTree, head) == 4);
}  // namespace

// 0x005F3320: thiscall1, full pointer reply, RET4. A claim removes only the
// stock index entry; the returned car remains owned by its existing lifetime.
void* NFS_THISCALL GameplayManager::TakeStockCar(GameplayManager* manager,
                                               const char* name) {
    StockTree& cars = manager->tree_8c;
    StockNode* const found = FindNamedStockCar(cars, name);
    if (found == cars.head) {
        return nullptr;
    }
    return DetachStockCar(cars, found);
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x005f3320, nfs::attrib::GameplayManager::TakeStockCar);
NFS_DIAGNOSTIC_CODE(0x005f3320, nfs::attrib::GameplayManager::TakeStockCar);
