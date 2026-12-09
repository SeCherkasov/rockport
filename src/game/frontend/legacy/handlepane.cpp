#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/main_menu_transition.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/save/memory_card_dialog_screen.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// HandlePane, zFe.obj.

namespace nfs::sweep48 {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// ---------------------------------------------------------------------
// 0x00559DB0 -- message handler of the pane. 0x406415E3 steps +0x60 on, past
// 0x0E back to 1, leaves through 0x0054FA70 with what 0x007F0F48 answers and
// then arms row 5. 0x911AB364 posts 0x8867412D instead. Both remember the
// third argument in ds:0x0091CBD8; an unknown key remembers nothing.
// ---------------------------------------------------------------------
void NFS_THISCALL HandlePane_559db0(void* self, unsigned key,
                                    unsigned /*second*/, unsigned third,
                                    unsigned /*fourth*/) {
    using PickFn = void*(void* owner, unsigned index);                // ret
    using PostFn = void NFS_THISCALL(void* self, unsigned key, unsigned value,
                                     int a, int b);                   // ret 0x10

    if (key == 0x406415e3u) {
        if (At<unsigned>(self, 0x60) == 0xe) {
            At<unsigned>(self, 0x60) = 1;
        }
        void* picked = ::nfs::CodeAt<PickFn>(0x007f0f48u)(
            At<void*>(NFS_OBJ(bss_0091CB20, .field_00), 0x10),
            At<unsigned>(self, 0x60));
        static_cast<::nfs::frontend::MemoryCardDialogScreen*>(self)->SetDialogText(picked);
        static_cast<::nfs::frontend::MemoryCardDialogScreen*>(self)->ApplyChoiceGroup(5, 1, nullptr);
        At<unsigned>(self, 0x60) = At<unsigned>(self, 0x60) + 1;
        Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::PendingValue())) = third;
        return;
    }
    if (key != 0x911ab364u) {
        return;
    }
    ::nfs::frontend::ScreenEventQueue::QueueForName(
        reinterpret_cast<const ::nfs::frontend::ScreenPackageStack*>(NFS_OBJ(publishedFrontendController)), 0x8867412du,
        reinterpret_cast<const char*>(At<unsigned>(self, 0x10)), -1, 0xff);
    Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::PendingValue())) = third;
}

}  // namespace nfs::sweep48

NFS_BIND_CODE(0x00559db0, nfs::sweep48::HandlePane_559db0);
NFS_DIAGNOSTIC_CODE(0x00559db0, nfs::sweep48::HandlePane_559db0);
