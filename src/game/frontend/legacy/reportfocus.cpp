#include "game/frontend/online/game_room_screen.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend



// ReportFocus, zFe.obj.

namespace nfs::sweep48 {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
using SelfKeyFn = void NFS_THISCALL(void* self, unsigned key);            // 4

}  // namespace

// ---------------------------------------------------------------------
// 0x0054ACE0 -- tell the screen whether it kept the focus. With the flag set
// the current row is notified; with it clear, the byte at +0x117C says the
// screen was already dismissed and 0x00537970 is skipped.
// ---------------------------------------------------------------------
void NFS_THISCALL ReportFocus_54ace0(void* self, unsigned char kept) {
    if (kept != 0) {
        void* current = At<void*>(self, 0x5c);
        if (current != nullptr) {
            ::nfs::CodeAt<SelfKeyFn>(0x00586760u)(current, 0x7ab5521au);
        }
        return;
    }
    if (At<unsigned char>(self, 0x117c) == 0) {
        static_cast<::nfs::frontend::OnlineGameRoomScreen*>(self)->UpdateSelectionLabel();
    }
}

}  // namespace nfs::sweep48

NFS_BIND_CODE(0x0054ace0, nfs::sweep48::ReportFocus_54ace0);
NFS_DIAGNOSTIC_CODE(0x0054ace0, nfs::sweep48::ReportFocus_54ace0);
