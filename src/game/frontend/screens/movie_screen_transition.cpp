#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/widescreen.h"
#include "game/frontend/screens/movie_screen_transition.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/loading/events.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str {
int Compare(const char* left, const char* right);
}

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

using CopyName = char*(char* destination, const char* source, int count);
using CompareNames = int(const char* first, const char* second);
using QueuePackage = void NFS_THISCALL(void* engine, const char* name,
                                       unsigned a, unsigned b, unsigned c);
}  // namespace

void MovieScreenTransition::PublishMovieName(const char* name) {
    NFS_OBJ(bss_0091C270, .text[0]) = 0;
    ::nfs::CodeAt<CopyName>(0x00460ca0u)(
        &NFS_OBJ(data_008F3750, .text[0]), name, 0x3f);
    NFS_OBJ(data_008F3750, .text[0x3f]) = '\0';
}

bool MovieScreenTransition::ReplacesActivePackage() {
    // Hold the engine before reading the current loading package name.
    void* const engine = NFS_OBJ(publishedFrontendController);
    const char* const current = LoadingScreenEvent::CurrentPackageName();
    const unsigned list = At<unsigned>(engine, 0x0) + 0xd8u;
    bool replace = false;
    if (list != 0) {
        for (void* node = At<void*>(reinterpret_cast<void*>(list), 0xc);
             node != nullptr; node = At<void*>(node, 0x8)) {
            if (At<unsigned>(node, 0x20) != 0) {
                replace = ::nfs::Named<CompareNames>(&::nfs::str::Compare)(
                              current, At<const char*>(node, 0xc)) == 0;
                break;
            }
        }
    }
    return replace;
}

const char* MovieScreenTransition::SelectMoviePackage() {
    return widescreen::SelectRetailIntroMoviePackage();
}

void MovieScreenTransition::Enqueue(Opening opening) {
    // Read the engine again after selecting the format. No queue reply is
    // consumed by this request's established void boundary.
    if (opening.replace) {
        ScreenPackageStack::SwitchAs<QueuePackage>(
            NFS_OBJ(publishedFrontendController), opening.package, 0, 0, 0);
    } else {
        ScreenPackageStack::PushAs<QueuePackage>(
            NFS_OBJ(publishedFrontendController), opening.package, 0, 0, 0);
    }
}

// Original PlayMovie 0x525C20: cdecl, one name pointer, bare RET, no result.
void MovieScreenTransition::Request(const char* name) {
    PublishMovieName(name);
    const bool replace = ReplacesActivePackage();
    const char* const package = SelectMoviePackage();
    Enqueue({replace, package});
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00525c20, nfs::frontend::MovieScreenTransition::Request);
NFS_DIAGNOSTIC_CODE(0x00525c20, nfs::frontend::MovieScreenTransition::Request);
