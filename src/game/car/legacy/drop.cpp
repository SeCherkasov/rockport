#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
void NFS_THISCALL InsertOrdered_683df0(void* self, void* value);
}  // namespace nfs::stl



namespace nfs::car {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x00684AE0, 124 bytes. Drops the vehicle registered under the handle's
// key: looked up in the map at +0x90 (find 0x0067D200, `ret 0x8`, against
// the end at +0x94); when present and non-null, it is removed from the sets
// at +0x9C (0x0067F510) and +0x4C (0x0067DCE0), its map slot (operator[]
// 0x00684710, all `ret 0x4`) is cleared, and slot +0x10 runs with the
// handle. Thiscall, `ret 0x4`.
using Find684ae0Fn = unsigned char** NFS_THISCALL(void* map,
                                                  unsigned char** result,
                                                  const unsigned* key);
using Index684ae0Fn = void** NFS_THISCALL(void* map, const unsigned* key);
using Forget684ae0Fn = void NFS_THISCALL(void* set, void* object);
using Notify684ae0Fn = void NFS_THISCALL(void* self, unsigned* handle);

void NFS_THISCALL Drop_684ae0(void* self, unsigned* handle) {
    unsigned key = *handle;
    unsigned char* const map = static_cast<unsigned char*>(self) + 0x90;
    unsigned char* found;
    if (*::nfs::CodeAt<Find684ae0Fn>(0x0067d200u)(map, &found, &key) ==
        At<unsigned char*>(self, 0x94)) {
        return;
    }
    void* const object = *::nfs::CodeAt<Index684ae0Fn>(0x00684710u)(map, &key);
    if (object == nullptr) {
        return;
    }
    ::nfs::CodeAt<Forget684ae0Fn>(0x0067f510u)(
        static_cast<unsigned char*>(self) + 0x9c, object);
    ::nfs::CodeAt<Forget684ae0Fn>(0x0067dce0u)(
        static_cast<unsigned char*>(self) + 0x4c, object);
    *::nfs::CodeAt<Index684ae0Fn>(0x00684710u)(map, &key) = nullptr;
    Slot<Notify684ae0Fn>(self, 0x10)(self, handle);
}
namespace {

// The four words 0x00684BB0 takes after its two pointers: the parameter
// block whose address the factory callbacks receive (hash, tag, owner...).
struct Params684bb0 {
    unsigned words[4];
};

// The closure 0x00684BB0 builds at 0x00684BF4 and hands to 0x006846A0: the
// factory callback receives its address and reads the parameter block
// through its first word.
struct Closure684bb0 {
    Params684bb0* params;
    void* self;
    unsigned* slot;
    unsigned* handle;
};

}  // namespace

// 0x00684BB0, 172 bytes. Creates (or keeps) the object for a handle: nothing
// while byte +0x48 is set. The current object (0x00684B60, `ret 0x4`) is
// kept and answered when its +0x3C equals the wanted slot word; otherwise it
// is dropped (0x00684AE0) and, unless the slot word equals the one at
// 0x0091DDBC, the factory table at +0x4C (0x006846A0, `ret 0x8`) builds a new
// one from the slot word and the closure {&params, this, slot, handle}. A
// new object is stored in the map at +0x90 under the handle's key
// (0x00684710), added to +0x9C (0x00683DF0, `ret 0x4`), announced through
// slot +0x10 with the handle, and answered; else 0. Thiscall, `ret 0x18`.
using Current684bb0Fn = unsigned char* NFS_THISCALL(void* self,
                                                    unsigned* handle);
using Build684bb0Fn = void* NFS_THISCALL(void* table, unsigned kind,
                                         Closure684bb0* closure);
using Add684bb0Fn = void NFS_THISCALL(void* set, void* object);

void* NFS_THISCALL Create_684bb0(void* self, unsigned* handle,
                                 unsigned* slot, Params684bb0 params) {
    if (At<unsigned char>(self, 0x48) != 0) {
        return nullptr;
    }
    unsigned char* const current =
        ::nfs::CodeAt<Current684bb0Fn>(0x00684b60u)(self, handle);
    if (current != nullptr && At<unsigned>(current, 0x3c) == *slot) {
        return current;
    }
    ::nfs::Named<decltype(Drop_684ae0)>(&::nfs::car::Drop_684ae0)(self, handle);
    const unsigned kind = *slot;
    if (kind == NFS_OBJ(sharedNullGameKey)) {
        return nullptr;
    }
    unsigned key = *handle;
    Closure684bb0 closure;
    closure.params = &params;
    closure.self = self;
    closure.slot = slot;
    closure.handle = handle;
    void* const object = ::nfs::CodeAt<Build684bb0Fn>(0x006846a0u)(
        static_cast<unsigned char*>(self) + 0x4c, kind, &closure);
    if (object == nullptr) {
        return nullptr;
    }
    *::nfs::CodeAt<Index684ae0Fn>(0x00684710u)(
        static_cast<unsigned char*>(self) + 0x90, &key) = object;
    ::nfs::Named<Add684bb0Fn>(&::nfs::stl::InsertOrdered_683df0)(
        static_cast<unsigned char*>(self) + 0x9c, object);
    Slot<Notify684ae0Fn>(self, 0x10)(self, handle);
    return object;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00684ae0, nfs::car::Drop_684ae0);
NFS_DIAGNOSTIC_CODE(0x00684ae0, nfs::car::Drop_684ae0);
NFS_BIND_CODE(0x00684bb0, nfs::car::Create_684bb0);
NFS_DIAGNOSTIC_CODE(0x00684bb0, nfs::car::Create_684bb0);
