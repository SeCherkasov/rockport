#include "game/frontend/engine/frontend_controller_slot.h"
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



// QueueScreen, EA library unit 03.

namespace nfs::frontend {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x007A60B0, 34 bytes. Stores the argument at 0x00905ED4 and queues the
// package named by the pointer at 0x00905ED0 on the front end (0x0091CADC)
// with 0x005257F0 (thiscall, ret 0x10: name, 0, 0, 0). cdecl, `ret`.
using Queue7a60b0Fn = void NFS_THISCALL(void* fe, void* name, void* payload,
                                        void* extra, unsigned quiet);

void QueueScreen_7a60b0(unsigned value) {
    void* const name = NFS_OBJ(data_00905ED0);
    Global<unsigned>(NFS_AT(data_00905ED4)) = value;
    ::nfs::frontend::ScreenPackageStack::PushAs<Queue7a60b0Fn>(NFS_OBJ(publishedFrontendController), name,
                                       nullptr, nullptr, 0u);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007a60b0, nfs::frontend::QueueScreen_7a60b0);
NFS_DIAGNOSTIC_CODE(0x007a60b0, nfs::frontend::QueueScreen_7a60b0);
