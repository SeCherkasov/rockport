#include "core/field.h"
#include "game/frontend/widgets/feobject.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/legacy/objectvisibilitysetter.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// ObjectVisibilitySetter, zFe.obj.

namespace nfs::frontend {
// 0x005254B0, 43 bytes. Slot 3 of 0x89B378. The byte at +0x4 chooses:
// set, the object argument is made visible (0x514CC0, cdecl, one word),
// clear, invisible (0x514C70, same shape); both answer 1.
// Thiscall, one stack word, `ret 0x4`.
unsigned char NFS_THISCALL Callback_5254b0(void* self, void* object) {
    auto* const objectVisibilitySetter = static_cast<::nfs::frontend::ObjectVisibilitySetter*>(self);
    if (objectVisibilitySetter->field_4 != 0) {
        FEObject::ShowTree(reinterpret_cast<FEObject*>(object));
        return 1;
    }
    FEObject::HideTree(reinterpret_cast<FEObject*>(object));
    return 1;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005254b0, nfs::frontend::Callback_5254b0);
NFS_DIAGNOSTIC_CODE(0x005254b0, nfs::frontend::Callback_5254b0);
