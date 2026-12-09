#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
void* NFS_THISCALL Find_61fb40(void* self, const unsigned* key);
}  // namespace nfs::stl



// AddOnce, zMain.obj.

namespace nfs::init {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x0061FD00, 63 bytes. Adds a word to the list kept under a key, once:
// the map this body is called on (ecx, set by the caller 0x005EE8B1 from
// 0x0091E0D0 and never touched here) finds or makes the list for the key
// (0x0061FB40, thiscall, `ret 0x4`, key by address); when the value is
// not among its words in [+0x4, +0x8), 0x0061C9C0 (thiscall on the list,
// `ret 0x4`, value by address) appends it. Thiscall, `ret 0x8`.
using Add61fd00FindFn = void* NFS_THISCALL(void* self, const unsigned* key);
using Add61fd00PushFn = void NFS_THISCALL(void* list, const unsigned* value);

void NFS_THISCALL AddOnce_61fd00(void* self, unsigned key, unsigned value) {
    void* const list =
        ::nfs::Named<Add61fd00FindFn>(&::nfs::stl::Find_61fb40)(self, &key);
    unsigned* const end = At<unsigned*>(list, 0x8);
    unsigned* word = At<unsigned*>(list, 0x4);
    while (word != end && *word != value) {
        ++word;
    }
    if (word == end) {
        ::nfs::CodeAt<Add61fd00PushFn>(0x0061c9c0u)(list, &value);
    }
}

}  // namespace nfs::init

NFS_BIND_CODE(0x0061fd00, nfs::init::AddOnce_61fd00);
NFS_DIAGNOSTIC_CODE(0x0061fd00, nfs::init::AddOnce_61fd00);
