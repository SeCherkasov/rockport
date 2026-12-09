#include "core/hook.h"
#include "core/original.h"
#include "game/message/legacy/hermes_message.h"
#include "game/message/observer_slots.h"
#include "game/message/observers/observer_list.h"

namespace nfs::sweep23 {
unsigned long long NFS_STDCALL InterleaveBits_654990(unsigned first, unsigned second);
}

namespace nfs::frontend {

// 0x0065FAF0. The second message word is the first interleave operand.
// A high-half-only key is valid; only the complete zero key is absent.
void NFS_THISCALL Hermes_Message_Deliver(void* self) {
    const auto& message = *static_cast<nfs::message::Hermes_Message*>(self);
    auto* const table = nfs::message::ObserverSlots();
    const unsigned long long key = sweep23::InterleaveBits_654990(
        message.field_4, message.field_0);
    if (key == 0) return;
    auto* const listeners = table->FindListeners(
        static_cast<unsigned>(key), static_cast<unsigned>(key >> 32));
    if (listeners != nullptr) listeners->Notify(self);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0065faf0, nfs::frontend::Hermes_Message_Deliver);
NFS_DIAGNOSTIC_CODE(0x0065faf0, nfs::frontend::Hermes_Message_Deliver);
