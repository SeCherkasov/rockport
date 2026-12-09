#include "game/sim/interface_list_storage.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// HideEverySingleHud, zFe2.obj.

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

using Plain5334f0Fn = void NFS_THISCALL(void* self);

}  // namespace

// 0x0057D0F0, 49 bytes. HideEverySingleHud: every HUD of the vector at
// 0x0092FD8C (begin) / 0x0092FD94 (count) runs its slot +0xC; both words
// are re-read after every call. cdecl, bare `ret`.
void HideEverySingleHud_57d0f0() {
    void** hud = Global<void**>(NFS_AT(loadReceiverRegistry, __builtin_offsetof(::nfs::copy::InterfaceListLayout, data)));
    while (hud != Global<void**>(NFS_AT(loadReceiverRegistry, __builtin_offsetof(::nfs::copy::InterfaceListLayout, data))) + Global<int>(NFS_AT(loadReceiverRegistry, __builtin_offsetof(::nfs::copy::InterfaceListLayout, count)))) {
        void* const object = *hud;
        Slot<Plain5334f0Fn>(object, 0xc)(object);
        ++hud;
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0057d0f0, nfs::frontend::HideEverySingleHud_57d0f0);
NFS_DIAGNOSTIC_CODE(0x0057d0f0, nfs::frontend::HideEverySingleHud_57d0f0);
