#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_event_post.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/legacy/class_0089c360.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend



// AcceptChange, zFe.obj.

namespace nfs::sweep48 {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// ---------------------------------------------------------------------
// 0x00552C50 -- accept or refuse a change. The three values 0x0054E760 is
// asked about are the second and third arguments and this screen's +0x2C; a
// true answer posts 0x0C407210 carrying the first argument. The first
// argument is only read on the accepted path, exactly as the original does.
// ---------------------------------------------------------------------
void NFS_THISCALL AcceptChange_552c50(void* self, unsigned value, void* first,
                                      void* second) {
    auto* const object = static_cast<::nfs::frontend::Class_0089C360*>(self);
    using AskFn = unsigned char(void* first, void* second, void* current);
    using PostFn = void NFS_THISCALL(void* self, unsigned key, unsigned value,
                                     int a, int b);  // ret 0x10

    if (::nfs::CodeAt<AskFn>(0x0054e760u)(first, second,
                                             object->field_2c) == 0) {
        return;
    }
    ::nfs::frontend::ScreenEventQueue::QueueForName(
        reinterpret_cast<const ::nfs::frontend::ScreenPackageStack*>(NFS_OBJ(publishedFrontendController)), 0x0c407210u,
        reinterpret_cast<const char*>(value), -1, 0xff);
}

}  // namespace nfs::sweep48

NFS_BIND_CODE(0x00552c50, nfs::sweep48::AcceptChange_552c50);
NFS_DIAGNOSTIC_CODE(0x00552c50, nfs::sweep48::AcceptChange_552c50);
