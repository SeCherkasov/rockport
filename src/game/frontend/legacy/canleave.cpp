#include "game/frontend/save/memory_card.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
// CanLeave, zFe.obj.

namespace nfs::sweep11 {
unsigned char NFS_THISCALL ReadNestedByte_f3cf7(void* self);
}  // namespace nfs::sweep11

namespace nfs::sweep48 {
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

// ---------------------------------------------------------------------
// 0x005436B0 -- may the card screen be left? Answered in al, and every caller
// reads it as a byte. The global is re-read at each step, exactly as here.
// ---------------------------------------------------------------------
bool CanLeave_5436b0() {
    void* pending = NFS_OBJ(bss_0091CB20, .field_00);
    if (pending == nullptr) {
        return false;
    }
    if (::nfs::sweep11::ReadNestedByte_f3cf7(At<void*>(pending, 0xc8)) == 0) {
        return true;
    }
    using AskFn = unsigned char NFS_THISCALL(void* self);  // ret
    if (static_cast<::nfs::frontend::MemoryCard*>(NFS_OBJ(bss_0091CB20, .field_00))->IsAutoSaveIconVisible() != 0) {
        return true;
    }
    pending = NFS_OBJ(bss_0091CB20, .field_00);
    if (At<unsigned char>(pending, 0x1e) == 0) {
        return false;
    }
    if (At<unsigned char>(pending, 0x14) != 0) {
        return false;
    }
    return true;
}

}  // namespace nfs::sweep48

NFS_BIND_CODE(0x005436b0, nfs::sweep48::CanLeave_5436b0);
NFS_DIAGNOSTIC_CODE(0x005436b0, nfs::sweep48::CanLeave_5436b0);
