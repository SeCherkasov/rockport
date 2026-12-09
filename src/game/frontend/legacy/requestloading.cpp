#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/in_game_movie_screens.h"
#include "game/frontend/screens/movie_request_state.h"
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
unsigned char NFS_THISCALL NameMatches_516b90(void* self, const char* name);
}  // namespace nfs::frontend
namespace nfs::str {
}  // namespace nfs::str



// RequestLoading, zFe2.obj.

namespace nfs::frontend {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x0057E470, 125 bytes. Loading screen request: the name is copied into
// 0x8f3f40 (bStrNCpy, 0x40), the flag 0x91cf68 set, and the loading
// package (0x897354 on widescreen by 0x4fb000, else 0x8973b4) replaces
// the package named at 0x8f4318 when that one is in control (0x516b90,
// switch 0x525940), else is pushed (0x5257f0); both with 0, 0, 0 on the
// object held at 0x91cadc. Cdecl, bare ret.
void RequestLoading_57e470(const char* name) {
    using InControlFn = unsigned char NFS_THISCALL(void*, const char*);
    using ShowFn = void NFS_THISCALL(void*, const char*, int, int, int);
    MovieRequestState::CopyBounded(MovieRequestState::LoadingName(), name);
    const char* const current = Global<const char*>(NFS_AT(data_008F4318));
    MovieRequestState::SetActive(true);
    if (::nfs::Named<InControlFn>(&::nfs::frontend::NameMatches_516b90)(NFS_OBJ(publishedFrontendController),
                                         current) != 0) {
        const char* const package = InGameAnyMovieScreen::SelectPackageName();
        ::nfs::frontend::ScreenPackageStack::SwitchAs<ShowFn>(NFS_OBJ(publishedFrontendController), package, 0,
                                    0, 0);
        return;
    }
    const char* const package = InGameAnyMovieScreen::SelectPackageName();
    ::nfs::frontend::ScreenPackageStack::PushAs<ShowFn>(NFS_OBJ(publishedFrontendController), package, 0, 0,
                                0);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0057e470, nfs::frontend::RequestLoading_57e470);
NFS_DIAGNOSTIC_CODE(0x0057e470, nfs::frontend::RequestLoading_57e470);
