#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::world {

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

// 0x00627380. Whether the table holds an entry whose head word is the key, and
// the entry itself when the caller asked for it.
bool FindEntryOfKey(const void* table, unsigned key, void** found) {
    const char* entry = reinterpret_cast<const char*>(table) + 0x10;
    const unsigned count = At<unsigned>(table, 0x0);
    if (count == 0u) {
        return false;
    }
    for (unsigned index = 0; index < count; ++index) {
        if (At<unsigned>(entry, 0x0) == key) {
            if (found != nullptr) {
                *found = const_cast<char*>(entry);
            }
            return true;
        }
        entry += 0x10;
    }
    return false;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00627380, nfs::world::FindEntryOfKey);
NFS_DIAGNOSTIC_CODE(0x00627380, nfs::world::FindEntryOfKey);
