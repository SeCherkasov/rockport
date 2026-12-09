#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
unsigned char NFS_THISCALL VisitRowsUntilRefused_5b1560(void* self, void* visitor);
}  // namespace nfs::frontend



// VisitPackages, zFEng.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x005BB8E0, 95 bytes. Clears the byte at +0x524D and walks the package
// list from +0xE0 through +0x04, handing each package a one-word visitor
// with the vtable 0x008A2C88 (0x005B1560, thiscall, `ret 0x4`) and stopping
// at the first that answers false. The EH frame only unwinds. thiscall, no
// stack words, `ret`.
using ForAll5bb8e0Fn = unsigned char NFS_THISCALL(void* self, void* visitor);

void NFS_THISCALL VisitPackages_5bb8e0(void* self) {
    At<unsigned char>(self, 0x524d) = 0;
    unsigned visitor = NFS_AT(rdata_008A2C68, 0x20);
    for (void* package = At<void*>(self, 0xe0); package != nullptr;
         package = At<void*>(package, 0x4)) {
        if (::nfs::Named<ForAll5bb8e0Fn>(&::nfs::frontend::VisitRowsUntilRefused_5b1560)(package, &visitor) ==
            0) {
            break;
        }
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005bb8e0, nfs::frontend::VisitPackages_5bb8e0);
NFS_DIAGNOSTIC_CODE(0x005bb8e0, nfs::frontend::VisitPackages_5bb8e0);
