#include "game/frontend/screens/arrayscrollermenu.h"
#include "game/frontend/screens/base_screen.h"
#include "game/frontend/widgets/array_scroller.h"
#include "core/hook.h"
#include "game/memory/runtime_memory.h"
#include "game/memory/scalar_deleting_entry.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {
// 0x52A680: restore both identities before destroying the embedded scroller.
// The final base word is preserved; this does not add native unwind policy.
unsigned NFS_THISCALL ArrayScrollerMenu::Destroy(void* storage) {
    auto* const menu = static_cast<ArrayScrollerMenu*>(storage);
    auto* const scroller = reinterpret_cast<ArrayScroller*>(
        static_cast<unsigned char*>(storage) + 0x2c);
    menu->field_0 = NFS_AT(rdata_0089D204, 0x18);
    *reinterpret_cast<unsigned*>(scroller) = NFS_AT(rdata_0089D204, 0xc);
    scroller->Destroy();
    return static_cast<BaseScreen*>(storage)->Destroy();
}

__attribute__((naked, noipa)) void* NFS_THISCALL DeleteArrayScrollerMenu(void*, unsigned) {
    NFS_DELETE_AFTER_OWNED_DESTRUCTION(&ArrayScrollerMenu::Destroy, &memory::runtime::Release);
}

// Keep the original flags cell until the menu is destroyed.
__attribute__((naked, noipa)) void* NFS_THISCALL DeleteArrayScrollerMenuFromInterface(void*, unsigned) {
    asm volatile("subl $0x2c, %%ecx\n\tjmp %P0"
                 : : "i"(&DeleteArrayScrollerMenu) : "memory");
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0052a680, nfs::frontend::ArrayScrollerMenu::Destroy);
NFS_DIAGNOSTIC_CODE(0x0052a680, nfs::frontend::ArrayScrollerMenu::Destroy);
NFS_BIND_CODE(0x0052a700, nfs::frontend::DeleteArrayScrollerMenu);
NFS_DIAGNOSTIC_CODE(0x0052a700, nfs::frontend::DeleteArrayScrollerMenu);

NFS_BIND_CODE(0x0052a6e0, nfs::frontend::DeleteArrayScrollerMenuFromInterface);
NFS_DIAGNOSTIC_CODE(0x0052a6e0, nfs::frontend::DeleteArrayScrollerMenuFromInterface);
