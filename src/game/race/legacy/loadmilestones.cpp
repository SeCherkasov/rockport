#include "game/sim/object_index_storage.h"
#include "game/sim/interface_index_storage.h"
#include "core/field.h"
#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/preserve.h"

// A band of leaves between 0x0046EEC0 and 0x005DDCB0.

namespace nfs::race {

namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) + offset);
}

}  // namespace

// 0x004790E0. Finds this object in the slot's array and answers with the entry
// that follows it. The array holds the objects biased by eight, which is what
// the `lea esi,[ecx-0x8]` at 0x004790F5 is; a null object is looked up as null
// rather than as minus eight.
template <auto Table, unsigned Stride>
void* NFS_THISCALL NextAfterSelf(void* self, unsigned slot) {
    const char* const record = ::nfs::OpaqueAt<const char>(Table.Address()) + slot * Stride;
    const void* const wanted =
        self != nullptr ? static_cast<char*>(self) - 8 : nullptr;
    void* const* cursor = At<void* const* const>(record, 0x4);
    void* const* const end = cursor + At<unsigned>(record, 0xc);
    while (cursor != end && *cursor != wanted) { ++cursor; }
    if (cursor == end) { return nullptr; }
    ++cursor;
    if (cursor == end) { return nullptr; }
    return *cursor;
}

}  // namespace nfs::race

NFS_BIND_CODE(0x004790e0, (nfs::race::NextAfterSelf<::nfs::sim::ObjectIndexStorage{}, 0x60u>));
NFS_DIAGNOSTIC_CODE(0x004790e0, (nfs::race::NextAfterSelf<::nfs::sim::ObjectIndexStorage{}, 0x60u>));
NFS_BIND_CODE(0x005e73b0, (nfs::race::NextAfterSelf<::nfs::sim::RegisteredInterfaceIndices{}, 0x30u>));
NFS_DIAGNOSTIC_CODE(0x005e73b0, (nfs::race::NextAfterSelf<::nfs::sim::RegisteredInterfaceIndices{}, 0x30u>));
