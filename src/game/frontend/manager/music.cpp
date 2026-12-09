#include "game/runtime/flow/manager.h"
#include "game/video/playback/movie_playback_state.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/packages/fepackagelist.h"
#include "game/frontend/packages/package_manager.h"
#include "game/frontend/manager/manager.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::message {
void* NFS_THISCALL MControlPathfinder_MControlPathfinder(
    void* self, unsigned char first, unsigned second, unsigned third, unsigned fourth);
}
namespace nfs::frontend {
void NFS_THISCALL Hermes_Message_Deliver(void* self);
}  // namespace nfs::frontend



// FEManager, zFe.obj.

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
// 0x00517070, 145 bytes. FEManager::SetEATraxSecondButton: unless the
// object at 0x0091CB10 is in state 3, 4 or 5 (+0x11C), and unless the
// package 0x0089B5C4 is present (package manager while 0x0091D218 is
// positive, the list [[0x0091CADC]]+0xD8 otherwise), delivers the message
// named 0x008969C0 when 0x00925E90 is 3. Cdecl, bare `ret`.
void FEManager::RefreshMusicButton() {
    void* const owner = Global<::nfs::video::MoviePlayer*>(NFS_ADDR(::nfs::video::MoviePlayback().player));
    if (owner != nullptr) {
        const int state = At<int>(owner, 0x11cu);
        if (state == 3 || state == 4 || state == 5) {
            return;
        }
    }
    const char* const name = reinterpret_cast<const char*>(NFS_AT(rdata_0089B5C4));
    void* found;
    if (Global<int>(NFS_AT(bss_0091D218)) > 0) {
        FEPackageManager* const manager = FEPackageManager::Current();
        found = manager->FindPackage(name);
    } else {
        found = reinterpret_cast<FEPackageList*>(
            At<unsigned char*>(NFS_OBJ(publishedFrontendController), 0x0u) + 0xd8)->FindByName(name);
    }
    if (found != nullptr || Global<int>(NFS_AT(publishedGameFlow, __builtin_offsetof(::nfs::game::GameFlowManager, state))) != 3) {
        return;
    }
    const unsigned hash = ::nfs::HashString(
        reinterpret_cast<const char*>(NFS_AT(rdata_008969BC, 0x4)));
    unsigned storage[8];
    void* const message = ::nfs::message::MControlPathfinder_MControlPathfinder(
        storage, 1, ~0u, 0, 0);
    At<unsigned>(message, 0x4u) = hash;
    Hermes_Message_Deliver(message);
}

}  // namespace nfs::frontend

