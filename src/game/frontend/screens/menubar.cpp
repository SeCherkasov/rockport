#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/time/published_clock_ticks.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/screens/screen_event_post.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/legacy/class_008a0f3c.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend



// 0x0056AC20 -- the message handler of the PC menu bar, slot 4 of
// vtable_008A0F30. thiscall with four words on the stack (`ret 0x10`), of which
// it reads the first two: the message and the record it carries.
//
// The guard in front of everything is the same word twice: the screen at +0x2C
// and the global at 0x00925B14. While they are the same screen this handler
// does nothing at all -- it is the bar of the screen that is already on top,
// and the messages below are for the one underneath.

namespace nfs::frontend {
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

// 0x0056AC20, 251 bytes.
void NFS_THISCALL HandleMenuBar_56ac20(void* self, unsigned message,
                                       void* payload, unsigned, unsigned) {
    auto* const screen = static_cast<::nfs::frontend::Class_008A0F3C*>(self);
    if (At<void*>(self, 0x2c) == Global<void*>(NFS_AT(publishedWallClockTicks))) {
        return;
    }

    if (message == 0xc407210u) {
        if (At<unsigned>(payload, 0x10) != 0xb8a7c6ccu) {
            return;
        }
        ::nfs::frontend::ScreenPackageStack::PopAs<void NFS_THISCALL(void*, int)>(
            NFS_OBJ(publishedFrontendController), 1);
        PostScreenEvent(NFS_OBJ(publishedFrontendController), screen->field_44,
                        screen->field_38, 0xff);
        PostScreenEvent(NFS_OBJ(publishedFrontendController), screen->field_44,
                        reinterpret_cast<const char*>(NFS_AT(rdata_008A0678)), 0xff);
        ScreenEventQueue::QueueWithDefaultCommand(
            reinterpret_cast<const ScreenPackageStack*>(NFS_OBJ(publishedFrontendController)), 0x7f6c5142u,
            screen->field_38, 0);
        return;
    }

    if (message == 0x35f8620bu) {
        // 0x00515EF0 is ours (nfs::frontend::Get8c_515ef0); cdecl, one word.
        void* const found = ::nfs::CodeAt<void*(void*)>(0x00515ef0u)(
            screen->field_10);
        if (payload != found) {
            return;
        }
        // 0x00514D10 -- cdecl, three words; ours
        // (nfs::frontend::SelectEntryByKey).
        ::nfs::frontend::FEObject::SelectScriptByHash(
            reinterpret_cast<::nfs::frontend::FEObject*>(payload), 0x249db7b7u, 1);
        return;
    }

    if (message == 0x911ab364u) {
        ::nfs::frontend::ScreenPackageStack::PopAs<void NFS_THISCALL(void*, int)>(
            NFS_OBJ(publishedFrontendController), 1);
        PostScreenEvent(NFS_OBJ(publishedFrontendController), screen->field_48,
                        screen->field_38, 0xff);
        ScreenEventQueue::QueueWithDefaultCommand(
            reinterpret_cast<const ScreenPackageStack*>(NFS_OBJ(publishedFrontendController)), 0x7f6c5142u,
            screen->field_38, 0);
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0056ac20, nfs::frontend::HandleMenuBar_56ac20);
NFS_DIAGNOSTIC_CODE(0x0056ac20, nfs::frontend::HandleMenuBar_56ac20);
