#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_event_post.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend



// AnnounceHeldScreen, zFe.obj.

namespace nfs::frontend {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x00524540. Remember the caller's word at +0xF0 and announce the screen the
// object holds at +0x10 to whatever the game has at 0x0091CADC.
void* NFS_THISCALL AnnounceHeldScreen_524540(void* self, void* source) {
    At<void*>(self, 0xf0) = At<void*>(source, 0xc);
    return reinterpret_cast<void*>(ScreenEventQueue::QueueForName(
            reinterpret_cast<const ScreenPackageStack*>(NFS_OBJ(publishedFrontendController)), 0x4b52b8a1u,
            static_cast<const char*>(At<void*>(self, 0x10)), -1, 0xff));
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00524540, nfs::frontend::AnnounceHeldScreen_524540);
NFS_DIAGNOSTIC_CODE(0x00524540, nfs::frontend::AnnounceHeldScreen_524540);
