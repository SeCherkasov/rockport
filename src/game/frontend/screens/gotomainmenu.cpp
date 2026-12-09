#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/net/link/network_link_runtime.h"
#include "game/net/sessions/session_ring_owner.h"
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
namespace nfs::str {
int Compare(const char* left, const char* right);
}  // namespace nfs::str
namespace nfs::sweep52 {
void NFS_THISCALL Purge_525a70(void* self, const char* name);
}  // namespace nfs::sweep52



// GoToMainMenu, zFe.obj.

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

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x00533460, 139 bytes. Resets 0x009B42A4 (0x007A0F50, thiscall, no
// words), deletes the object held at 0x0091CA68 through its first slot
// (thiscall, one word: 1) and clears the holder. With a package name: the
// first entry of the list at +0xD8 of the object the engine (0x0091CADC)
// points to whose +0x20 is set (walk by +0x8; the list pointer itself is
// null-checked as the original does) is compared with the name by bStrCmp
// (0x00460D20, cdecl); when it differs, 0x00525A70 (thiscall, `ret 0x4`)
// gets the name. Then cFEng::QueuePackageSwitch (0x00525940, `ret 0x10`)
// to "MainMenu.fng" (0x0089AE54) with 0, 0xFF, 0. No name: nothing more.
// cdecl, one word, `ret`.
using Delete533460Fn = void NFS_THISCALL(void* self, int flags);
using Compare533460Fn = int(const char* left, const char* right);
using Mark533460Fn = void NFS_THISCALL(void* engine, const char* name);
using Switch533460Fn = void NFS_THISCALL(void* engine, const char* name,
                                         int arg1, int arg2, int arg3);

void GoToMainMenu_533460(const char* name) {
    ::nfs::net::NetworkLinkRuntime::Shutdown(reinterpret_cast<::nfs::net::OnlineSessionRuntimePrefix*>(::nfs::net::SessionRingOwner::GlobalAddress()));
    void* const held = NFS_OBJ(bss_0091CA68);
    if (held != nullptr) {
        Slot<Delete533460Fn>(held, 0x0)(held, 1);
    }
    NFS_OBJ(bss_0091CA68) = nullptr;
    if (name == nullptr) {
        return;
    }
    unsigned char* const list =
        At<unsigned char*>(NFS_OBJ(publishedFrontendController), 0x0) + 0xd8;
    if (list != nullptr) {
        for (unsigned char* node = At<unsigned char*>(list, 0xc);
             node != nullptr; node = At<unsigned char*>(node, 0x8)) {
            if (At<void*>(node, 0x20) == nullptr) {
                continue;
            }
            if (::nfs::Named<Compare533460Fn>(&::nfs::str::Compare)(
                    At<const char*>(node, 0xc), name) != 0) {
                ::nfs::Named<Mark533460Fn>(&::nfs::sweep52::Purge_525a70)(NFS_OBJ(publishedFrontendController),
                                                  name);
            }
            break;
        }
    }
    ::nfs::frontend::ScreenPackageStack::SwitchAs<Switch533460Fn>(
        NFS_OBJ(publishedFrontendController), reinterpret_cast<const char*>(NFS_AT(rdata_0089AE54)),
        0, 0xff, 0);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00533460, nfs::frontend::GoToMainMenu_533460);
NFS_DIAGNOSTIC_CODE(0x00533460, nfs::frontend::GoToMainMenu_533460);
