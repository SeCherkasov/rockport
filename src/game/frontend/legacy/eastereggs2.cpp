#include "core/original_data/shared/easter_eggs_and_average_dispatch.h"
#include "game/message/queues/actionqueue.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/memory/release_transport.h"
#include "game/memory/scalar_deleting_entry.h"
#include "game/frontend/legacy/eastereggs.h"
#include "core/original_data/shared/objects.h"

#include "game/memory/legacy/memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::message {
void NFS_THISCALL Destroy_6466b0(void* self);
}  // namespace nfs::message



// EasterEggs, zMisc.obj: the object at 0x008F8408. Belongs next to
// frontend/eastereggs.cpp.

namespace nfs::frontend {

__attribute__((naked, noipa))
EasterEggs* NFS_THISCALL DeleteEasterEggs(EasterEggs*, unsigned) {
    NFS_DELETE_AFTER_BASE_DISPATCH(NFS_AT(easterEggsBaseDispatch), &memory::runtime::ReleaseUnspecified);
}

// 0x006466B0, ActionQueue destructor (message/destroyconstruct.cpp): thiscall,
// no stack words.
using DestroyQueue65c2a0Fn = void NFS_THISCALL(void* queue);

// 0x0065C2A0, 54 bytes. The reference map names it EasterEggs::UnActivate;
// its one caller, Destroy_57dc30, passes 0x008F8408. The action queue at
// +0x4, when there is one, is destroyed (0x006466B0) and its 0x28C bytes go
// back to gFastMem; the field itself is not cleared. Then the bytes +0x8
// and +0x9 and the words +0xC and +0x38 are zeroed on either path.
// Thiscall, no stack words, bare `ret`.
void NFS_THISCALL UnActivate_65c2a0(void* self) {
    auto* const easterEggs = static_cast<::nfs::frontend::EasterEggs*>(self);
    void* const queue = easterEggs->field_4;
    if (queue != nullptr) {
        reinterpret_cast<::nfs::message::ActionQueue*>(queue)->Destroy();
        ::nfs::memory::FastMemFree(::nfs::memory::kFastMem, queue, 0x28cu, nullptr);
    }
    easterEggs->field_8 = 0;
    easterEggs->field_9 = 0;
    easterEggs->field_c = 0u;
    easterEggs->field_38 = 0u;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0065c2a0, nfs::frontend::UnActivate_65c2a0);
NFS_DIAGNOSTIC_CODE(0x0065c2a0, nfs::frontend::UnActivate_65c2a0);
NFS_BIND_CODE(0x0065c1f0, nfs::frontend::DeleteEasterEggs);
NFS_DIAGNOSTIC_CODE(0x0065c1f0, nfs::frontend::DeleteEasterEggs);
