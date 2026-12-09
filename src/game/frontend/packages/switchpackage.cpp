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



// SwitchPackage, zFe.obj.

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
using Word5334f0Fn = void NFS_THISCALL(void* self, int word);

}  // namespace

// 0x005334F0, 49 bytes. Switches the front end ([0x0091CADC]) to the
// package named by the argument (cFEng::QueuePackageSwitch 0x00525940,
// thiscall, `ret 0x10`, three zeros after it), then deletes the object
// held at [0x0091CA68] through its slot +0x0 with 1 when there is one and
// clears the word. cdecl, bare `ret`.
using Switch5334f0Fn = void NFS_THISCALL(void* self, const char* package,
                                         unsigned a, unsigned b, unsigned c);

void SwitchPackage_5334f0(const char* package) {
    ::nfs::frontend::ScreenPackageStack::SwitchAs<Switch5334f0Fn>(NFS_OBJ(publishedFrontendController),
                                               package, 0, 0, 0);
    void* const held = NFS_OBJ(bss_0091CA68);
    if (held != nullptr) {
        Slot<Word5334f0Fn>(held, 0x0)(held, 1);
    }
    NFS_OBJ(bss_0091CA68) = nullptr;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005334f0, nfs::frontend::SwitchPackage_5334f0);
NFS_DIAGNOSTIC_CODE(0x005334f0, nfs::frontend::SwitchPackage_5334f0);
