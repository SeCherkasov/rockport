#include "game/sim/object_index_storage.h"
#include "game/lua/bindings/object_extents.h"
#include "core/original_data/shared/objects.h"

namespace nfs::dead {
// Accepted 403FA0: thiscall one word, RET4, component-wise unordered fallback.
void NFS_THISCALL RaiseToMax(void* destination, const void* point);
}

namespace nfs::lua {
namespace {
typedef unsigned RawWord __attribute__((may_alias));
struct __attribute__((may_alias)) ExtentObject {
    void* table;
};
struct __attribute__((may_alias)) ExtentDispatch {
    unsigned char unk_00[0xd4];
    unsigned char (NFS_THISCALL *read)(void*, ObjectExtentPoint*);
};
struct __attribute__((may_alias)) ObjectTableEntry {
    unsigned unk_00;
    void** first;
    unsigned unk_08;
    unsigned count;
    unsigned char unk_10[0x50];
};
static_assert(offsetof(ExtentDispatch, read) == 0xd4);
static_assert(sizeof(ObjectTableEntry) == 0x60);
static_assert(offsetof(ObjectTableEntry, first) == 4);
static_assert(offsetof(ObjectTableEntry, count) == 12);

void CopyCoordinate(volatile float* destination, const volatile float* source) {
    // Read each original word immediately before its corresponding raw store.
    *reinterpret_cast<volatile RawWord*>(destination) =
        *reinterpret_cast<const volatile RawWord*>(source);
}
}

bool ObjectExtents::Read(void* object, ObjectExtentPoint& result) {
    void* const table = static_cast<volatile ExtentObject*>(object)->table;
    auto* const dispatch = static_cast<volatile ExtentDispatch*>(table);
    result.x = 0.0f;
    result.y = 0.0f;
    result.z = 0.0f;
    return dispatch->read(object, &result) != 0;
}

void NFS_THISCALL ObjectExtents::Widen(void* destination, void* object) {
    ObjectExtentPoint extent;
    if (Read(object, extent)) {
        dead::RaiseToMax(destination, &extent);
    }
}

void ObjectExtents::Include(volatile float& current, float extent) {
    // The original chooses the visitor on equality or unordered comparison.
    // Each accepted component passes through its original F32 formal cell.
    const long double held = current;
    current = held > static_cast<long double>(extent) ? held :
        static_cast<long double>(extent);
}

ObjectExtentPoint* ObjectExtents::GrowIncoming(volatile GrowArguments* original) {
    void** cursor = original->first;
    void** const last = original->last;
    while (cursor != last) {
        void* const object = *reinterpret_cast<void* volatile*>(cursor);
        ObjectExtentPoint extent;
        if (Read(object, extent)) {
            Include(original->corner.x, extent.x);
            Include(original->corner.y, extent.y);
            Include(original->corner.z, extent.z);
        }
        cursor = reinterpret_cast<void**>(reinterpret_cast<unsigned>(cursor) + 4u);
    }
    ObjectExtentPoint* const destination = original->destination;
    CopyCoordinate(&destination->x, &original->corner.x);
    CopyCoordinate(&destination->y, &original->corner.y);
    CopyCoordinate(&destination->z, &original->corner.z);
    return destination;
}

ObjectExtentPoint* ObjectExtents::GrowTable(ObjectExtentPoint* destination,
    int index, unsigned x, unsigned y, unsigned z) {
    const unsigned address = ::nfs::sim::ObjectIndexStorage::Address() +
        static_cast<unsigned>(index) * 0x60u;
    auto* const entry = reinterpret_cast<volatile ObjectTableEntry*>(address);
    void** const first = entry->first;
    const unsigned count = entry->count;
    void** const last = reinterpret_cast<void**>(
        reinterpret_cast<unsigned>(first) + count * 4u);
    return GrowTableRange(destination, first, last, x, y, z);
}

ObjectExtentPoint* ObjectExtents::GrowTableRange(ObjectExtentPoint* destination,
    void** first, void** last, unsigned x, unsigned y, unsigned z) {
    // This private six-word frame holds the public five-word caller's result
    // independently of the borrowed packet passed to the extent visitor.
    Grow(destination, first, last, x, y, z);
    return destination;
}

} // namespace nfs::lua
