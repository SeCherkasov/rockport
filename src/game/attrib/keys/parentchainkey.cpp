#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/attrib/legacy/class_008a3ae0.h"

// 0x005E2D70, 251 bytes, thiscall, `ret 0x4` -- `this` in ecx and one stack
// word, another object of the same shape. One caller, 0x005F9270.
//
// Both objects carry a collection handle at their own +0x04: `add ecx,0x4` at
// 0x005E2D8A and `add edi,0x4` at 0x005E2DA0. The answer is a byte: true when
// one of the ancestors of this object's collection is the collection the other
// object names, false when the chain runs out first.
//
// The chain starts at the parent of this handle's collection (0x005E2D8D) and
// each turn takes the parent of the previous one (0x005E2E14). A key of zero
// ends the walk (0x005E2D94, 0x005E2E2C) and the answer is then false.
//
// The key looked for is read fresh on every turn, out of attribute 0xA0697302
// on the argument's handle (0x005E2DEE), falling back to the block of zeros
// for a four-byte record. The local handle of the turn is what the key is
// compared against (0x005E2E07), and the collection it stands on is found
// under class 0x5CEA9D46 (0x005E2DAD); a handle whose base came out zero takes
// the block of zeros for an eight-byte record instead, which nothing in this
// body reads but which is what the original writes.
//
// The MSVC exception frame -- `push -1`, the scope table at 0x00874FE0, the
// fs:0 link and the trylevel writes at 0x005E2DC5, 0x005E2DE6, 0x005E2E1F and
// 0x005E2E49 -- is not reproduced: its one job is to release the local handle
// on a throw this build cannot produce.

namespace nfs::attrib {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

inline constexpr unsigned kChainClassKey = 0x5cea9d46u;
inline constexpr unsigned kWantedKey = 0xa0697302u;

}  // namespace

bool NFS_THISCALL ParentChainHasKey_5e2d70(void* self, void* other) {
    auto* const obj = static_cast<Class_008A3AE0*>(self);
    CollectionHandle* const wanted_on =
        reinterpret_cast<CollectionHandle*>(&At<unsigned char>(other, 0x4));

    unsigned key = HandleGetParentCollectionKey(
        reinterpret_cast<CollectionHandle*>(&obj->field_4));

    while (key != 0u) {
        CollectionHandle step;
        HandleInit(&step, FindCollection(kChainClassKey, key), 0u, nullptr);
        if (step.base == 0u) {
            step.base = reinterpret_cast<unsigned>(DefaultValuePtr(0x8u));
        }

        void* named = GetValuePtr(wanted_on, kWantedKey, 0);
        if (named == nullptr) {
            named = DefaultValuePtr(0x4u);
        }

        const bool found = At<unsigned>(named, 0) == HandleGetCollectionKey(&step);
        if (found) {
            HandleRelease(&step);
            return true;
        }

        key = HandleGetParentCollectionKey(&step);
        HandleRelease(&step);
    }

    return false;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x005e2d70, nfs::attrib::ParentChainHasKey_5e2d70);
NFS_DIAGNOSTIC_CODE(0x005e2d70, nfs::attrib::ParentChainHasKey_5e2d70);
