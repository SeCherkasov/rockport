#include "game/race/objects/gameplay_object.h"
#include "core/field.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/attrib/instances/attrib.h"
#include "core/original_data/shared/objects.h"

#include "game/memory/legacy/memory.h"
#include "game/memory/pools/objpool.h"

// Adopt, Clear, Destroy, Subscript, zGameplay.obj.

namespace nfs::race {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

}  // namespace

}  // namespace nfs::race

namespace nfs::race {
// 0x005DDEE0. Adopt the word and clear the byte behind it.
void NFS_THISCALL Adopt_5ddee0(void* self, unsigned value) {
    At<unsigned char>(self, 0x8) = 0u;
    At<unsigned>(self, 0x4) = value;
}

}  // namespace nfs::race


namespace nfs::race {
namespace {
inline void* Byte(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

}  // namespace

// 0x005F5300, 134 bytes. operator[] of a map from an unsigned key to a
// 16-byte value: nodes carry left/parent/right, the key at +0x0C, the value
// at +0x10 and the nil byte at +0x21; the header sits at +4 of the map.
// A lower bound by key (unsigned `jae` at 0x005F5323); a miss inserts the
// key with a zeroed value through the hinted insert 0x005F36A0, and the
// answer is the address of the node's value. thiscall, `ret 0x4`.
void* NFS_THISCALL Subscript_5f5300(void* self, const unsigned* key) {
    struct Entry {
        unsigned key;
        unsigned value[4];
    };
    using InsertFn = void** NFS_THISCALL(void* tree, void** result,
                                         void* hint, const Entry* entry);

    void* where = At<void*>(self, 0x4);
    void* node = At<void*>(where, 0x4);
    while (At<unsigned char>(node, 0x21) == 0u) {
        if (At<unsigned>(node, 0xc) < *key) {
            node = At<void*>(node, 0x8);
        } else {
            where = node;
            node = At<void*>(node, 0x0);
        }
    }
    if (where == At<void*>(self, 0x4) || *key < At<unsigned>(where, 0xc)) {
        Entry entry{*key, {0u, 0u, 0u, 0u}};
        void* result = nullptr;
        void** const placed =
            ::nfs::CodeAt<InsertFn>(0x005f36a0u)(self, &result, where, &entry);
        return Byte(*placed, 0x10);
    }
    return Byte(where, 0x10);
}

}  // namespace nfs::race

NFS_BIND_CODE(0x005ddee0, nfs::race::Adopt_5ddee0);
NFS_DIAGNOSTIC_CODE(0x005ddee0, nfs::race::Adopt_5ddee0);
NFS_BIND_CODE(0x005f5300, nfs::race::Subscript_5f5300);
NFS_DIAGNOSTIC_CODE(0x005f5300, nfs::race::Subscript_5f5300);

namespace nfs::race {

unsigned NFS_THISCALL AdoptEmbeddedRaceValue(void* owner, unsigned value) {
    Adopt_5ddee0(static_cast<char*>(owner) + 0x14c, value);
    return value;
}

}  // namespace nfs::race

NFS_BIND_CODE(0x00732d20, nfs::race::AdoptEmbeddedRaceValue);
NFS_DIAGNOSTIC_CODE(0x00732d20, nfs::race::AdoptEmbeddedRaceValue);
