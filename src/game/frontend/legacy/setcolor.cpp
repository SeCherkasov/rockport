#include "game/frontend/packages/fepackage.h"
#include "game/frontend/widgets/feobject.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend



// SetColor, zFe2.obj.

namespace nfs::frontend {
// 0x00564C90, 33 bytes. Finds the object (package, hash) with 0x00524850
// (cdecl, two words) and hands it with `color` to 0x005157E0 (cdecl, two
// words; its eax is not set on the null path, so nothing is answered).
// The `color` word pushed first at 0x00564C9C stays for the second call.
// cdecl, three words, bare `ret`.

void SetColor_564c90(const char* package, unsigned hash, unsigned color) {
    void* const object =
        FEPackage::FindCurrentObjectByHash(package, hash);
    ::nfs::frontend::FEObject::PublishPackedColor(
        reinterpret_cast<::nfs::frontend::FEObject*>(object),
        color);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00564C90, nfs::frontend::SetColor_564c90);
NFS_DIAGNOSTIC_CODE(0x00564C90, nfs::frontend::SetColor_564c90);
