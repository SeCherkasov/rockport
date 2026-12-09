#include "core/hook.h"
#include "game/frontend/online/selected_identity_storage.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {

namespace leafdetail {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

}  // namespace leafdetail

// 0x00515B90. Store a word at +0x24 and raise two dirty bits at +0x1C, but
// only when the object is there and the word actually changes.
void SetField24_515b90(void* object, unsigned value) {
    if (object == nullptr) {
        return;
    }
    if (leafdetail::At<unsigned>(object, 0x24) == value) {
        return;
    }
    leafdetail::At<unsigned>(object, 0x24) = value;
    leafdetail::At<unsigned>(object, 0x1c) |= 0x2400000u;
}

// 0x0056E340. Pick one of two members by bit 6 of the word at +0x12C of the
// global object behind 0x0091CF90. The global is loaded unconditionally --
// a null there crashed the original just the same, so no check appears.
char* NFS_THISCALL SelectedIdentityStorage(void* storage) {
    void* const holder = leafdetail::Global<void*>(NFS_AT_INT(bss_0091CF90));
    const unsigned word = leafdetail::At<unsigned>(holder, 0x12c);
    const unsigned offset = (word >> 6) & 1u ? 0xc0u : 0x84u;
    return static_cast<char*>(storage) + offset;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00515b90, nfs::frontend::SetField24_515b90);
NFS_DIAGNOSTIC_CODE(0x00515b90, nfs::frontend::SetField24_515b90);
NFS_BIND_CODE(0x00515e40, nfs::frontend::SetField24_515b90);
NFS_DIAGNOSTIC_CODE(0x00515e40, nfs::frontend::SetField24_515b90);
  // twin, byte for byte
NFS_BIND_CODE(0x0056e340, nfs::frontend::SelectedIdentityStorage);
NFS_DIAGNOSTIC_CODE(0x0056e340, nfs::frontend::SelectedIdentityStorage);
