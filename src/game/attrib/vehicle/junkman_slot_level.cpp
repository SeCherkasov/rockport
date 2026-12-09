#include "game/attrib/instances/default_value.h"
#include "game/attrib/vehicle/junkman_slot_operations.h"
#include "game/attrib/collections/collection_handle.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/attrib/vehicle/junkman_slot_table.h"

namespace nfs::attrib {
namespace {
template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

} // namespace

bool JunkmanSlotOperations::FindLevelAttribute(unsigned slot,
                                               unsigned& attributeKey) {
    auto* entry = reinterpret_cast<unsigned char*>(JunkmanSlotTableAddress());
    // Keep the table base distinct from the first admission-word address.
    __asm__("" : "+r"(entry));
    if (Global<unsigned>(JunkmanFirstPresenceAddress()) == 0) return false;
    for (;;) {
        if (At<unsigned>(entry, 0x00) == slot) {
            attributeKey = At<unsigned>(entry, 0x10);
            return true;
        }
        // Test the next row's +08 before advancing, exactly as the table walk.
        const unsigned more = At<unsigned>(entry, 0x24);
        entry += 0x1c;
        if (more == 0) return false;
    }
}

const unsigned* JunkmanSlotOperations::ResolveLevelValue(void* handle,
        EntryCursor& cursor, unsigned attributeKey) {
    if (!static_cast<CollectionHandle*>(handle)->TryFindCursor(attributeKey, &cursor)) return nullptr;
    const unsigned* value = static_cast<const unsigned*>(cursor.value);
    if (value == nullptr) {
        value = static_cast<const unsigned*>(cursor.ValuePointer(0));
        if (value == nullptr) {
            value = static_cast<const unsigned*>(DefaultValuePtr(4));
        }
    }
    return value;
}

// 672D30: cdecl2, full raw DWORD reply, RET0. Cleanup remains normal-return only.
unsigned JunkmanSlotOperations::ReadLevel(void* handle, unsigned slot) {
    EntryCursor cursor;
    cursor.InitializeEmpty();
    unsigned attributeKey;
    const unsigned* value = nullptr;
    if (FindLevelAttribute(slot, attributeKey)) {
        value = ResolveLevelValue(handle, cursor, attributeKey);
    }
    // The borrowed cell may cease to exist during Release. Capture it first.
    const unsigned answer = value != nullptr ? value[0] : 0;
    ::nfs::attrib::CursorRelease(&cursor);
    return answer;
}
} // namespace nfs::attrib

NFS_BIND_CODE(0x00672d30, nfs::attrib::JunkmanSlotOperations::ReadLevel);
NFS_DIAGNOSTIC_CODE(0x00672d30, nfs::attrib::JunkmanSlotOperations::ReadLevel);
