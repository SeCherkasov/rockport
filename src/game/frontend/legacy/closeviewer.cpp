#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/garage/main_screen.h"
#include "game/frontend/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void NFS_THISCALL Send_4aefe0(void* /*self*/, unsigned unused);
}  // namespace nfs::audio
namespace nfs::frontend {
}  // namespace nfs::frontend



// CloseViewer, zFe2.obj.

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

// 0x0056AD30, 45 bytes. Deletes the car viewer held at 0x91CF48 through
// its slot 0 with 1, clears the pointer and shows all cars (0x7A2940);
// then, viewer or not, the front-end music restarts: 0x4AEFE0 with -1
// (it pops one word and never reads ecx, see `lea ecx` at 0x004AEFF9).
// Cdecl, no arguments, `ret`; the caller 0x00516F58 ignores eax.
void CloseViewer_56ad30() {
    using DeleteFn = void NFS_THISCALL(void* self, int flags);
    using ShowFn = void* ();
using MusicFn = void NFS_THISCALL (void* /*self*/, unsigned unused);
    void* const viewer = NFS_OBJ(bss_0091CF48);
    if (viewer != nullptr) {
        Slot<DeleteFn>(viewer, 0x0)(viewer, 1);
        NFS_OBJ(bss_0091CF48) = nullptr;
        GarageMainScreen::QueueReturnEvent();
    }
    ::nfs::Named<MusicFn>(&::nfs::audio::Send_4aefe0)(nullptr, 0xffffffffu);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0056ad30, nfs::frontend::CloseViewer_56ad30);
NFS_DIAGNOSTIC_CODE(0x0056ad30, nfs::frontend::CloseViewer_56ad30);
