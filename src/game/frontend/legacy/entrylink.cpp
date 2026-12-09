#include "core/hook.h"
#include "game/memory/scalar_deleting_storage.h"
#include "core/original.h"
#include "game/frontend/legacy/class_008b751c.h"
#include "game/frontend/original_data/objects.h"

// The 0x18-byte list link of class 0x008B751C that ReplaceEntry_7b5870
// (frontend/entryswap.cpp) appends: it holds the entry copy at +0xC and the
// record at +0x10. Its deleting wrapper is 0x007A9F40 (msvc/delete.cpp).

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// Slot 0 of the held object's own table, the deleting destructor:
// thiscall, one word (the flags).
using LinkHeldDeleteFn = void NFS_THISCALL(void* self, unsigned flags);

inline void DeleteHeld(void* held) {
    LinkHeldDeleteFn* const destroy =
        At<LinkHeldDeleteFn*>(*static_cast<void**>(held), 0x0);
    destroy(held, 1u);
}

}  // namespace

// 0x007A9F60, 37 bytes. The table 0x008B751C goes back in; the objects at
// +0xC and +0x10, each when present, are deleted through slot 0 with 1.
// Thiscall, `ret`.
void NFS_THISCALL Destroy_7a9f60(void* self) {
    auto* const node = static_cast<Class_008B751C*>(self);
    void* const copy = node->field_c;
    // 0x007A9F63 loads +C before the vtable store at 0x007A9F68.
    __asm__ __volatile__("" : : "r"(copy) : "memory");
    node->field_0 = NFS_AT(rdata_008B7518, 0x4);
    if (copy != nullptr) {
        DeleteHeld(copy);
    }
    void* const record = node->field_10;
    if (record != nullptr) {
        DeleteHeld(record);
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007a9f60, nfs::frontend::Destroy_7a9f60);
NFS_DIAGNOSTIC_CODE(0x007a9f60, nfs::frontend::Destroy_7a9f60);
NFS_BIND_CODE(0x007a9f40,
            nfs::memory::DeleteOwnedStorage<0x007a9f40,
                &nfs::frontend::Destroy_7a9f60>);
NFS_DIAGNOSTIC_CODE(0x007a9f40,
            nfs::memory::DeleteOwnedStorage<0x007a9f40,
                &nfs::frontend::Destroy_7a9f60>);
