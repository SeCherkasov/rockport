#include "core/hook.h"
#include "game/memory/scalar_deleting_storage.h"
#include "core/original.h"
#include "game/car/legacy/class_008a96cc.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
}  // namespace nfs::stl



// Members of car behaviours that forward to a table slot or tear down a
// COM-listed object.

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

// 0x0066FBA0, 15 bytes. Unless the byte at +0x2D is set, forwards the word
// to slot 0x18 of the object's own table (thiscall, one word: the original
// tail-jumps with the word in place and has no `ret 4` of its own on that
// path). Called by 0x0067B390 (car/visitall.cpp), which reads nothing back.
// thiscall, one stack word, `ret 4`.
using Forward66fba0Fn = void NFS_THISCALL(void* self, unsigned arg);

void NFS_THISCALL Forward_66fba0(void* self, unsigned arg) {
    if (At<unsigned char>(self, 0x2d) == 0) {
        Slot<Forward66fba0Fn>(self, 0x18)(self, arg);
    }
}

// 0x0066FC20, 28 bytes. Destructor body: own table 0x008A96CC, the live
// count at 0x0092C670 down by one, the COM base table 0x00890970, then out
// of the list at +0x04 (0x005D5A50, thiscall, ret 4). Wrapped by 0x0066FC70
// (msvc/delete.cpp). thiscall, no stack words, `ret`.
using Remove66fc20Fn = void NFS_THISCALL(void* list, void* entry);

void NFS_THISCALL Destroy_66fc20(void* self) {
    auto* const obj = static_cast<::nfs::car::Class_008A96CC*>(self);
    *static_cast<volatile unsigned*>(self) = NFS_AT(rdata_008A9504, 0x1c8);
    --Global<int>(NFS_AT(bss_0092C670));
    *static_cast<volatile unsigned*>(self) = NFS_AT(sharedUnitAndBaseInterface, __builtin_offsetof(::nfs::copy::SharedUnitAndBaseInterface, deleteCallback));
    ::nfs::CodeAt<Remove66fc20Fn>(0x005d5a50u)(obj->field_4, self);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0066fba0, nfs::car::Forward_66fba0);
NFS_DIAGNOSTIC_CODE(0x0066fba0, nfs::car::Forward_66fba0);
NFS_BIND_CODE(0x0066fc20, nfs::car::Destroy_66fc20);
NFS_DIAGNOSTIC_CODE(0x0066fc20, nfs::car::Destroy_66fc20);

NFS_BIND_CODE(0x0066fc70,
    nfs::memory::DeleteOwnedStorage<0x0066fc70, &nfs::car::Destroy_66fc20>);
NFS_DIAGNOSTIC_CODE(0x0066fc70,
    nfs::memory::DeleteOwnedStorage<0x0066fc70, &nfs::car::Destroy_66fc20>);
