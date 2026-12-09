#include "game/attrib/vehicle/junkman_slot_operations.h"
#include "game/attrib/collections/collection_handle.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/attrib/vehicle/junkman_slot_table.h"

namespace nfs::attrib {
void* DefaultValuePtr(unsigned);
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

using DefaultFn = void*(unsigned width);
} // namespace

bool JunkmanSlotOperations::FindCeilingAttribute(int kind,
                                                 unsigned& attributeKey) {
    const auto* entry = reinterpret_cast<const unsigned char*>(
        JunkmanSlotTableAddress());
    if (Global<unsigned>(JunkmanFirstPresenceAddress()) == 0u) return false;
    for (;;) {
        if (*reinterpret_cast<const int*>(entry) == kind) {
            attributeKey = *reinterpret_cast<const unsigned*>(entry + 0x0c);
            return true;
        }
        const unsigned next = *reinterpret_cast<const unsigned*>(entry + 0x24);
        entry += 0x1c;
        if (next == 0u) return false;
    }
}

int JunkmanSlotOperations::ReadCeilingValue(void* handle, EntryCursor& cursor,
                                            unsigned attributeKey) {
    if (!static_cast<CollectionHandle*>(handle)->TryFindCursor(attributeKey, &cursor)) return 0;
    const int* value = static_cast<const int*>(cursor.value);
    if (value == nullptr) {
        value = static_cast<const int*>(cursor.ValuePointer(0));
        if (value == nullptr) {
            value = static_cast<const int*>(
                ::nfs::Named<DefaultFn>(&DefaultValuePtr)(4u));
        }
    }
    // The default reply is deliberately unchecked. Capture before cursor release.
    return *value;
}

// 672E80: cdecl2 signed/full-word reply, RET0; cleanup is normal-return only.
int JunkmanSlotOperations::ReadMaxLevel(void* handle, int kind) {
    EntryCursor cursor;
    cursor.InitializeEmpty();
    unsigned attributeKey;
    int level = 0;
    if (FindCeilingAttribute(kind, attributeKey)) {
        level = ReadCeilingValue(handle, cursor, attributeKey);
    }
    ::nfs::attrib::CursorRelease(&cursor);
    return level;
}
} // namespace nfs::attrib

NFS_BIND_CODE(0x00672e80, nfs::attrib::JunkmanSlotOperations::ReadMaxLevel);
NFS_DIAGNOSTIC_CODE(0x00672e80, nfs::attrib::JunkmanSlotOperations::ReadMaxLevel);
