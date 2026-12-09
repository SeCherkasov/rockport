#include "game/frontend/packages/fepackage.h"
#include "game/frontend/widgets/feobject.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/screens/customizationscreenhelper.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// CustomizationScreenHelper (zFe2.obj): the cash readout; belongs next to
// frontend/customizationscreenhelper.cpp.

namespace nfs::frontend {

// 0x00524850 FEngFindObject: cdecl, two stack words.
// 0x00514CC0 FEngSetVisible and 0x00514C70 FEngSetInvisible: cdecl, one
// stack word.

// 0x007A69B0, 51 bytes. CustomizationScreenHelper::SetCashVisibility
// (reference name). Object 0x8D1559A4 of the package named at +0x4 is
// shown when the byte is set and hidden otherwise; each branch has its
// own lookup. Thiscall, `ret 0x4`.
void NFS_THISCALL SetCashVisibility_7a69b0(void* self, unsigned char visible) {
    auto* const customizationscreenhelper = static_cast<::nfs::frontend::CustomizationScreenHelper*>(self);
    const char* const package = customizationscreenhelper->field_4;
    if (visible != 0) {
        FEObject::ShowTree(FEPackage::FindCurrentObjectByHash(package, 0x8d1559a4u));
    } else {
        FEObject::HideTree(FEPackage::FindCurrentObjectByHash(package, 0x8d1559a4u));
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007a69b0, nfs::frontend::SetCashVisibility_7a69b0);
NFS_DIAGNOSTIC_CODE(0x007a69b0, nfs::frontend::SetCashVisibility_7a69b0);
