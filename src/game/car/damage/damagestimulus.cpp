#include "core/hook.h"
#include "game/memory/scalar_deleting_storage.h"
#include "core/original.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
}  // namespace nfs::stl



// Damage-zone stimulus lookups and the teardown of a COM-listed vehicle
// part.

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

}  // namespace

// 0x0068B480, 23 bytes. Destructor body: table 0x008AB070 at +0x08, the
// COM base table 0x00890970 at +0x00, then out of the list at +0x04
// (0x005D5A50, thiscall, ret 4). Wrapped by 0x00696990 (msvc/delete.cpp).
// thiscall, no stack words, `ret`.
using Remove68b480Fn = void NFS_THISCALL(void* list, void* entry);

void NFS_THISCALL Destroy_68b480(void* self) {
    At<unsigned>(self, 0x8) = NFS_AT(rdata_008AAF88, 0xe8);
    At<unsigned>(self, 0x0) = NFS_AT(sharedUnitAndBaseInterface, __builtin_offsetof(::nfs::copy::SharedUnitAndBaseInterface, deleteCallback));
    ::nfs::CodeAt<Remove68b480Fn>(0x005d5a50u)(At<void*>(self, 0x4), self);
}


}  // namespace nfs::car

NFS_BIND_CODE(0x0068b480, nfs::car::Destroy_68b480);
NFS_DIAGNOSTIC_CODE(0x0068b480, nfs::car::Destroy_68b480);

NFS_BIND_CODE(0x00696990,
    nfs::memory::DeleteOwnedStorage<0x00696990, &nfs::car::Destroy_68b480>);
NFS_DIAGNOSTIC_CODE(0x00696990,
    nfs::memory::DeleteOwnedStorage<0x00696990, &nfs::car::Destroy_68b480>);
