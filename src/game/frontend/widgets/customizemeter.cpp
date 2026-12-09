#include "core/hook.h"
#include "game/frontend/widgets/feobject.h"
#include "core/original.h"
#include "game/frontend/widgets/customizemeter.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// The customize meter: its FEng object at +0x4C.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x00514CC0 and 0x00514C70 (frontend/nodewalk.cpp): cdecl, one word.
// 0x00514D10 (frontend/nodewalk.cpp): cdecl, three words.

}  // namespace

// 0x007A5C10, 36 bytes. A nonzero byte argument shows the object at +0x4C
// (0x00514CC0), zero hides it (0x00514C70). Thiscall, one word, `ret 0x4`.
void NFS_THISCALL SetVisibility_7a5c10(void* self, unsigned char visible) {
    auto* const customizemeter = static_cast<CustomizeMeter*>(self);
    if (visible != 0) {
        FEObject::ShowTree(reinterpret_cast<FEObject*>(customizemeter->field_4c));
        return;
    }
    FEObject::HideTree(reinterpret_cast<FEObject*>(customizemeter->field_4c));
}

// 0x007A5EC0, 30 bytes. Unless the byte at +0x14 of the object at +0x54 is
// set, runs script 0x00163C76 with 1 on the object at +0x4C (0x00514D10).
// Thiscall, no stack words, bare `ret`.
void NFS_THISCALL Refresh_7a5ec0(void* self) {
    if (At<unsigned char>(At<void*>(self, 0x54), 0x14) != 0) {
        return;
    }
    ::nfs::frontend::FEObject::SelectScriptByHash(
        reinterpret_cast<::nfs::frontend::FEObject*>(At<void*>(self, 0x4c)), 0x00163c76u, 1);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007a5c10, nfs::frontend::SetVisibility_7a5c10);
NFS_DIAGNOSTIC_CODE(0x007a5c10, nfs::frontend::SetVisibility_7a5c10);
NFS_BIND_CODE(0x007a5ec0, nfs::frontend::Refresh_7a5ec0);
NFS_DIAGNOSTIC_CODE(0x007a5ec0, nfs::frontend::Refresh_7a5ec0);
