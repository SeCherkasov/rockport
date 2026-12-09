#include "game/frontend/map/map_icon_categories.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/screens/screen_stack.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// RefreshIcon, zFe.obj.

// A frontend screen's icon refresh from zFe.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<T*>(
        const_cast<unsigned char*>(static_cast<const unsigned char*>(base)) +
        offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x005316A0, 182 bytes. thiscall, no stack words, bare `ret`, no answer.
//
// The table at 0x008F3AB8 holds 17 records of 0x14 bytes keyed by their
// word +0x4 (the scan runs from 0x008F3ABC to 0x008F3C10); the key is +0x2C
// of the object at +0x15C, and a miss falls back to the first record.
// FEngSetLanguageHash (0x00525220, cdecl, three words) puts the record's
// +0xC under 0x9331FD4F in the package at +0x10. Then, with +0xC read
// again, the object 0x9331FD4F of the package named at +0x10 (read again)
// is found through cFEng::FindPackage (0x00516AF0, thiscall, `ret 0x4`) on
// the engine at 0x0091CADC and FEPackage::FindObjectByHash (0x005B8550,
// thiscall, `ret 0x4`) - null when the name, the package or the object is
// missing - and handed to FEngSetVisible (0x00514CC0, cdecl) when +0xC is
// non-zero and to FEngSetInvisible (0x00514C70, cdecl) otherwise.

void NFS_THISCALL RefreshIcon_5316a0(void* self) {
    const unsigned key = At<unsigned>(At<void*>(self, 0x15c), 0x2c);
    const auto& category = MapIconCategories::FindByMask(key);
    ::nfs::frontend::language::SetObjectTextKey(At<void*>(self, 0x10),
                                              0x9331fd4fu,
                                              category.groupNameKey);
    const unsigned shown = category.groupNameKey;
    void* const name = At<void*>(self, 0x10);
    void* object = nullptr;
    if (name != nullptr) {
        void* const package = ScreenPackageStack::FindCurrentPackage(static_cast<const char*>(name));
        if (package != nullptr) {
            object =
                static_cast<FEPackage*>(package)->FindObjectByHash(0x9331fd4fu);
        }
    }
    if (shown != 0) {
        FEObject::ShowTree(reinterpret_cast<FEObject*>(object));
    } else {
        FEObject::HideTree(reinterpret_cast<FEObject*>(object));
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005316a0, nfs::frontend::RefreshIcon_5316a0);
NFS_DIAGNOSTIC_CODE(0x005316a0, nfs::frontend::RefreshIcon_5316a0);
