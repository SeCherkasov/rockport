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
void SetField24_515b90(void* object, unsigned value);
}  // namespace nfs::frontend



// SetIcon, EA library unit 03.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

namespace {
// 0x005251A0 FEngFindImage -- cdecl, two stack words.
// 0x00515B90 FEngSetTextureHash -- cdecl, two stack words.
using SetTexture7a3440Fn = void(void* image, unsigned hash);
}  // namespace

namespace {// 0x00524850 FEngFindObject -- cdecl, two stack words.
// 0x00514CC0 FEngSetVisible / 0x00514C70 FEngSetInvisible -- cdecl, one
// stack word.
}  // namespace

// 0x007A6900, 171 bytes. Shows the icon 0xD0582FEB of the package +0x4 for
// state 1 (hidden), 0x10 (texture 0x696AE039) and 0x20 (texture
// 0x1A777E25); other states do nothing. thiscall, `ret 0x4`.
void NFS_THISCALL SetIcon_7a6900(void* self, int state) {
    unsigned texture;
    if (state == 1) {
        void* const object = FEPackage::FindCurrentObjectByHash(
            static_cast<const char*>(At<void*>(self, 0x4)), 0xd0582febu);
        FEObject::HideTree(reinterpret_cast<FEObject*>(object));
        return;
    } else if (state == 0x10) {
        texture = 0x696ae039u;
    } else if (state == 0x20) {
        texture = 0x1a777e25u;
    } else {
        return;
    }
    void* const object = FEPackage::FindCurrentObjectByHash(
        static_cast<const char*>(At<void*>(self, 0x4)), 0xd0582febu);
    FEObject::ShowTree(reinterpret_cast<FEObject*>(object));
    void* const image = FEPackage::FindCurrentObjectByHash(
        static_cast<const char*>(At<void*>(self, 0x4)), 0xd0582febu, FEObjectKind::Image);
    ::nfs::Named<SetTexture7a3440Fn>(&::nfs::frontend::SetField24_515b90)(image, texture);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007a6900, nfs::frontend::SetIcon_7a6900);
NFS_DIAGNOSTIC_CODE(0x007a6900, nfs::frontend::SetIcon_7a6900);
