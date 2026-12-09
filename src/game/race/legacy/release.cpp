#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/race/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"
#include "game/memory/legacy/memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// Destroy, RankOf, Release, Start and others, zGameplay.obj.

namespace nfs::race {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline void* Byte(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

}  // namespace

// 0x005F8F30, 208 bytes. operator[] of a map from an unsigned key to a
// std::vector of words (header at +4; nodes: key +0x0C, value +0x10, nil
// byte +0x21). A lower bound by key (unsigned `jae` at 0x005F8F67); a miss
// builds the pair {key, copy of an empty vector} (0x005F2BE0), inserts it
// at the hint (0x005F8AC0) and gives the copy's storage back to gFastMem
// when it has any. The answer is the node's value. The exception frame is
// not reproduced. thiscall, `ret 0x4`.
void* NFS_THISCALL Subscript_5f8f30(void* self, const unsigned* key) {
    struct Vector {
        unsigned allocator;
        unsigned* first;
        unsigned* last;
        unsigned* end;
    };
    struct Pair {
        unsigned key;
        Vector value;
    };
    using CopyFn = void NFS_THISCALL(Vector* self, const Vector* other);
    using InsertFn = void** NFS_THISCALL(void* tree, void** result,
                                         void* hint, const Pair* pair);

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
    if (where != At<void*>(self, 0x4) && *key >= At<unsigned>(where, 0xc)) {
        return Byte(where, 0x10);
    }
    Vector empty;
    empty.allocator = 0u;
    empty.first = nullptr;
    empty.last = nullptr;
    empty.end = nullptr;
    Pair pair;
    pair.key = *key;
    ::nfs::CodeAt<CopyFn>(0x005f2be0u)(&pair.value, &empty);
    void* result = nullptr;
    void* const placed =
        *::nfs::CodeAt<InsertFn>(0x005f8ac0u)(self, &result, where, &pair);
    if (pair.value.first != nullptr) {
        unsigned char* const end =
            reinterpret_cast<unsigned char*>(pair.value.end);
        unsigned char* const first =
            reinterpret_cast<unsigned char*>(pair.value.first);
        const int words = static_cast<int>(end - first) >> 2;
        ::nfs::memory::FastMemFree(
            ::nfs::memory::kFastMem, pair.value.first,
            static_cast<unsigned>(words) * 4u, nullptr);
    }
    return Byte(placed, 0x10);
}

}  // namespace nfs::race

NFS_BIND_CODE(0x005f8f30, nfs::race::Subscript_5f8f30);
NFS_DIAGNOSTIC_CODE(0x005f8f30, nfs::race::Subscript_5f8f30);
