#include "game/frontend/loading/package_names.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/sim/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void* NFS_THISCALL LiftFileToFront_585820(void* self, const char* path);
}  // namespace nfs::frontend



// MarkListedFile, zFe2.obj.

namespace nfs::frontend {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x00585820 nfs::frontend::LiftFileToFront_585820.
using LiftFileFn = void* NFS_THISCALL(void*, const char*);

}  // namespace

// 0x00597D80. Lift the path the module holds at 0x008F7EEC to the front of the
// file list at 0x0091D21C and, when it is there and carries a record at +0x1C,
// mark that record and raise the byte at 0x00988E1D. Both guards are the
// original's: the lift answers null when it finds nothing.
void MarkListedFile_597d80() {
    void* const file = ::nfs::Named<LiftFileFn>(&::nfs::frontend::LiftFileToFront_585820)(
        NFS_OBJ(bss_0091D21C), ::nfs::frontend::PrimaryLoadingPackageNameSlot());
    if (file == nullptr) {
        return;
    }
    void* const record = At<void*>(file, 0x1c);
    if (record == nullptr) {
        return;
    }
    At<int>(record, 0x2c) = 1;
    NFS_OBJ(bss_00988E1D) = 1;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00597d80, nfs::frontend::MarkListedFile_597d80);
NFS_DIAGNOSTIC_CODE(0x00597d80, nfs::frontend::MarkListedFile_597d80);
