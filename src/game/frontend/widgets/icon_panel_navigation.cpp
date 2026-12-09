#include "core/hook.h"
#include "game/frontend/widgets/icon_panel.h"

namespace nfs::frontend {
namespace {
template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    auto* const vtable = *static_cast<void**>(object);
    return *reinterpret_cast<Fn**>(static_cast<unsigned char*>(vtable) + offset);
}

using ScrollFn = unsigned NFS_THISCALL(void*, int);
}  // namespace

unsigned IconPanel::Scroll(int step) {
    auto* const self = static_cast<void*>(this);
    const unsigned char wrap =
        static_cast<volatile IconPanel*>(this)->wrap;
    const unsigned slot = wrap != 0 ? 0x38u : 0x34u;
    return Slot<ScrollFn>(self, slot)(self, step);
}

unsigned NFS_THISCALL IconPanel::ScrollNextStorage(IconPanel* panel) {
    return panel->Scroll(1);
}
unsigned NFS_THISCALL IconPanel::ScrollPreviousStorage(IconPanel* panel) {
    return panel->Scroll(-1);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00566f10, nfs::frontend::IconPanel::ScrollNextStorage);
NFS_DIAGNOSTIC_CODE(0x00566f10, nfs::frontend::IconPanel::ScrollNextStorage);

NFS_BIND_CODE(0x00566f30, nfs::frontend::IconPanel::ScrollPreviousStorage);
NFS_DIAGNOSTIC_CODE(0x00566f30, nfs::frontend::IconPanel::ScrollPreviousStorage);
