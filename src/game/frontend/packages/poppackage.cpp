#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/screens/screen_stack.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend



// PopPackage, zFe.obj.

namespace nfs::frontend {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x00525DB0, 50 bytes. Pops the top package (cFEng::QueuePackagePop
// 0x005258B0 on [0x0091CADC], thiscall, `ret 0x4`, with 1) and, when the
// byte argument is set, queues message 0xC3960EB9 for 0x008F37D0 with -1
// and 0xFF (cFEng::QueueMessage 0x00516BE0, thiscall, `ret 0x10`). cdecl,
// bare `ret`.
using Pop525db0Fn = void NFS_THISCALL(void* self, int word);

void PopPackage_525db0(bool notify) {
    ::nfs::frontend::ScreenPackageStack::PopAs<Pop525db0Fn>(NFS_OBJ(publishedFrontendController), 1);
    if (notify) {
        ScreenEventQueue::QueueForName(
            reinterpret_cast<const ScreenPackageStack*>(NFS_OBJ(publishedFrontendController)), 0xc3960eb9u,
            reinterpret_cast<const char*>(NFS_AT(data_008F37D0)), -1, 0xff);
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00525db0, nfs::frontend::PopPackage_525db0);
NFS_DIAGNOSTIC_CODE(0x00525db0, nfs::frontend::PopPackage_525db0);
