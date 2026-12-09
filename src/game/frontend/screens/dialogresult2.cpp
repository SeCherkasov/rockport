#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/online/online_contact_ui_state.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/screens/screen_stack.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend



// Result, zFe.obj.

// A dialog screen's result handler from zFe.obj.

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

// 0x0053FF60, 185 bytes. thiscall, two stack words (the first unread, the
// second the result code: `[esp+0xc]` under one push after the `ret 0x4`
// callee has taken its own), `ret 0x8`, no answer.
//
// 0x0053F560 (thiscall, `ret 0x4`) runs with 0 first.
// - Code 0: cFEng::QueueMessage (0x00516BE0, thiscall, `ret 0x10`) on the
//   engine at 0x0091CADC sends 0xFA94652C to the word at 0x008F32B0 with
//   0xFFFFFFFF and 0xFF; +0xEC becomes 2 and the word at 0x0091CA90 1.
//   Then, each step guarded against null: cFEng::FindPackage (0x00516AF0,
//   thiscall, `ret 0x4`) with the name at +0x10, FEPackage::FindObjectByHash
//   (0x005B8550, thiscall, `ret 0x4`) with 0x47FF4E7C, FEObject::FindScript
//   (0x005B1360, thiscall, `ret 0x4`) with 0xDE6EFF34; the script is made
//   current by FEObject::SetScript (0x005B8400, thiscall, `ret 0x8`) with 0
//   and its +0x10 cleared.
// - Any other code: nothing when the byte +0xF6 is set and the code is
//   0xFFFFFF94; otherwise 0x00513B50 (cdecl, two words) reports the code
//   against the name at +0x10.
using Result53ff60CloseFn = void NFS_THISCALL(void* self, int value);
using Result53ff60ReportFn = void(const void* name, int code);

void NFS_THISCALL Result_53ff60(void* self, unsigned, int code) {
    ::nfs::CodeAt<Result53ff60CloseFn>(0x0053f560u)(self, 0);
    if (code != 0) {
        if (At<unsigned char>(self, 0xf6) != 0 && code == -0x6c) {
            return;
        }
        ::nfs::CodeAt<Result53ff60ReportFn>(0x00513b50u)(At<void*>(self, 0x10), code);
        return;
    }
    ScreenEventQueue::QueueForName(
        reinterpret_cast<const ScreenPackageStack*>(NFS_OBJ(publishedFrontendController)), 0xfa94652cu,
        static_cast<const char*>(NFS_OBJ(data_008F32B0)), -1, 0xff);
    At<int>(self, 0xec) = 2;
    ::nfs::frontend::OnlineContactUiState::RefreshPending() = 1;
    void* const name = At<void*>(self, 0x10);
    if (name == nullptr) {
        return;
    }
    void* const package =
        ScreenPackageStack::FindCurrentPackage(static_cast<const char*>(name));
    if (package == nullptr) {
        return;
    }
    void* const object =
        static_cast<FEPackage*>(package)->FindObjectByHash(0x47ff4e7cu);
    if (object == nullptr) {
        return;
    }
    void* const script =
        static_cast<FEObject*>(object)->FindScript(
            reinterpret_cast<const void*>(0xde6eff34u));
    if (script == nullptr) {
        return;
    }
    static_cast<FEObject*>(object)->MakeScriptCurrent(script, 0);
    At<unsigned>(script, 0x10) = 0;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0053ff60, nfs::frontend::Result_53ff60);
NFS_DIAGNOSTIC_CODE(0x0053ff60, nfs::frontend::Result_53ff60);
