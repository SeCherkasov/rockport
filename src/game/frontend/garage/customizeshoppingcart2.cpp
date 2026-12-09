#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/garage/customization_mode.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/manager/manager.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// CustomizeShoppingCart (zFe2.obj): leaving the cart; belongs next to
// frontend/customizeshoppingcart.cpp.

namespace nfs::frontend {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x00575B00: cdecl, no stack words; the byte at 0x0091D3D0 in al.
// 0x00575B10: cdecl, one stack word.
using SetByte7a60e0Fn = void(unsigned value);
// 0x00516E10 FEManager::Get: cdecl, no stack words.
using Manager7a60e0Fn = void*();
// 0x00516E30 FEManager::SetGarageType: thiscall, `ret 0x4`.
using Garage7a60e0Fn = void NFS_THISCALL(void* self, unsigned type);
// 0x00525940 cFEng::QueuePackageSwitch: thiscall, `ret 0x10`.
using Switch7a60e0Fn = void NFS_THISCALL(void* feng, void* package,
                                         unsigned a, unsigned b,
                                         unsigned c);

// 0x007A60E0, 57 bytes. CustomizeShoppingCart::ExitShoppingCart
// (reference name). When 0x00575B00 answers a non-zero byte, it is set
// back with 0 (0x00575B10) and the FE manager gets garage type 3. The
// cFEng at 0x0091CADC then switches to the package named by the word at
// 0x00905EA4 with three zeros. Cdecl, no stack words.
void ExitShoppingCart_7a60e0() {
    if (::nfs::frontend::customization_mode::IsBackRoom() != 0) {
        ::nfs::CodeAt<SetByte7a60e0Fn>(0x00575b10u)(0u);
        FEManager::Current()->SetGarageType(3u);
    }
    ::nfs::frontend::ScreenPackageStack::SwitchAs<Switch7a60e0Fn>(
        NFS_OBJ(publishedFrontendController), NFS_OBJ(data_00905EA4), 0u, 0u, 0u);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007a60e0, nfs::frontend::ExitShoppingCart_7a60e0);
NFS_DIAGNOSTIC_CODE(0x007a60e0, nfs::frontend::ExitShoppingCart_7a60e0);
