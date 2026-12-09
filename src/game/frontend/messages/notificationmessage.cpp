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



// NotificationMessage, zFe.obj.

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

// 0x00535480, 54 bytes. Notification handler, the first word unread: on
// 0x0C407210 the front end ([0x0091CADC]) queues the package named at
// 0x0089AEA4 with this screen and two zeros (cFEng::QueuePackagePush
// 0x005257F0, thiscall, `ret 0x10`); on 0xDA5B8712 byte +0x9 of
// [0x0091CA68] is cleared. thiscall, `ret 0x8`.
using Push535480Fn = void NFS_THISCALL(void* self, const char* name,
                                       void* screen, unsigned a, unsigned b);

void NFS_THISCALL NotificationMessage_535480(void* self, unsigned,
                                             unsigned message) {
    if (message == 0x0c407210u) {
        ::nfs::frontend::ScreenPackageStack::PushAs<Push535480Fn>(
            NFS_OBJ(publishedFrontendController),
            reinterpret_cast<const char*>(NFS_AT(rdata_0089AEA4)), self, 0, 0);
        return;
    }
    if (message == 0xda5b8712u) {
        At<unsigned char>(NFS_OBJ(bss_0091CA68), 0x9) = 0;
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00535480, nfs::frontend::NotificationMessage_535480);
NFS_DIAGNOSTIC_CODE(0x00535480, nfs::frontend::NotificationMessage_535480);
