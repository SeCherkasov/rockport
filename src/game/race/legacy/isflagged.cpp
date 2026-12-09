#include "core/hook.h"
#include "core/original.h"

// IsFlagged, zGameplay.obj.

namespace nfs::race {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x005EC420: map find, thiscall (found, key), `ret 0x8`.
using Find5edc80Fn = void NFS_THISCALL(void* map, void** found,
                                       const unsigned* key);

// 0x005EDC80, 35 bytes. Bit 0 of +0x1C of the record the map at +0x98
// finds for `key` (no end check, as in the original). Thiscall, `ret 0x4`.
unsigned NFS_THISCALL IsFlagged_5edc80(void* self, unsigned key) {
    void* found;
    ::nfs::CodeAt<Find5edc80Fn>(0x005ec420u)(
        static_cast<unsigned char*>(self) + 0x98, &found, &key);
    return At<unsigned>(found, 0x1cu) & 1u;
}

}  // namespace nfs::race

NFS_BIND_CODE(0x005edc80, nfs::race::IsFlagged_5edc80);
NFS_DIAGNOSTIC_CODE(0x005edc80, nfs::race::IsFlagged_5edc80);
