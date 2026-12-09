#include "game/frontend/screens/modal_presentation_state.h"
#include "game/frontend/engine/fengine.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/legacy/cfeng.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend



// PopModal, zFe.obj.

namespace nfs::sweep48 {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
using PopScreenFn = void NFS_THISCALL(void* self, int how);               // 4

}  // namespace

// ---------------------------------------------------------------------
// 0x005425D0 -- pop the modal pushed above, when it occupies no numbered slot.
// ---------------------------------------------------------------------
void NFS_THISCALL PopModal_5425d0(void* self) {
    auto* const cfeng = static_cast<::nfs::frontend::cFEng*>(self);
    At<::nfs::frontend::FEngine*>(self, 0x00)->QueuePackagePop();
    At<unsigned char>(At<void*>(self, 0x00), 0x524c) = 0;
    if (cfeng->field_4 != 0) {
        ::nfs::CodeAt<PopScreenFn>(0x00525790u)(self, 1);
        if (::nfs::frontend::ReadModalPackageDepth() > 0) {
            --::nfs::frontend::ModalPackageDepthStorage();
        }
    }
}

}  // namespace nfs::sweep48

NFS_BIND_CODE(0x005425d0, nfs::sweep48::PopModal_5425d0);
NFS_DIAGNOSTIC_CODE(0x005425d0, nfs::sweep48::PopModal_5425d0);
