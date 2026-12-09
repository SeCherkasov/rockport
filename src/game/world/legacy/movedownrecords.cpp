#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"

// MoveDownRecords, zWorld2.obj.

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

// 0x0077C7C0. Closes a gap in a span of forty-byte records: everything from
// `source` up to the held end moves down onto `destination`, and the end moves
// with it. The `rep movs` is the original's own, ten words to the record.
void NFS_THISCALL MoveDownRecords_77c7c0(void* self, void** out, char* destination,
                                         char* source) {
    if (destination != source) {
        char* const end = At<char* const>(self, 0x8);
        char* cursor = destination;
        if (source != end) {
            do {
                ::nfs::CopyWords(cursor, source, 0xau);
                source += 0x28;
                cursor += 0x28;
            } while (source != end);
        }
        At<char*>(self, 0x8) = cursor;
    }
    *out = destination;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0077c7c0, nfs::world::MoveDownRecords_77c7c0);
NFS_DIAGNOSTIC_CODE(0x0077c7c0, nfs::world::MoveDownRecords_77c7c0);
