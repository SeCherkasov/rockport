#include "game/attrib/instances/default_value.h"
#include "game/world/triggers/world_publication.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
}  // namespace nfs::attrib



// zMain.obj: event constructors and destructors, and the MakeEvent
// callbacks that take their record from the frame arena at 0x00920390.

namespace nfs::init {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x006343C0, 95 bytes. The attribute 0x98B567DC of the instance at
// 0x009B3918 (0x00454810, index 0; the word at 0x009205E0 when missing)
// is compared with 0.0 at 0x00890968: `test ah,0x41; jnp` leaves on less
// or equal, so greater and unordered go on. Then the word goes to +0x28 of
// every non-null entry of the array at +0x8 (count +0x4, signed, re-read).
// Thiscall, no stack words, bare `ret`.
void NFS_THISCALL Spread_6343c0(void* self) {
    using ValueFn = unsigned* NFS_THISCALL(void* owner, unsigned key,
                                           int index);
    unsigned* cell = ::nfs::CodeAt<ValueFn>(0x00454810u)(
        NFS_OBJ(publishedWorldState), 0x98b567dcu, 0);
    if (cell == nullptr) {
        cell = &Global<unsigned>(NFS_AT(defaultAttributeValueStorage));
    }
    const unsigned word = *cell;
    float value;
    __builtin_memcpy(&value, &word, sizeof value);
    if (value <= NFS_OBJ(sharedFloatZero)) {
        return;
    }
    for (int i = 0; i < At<int>(self, 0x4); ++i) {
        void* const entry = At<void*>(self, 0x8 + i * 4);
        if (entry != nullptr) {
            At<unsigned>(entry, 0x28) = word;
        }
    }
}

}  // namespace nfs::init
NFS_BIND_CODE(0x006343c0, nfs::init::Spread_6343c0);
NFS_DIAGNOSTIC_CODE(0x006343c0, nfs::init::Spread_6343c0);
