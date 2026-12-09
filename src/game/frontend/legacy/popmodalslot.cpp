#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/modal_presentation_state.h"
#include "game/frontend/engine/fengine.h"
#include "game/frontend/flow/boot_flow_manager.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/screens/controller_unplugged_screen.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend



// HandleBack, PopModalSlot, zFe.obj.

namespace nfs::frontend {
int IndexOfBit_572ff0(unsigned mask);
}  // namespace nfs::frontend

namespace nfs::frontend {void NFS_THISCALL StepBackThenCall_58ec50(void* self);
}  // namespace nfs::frontend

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

unsigned char* Bytes(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}
using PopScreenFn = void NFS_THISCALL(void* self, int how);               // 4

// ds:0x0091CADC is the frontend's screen stack; every screen in this band
// reaches it through this one word, and it is the operand of the `mov ecx`
// that precedes each of these calls.
inline void* ScreenStack() {
    return NFS_OBJ(publishedFrontendController);
}

}  // namespace

// ---------------------------------------------------------------------
// 0x00542610 -- pop the modal for one numbered player slot. ds:0x0091CAE0
// points at the eight one-byte slots, which start at +2 of it; -1 clears
// nothing, 4 clears all eight as two unaligned dwords, and any other index
// clears just its own byte. The screen goes away only once all eight are
// clear, and the depth counter falls either way.
// ---------------------------------------------------------------------
void NFS_THISCALL PopModalSlot_542610(void* self, int slot) {
    At<::nfs::frontend::FEngine*>(self, 0x00)->QueuePackagePop();
    At<unsigned char>(At<void*>(self, 0x00), 0x524c) = 0;

    void* slots = NFS_OBJ(bss_0091CAE0);
    if (slot != -1) {
        if (slot == 4) {
            At<unsigned>(slots, 2) = 0;
            At<unsigned>(slots, 6) = 0;
        } else {
            Bytes(slots, 2)[slot] = 0;
        }
    }

    if (At<unsigned char>(self, 4) != 0) {
        int index = 0;
        while (Bytes(slots, 2)[index] == 0) {
            ++index;
            if (index >= 8) {
                ::nfs::CodeAt<PopScreenFn>(0x00525790u)(self, 1);
                break;
            }
        }
        --::nfs::frontend::ModalPackageDepthStorage();
    }
}

// ---------------------------------------------------------------------
// 0x00549420 -- one message only. +0x2C at -1 means no player slot owns this
// screen, and then the back step goes through 0x0056AD60's object; otherwise
// the third argument is a bit mask and its index names the slot to pop.
// ---------------------------------------------------------------------
void NFS_THISCALL HandleBack_549420(void* self, unsigned message, unsigned,
                                    unsigned mask, unsigned) {
    auto* const obj = static_cast<::nfs::frontend::ControllerUnpluggedScreen*>(self);
    if (message != 0xebfcda65u) {
        return;
    }
    if (obj->field_2c == -1) {
        ::nfs::frontend::StepBackThenCall_58ec50(
            ::nfs::frontend::BootFlowManager::Current());
        return;
    }
    PopModalSlot_542610(ScreenStack(),
                        ::nfs::frontend::IndexOfBit_572ff0(mask));
}

}  // namespace nfs::sweep48

NFS_BIND_CODE(0x00542610, nfs::sweep48::PopModalSlot_542610);
NFS_DIAGNOSTIC_CODE(0x00542610, nfs::sweep48::PopModalSlot_542610);
NFS_BIND_CODE(0x00549420, nfs::sweep48::HandleBack_549420);
NFS_DIAGNOSTIC_CODE(0x00549420, nfs::sweep48::HandleBack_549420);
