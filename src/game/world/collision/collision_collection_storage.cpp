#include "game/world/collision/collisiongeometry_collection.h"
#include "core/hook.h"
#include <cstdint>

namespace nfs::world {
namespace {
using StorageWord = std::uint32_t __attribute__((may_alias));
using StorageCount = std::int32_t __attribute__((may_alias));

// Only the observed storage prefix is described; Collection's size is unknown.
struct __attribute__((may_alias)) StoragePrefix {
    unsigned char unknown00[4];
    volatile StorageCount nodeCount;
};
struct __attribute__((may_alias)) CloudDirectory {
    unsigned char unknown00[0x10];
    volatile StorageCount count;
};
struct __attribute__((may_alias)) CloudLink {
    volatile StorageWord pointCount;
    unsigned char unknown04[8];
    volatile StorageWord pointsAddress;
};
struct __attribute__((may_alias)) CloudKey {
    unsigned char unknown00[0x17];
    volatile signed char ordinal;
};
static_assert(offsetof(StoragePrefix, nodeCount) == 4);
static_assert(offsetof(CloudDirectory, count) == 0x10);
static_assert(offsetof(CloudLink, pointsAddress) == 0xc);
static_assert(sizeof(CloudLink) == 0x10);
static_assert(offsetof(CloudKey, ordinal) == 0x17);
static_assert(sizeof(std::uintptr_t) == 4);

StorageWord Address(const void* value) {
    return static_cast<StorageWord>(reinterpret_cast<std::uintptr_t>(value));
}
StorageCount NodeCount(const Collection* owner) {
    return reinterpret_cast<const StoragePrefix*>(owner)->nodeCount;
}

// The directory follows the fixed 48-byte node array. Native address arithmetic
// wraps as unsigned 32-bit words, including for a malformed signed node count.
const CloudDirectory* DirectoryAfterNodes(const Collection* owner) {
    const StorageWord nodeCount = static_cast<StorageWord>(NodeCount(owner));
    return reinterpret_cast<const CloudDirectory*>(Address(owner) + nodeCount * 0x30u);
}
CloudLink* NextCloud(const CloudLink* current) {
    const StorageWord pointCount = current->pointCount;
    const StorageWord points = current->pointsAddress;
    return reinterpret_cast<CloudLink*>(points + (pointCount << 4));
}
}  // namespace

// 66A690: a root exists only for a positive signed node count.
void* Collection::Root() const {
    if (NodeCount(this) < 1) return nullptr;
    return reinterpret_cast<void*>(Address(this) + 0x10u);
}

// 66A730: select an ordinal from the variable-length point-cloud chain.
void* Collection::FindPointCloud(const void* key) const {
    const auto* const directory = DirectoryAfterNodes(this);
    const StorageCount count = directory->count;
    if (count <= 0) return nullptr;

    // The key is deliberately untouched on an empty directory.
    const int wanted = reinterpret_cast<const CloudKey*>(key)->ordinal;
    if (wanted < 0) return nullptr;

    auto* current = reinterpret_cast<CloudLink*>(Address(directory) + 0x20u);
    for (int ordinal = 0; ordinal < count; ++ordinal) {
        if (ordinal == wanted) return current;
        current = NextCloud(current);
    }
    return nullptr;
}

void* NFS_THISCALL Collection::RootEntry(void* self) {
    return static_cast<const Collection*>(self)->Root();
}
void* NFS_THISCALL Collection::FindPointCloudEntry(void* self, const void* key) {
    return static_cast<const Collection*>(self)->FindPointCloud(key);
}
}  // namespace nfs::world

NFS_BIND_CODE(0x0066a690, nfs::world::Collection::RootEntry);
NFS_DIAGNOSTIC_CODE(0x0066a690, nfs::world::Collection::RootEntry);
NFS_BIND_CODE(0x0066a730, nfs::world::Collection::FindPointCloudEntry);
NFS_DIAGNOSTIC_CODE(0x0066a730, nfs::world::Collection::FindPointCloudEntry);
