#include "game/render/resources/keyed_render_records.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::render {

namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

}  // namespace

// 0x004FD580. Adds a span to the list at +0xC and widens the covering pair at
// +0x0 and +0x4. A span that carries the tag of the last record extends that
// record instead of opening a new one.
void NFS_THISCALL AddOrExtendSpan_4fd580(void* self, char* begin, unsigned length,
                                         unsigned tag) {
    char* const end = begin + length;
    const unsigned count = At<unsigned>(self, 0x8);
    if (count == 0u) {
        At<char*>(self, 0x0) = begin;
        At<char*>(self, 0x4) = end;
    } else {
        if (begin < At<char* const>(self, 0x0)) { At<char*>(self, 0x0) = begin; }
        if (end > At<char* const>(self, 0x4)) { At<char*>(self, 0x4) = end; }
        char* const last = static_cast<char*>(self) + count * 12u;
        if (At<unsigned>(last, 0x8) == tag) {
            At<char*>(last, 0x4) = end;
            return;
        }
    }
    char* const fresh = static_cast<char*>(self) + count * 12u + 12u;
    At<unsigned>(self, 0x8) = count + 1u;
    At<char*>(fresh, 0x0) = begin;
    At<unsigned>(fresh, 0x8) = tag;
    At<char*>(fresh, 0x4) = end;
}

// 0x004FDF90: cdecl lookup, full EAX pointer and bare ret.
void* FindRecordByField_4fdf90(const void* key) {
    return KeyedRenderRecords::FindOrFirst(key);
}

}  // namespace nfs::render

NFS_BIND_CODE(0x004fd580, nfs::render::AddOrExtendSpan_4fd580);
NFS_DIAGNOSTIC_CODE(0x004fd580, nfs::render::AddOrExtendSpan_4fd580);
NFS_BIND_CODE(0x004fdf90, nfs::render::FindRecordByField_4fdf90);
NFS_DIAGNOSTIC_CODE(0x004fdf90, nfs::render::FindRecordByField_4fdf90);
