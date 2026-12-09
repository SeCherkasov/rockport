#include "game/frontend/input/action_queue_channels.h"
#include "game/message/queues/actionqueue.h"

namespace nfs::frontend {

message::ActionQueue* ActionQueueChannels::QueueAt(unsigned index) const {
    typedef message::ActionQueue* QueuePointer __attribute__((may_alias));
    const unsigned address = reinterpret_cast<unsigned>(this) + index * 4u;
    return *reinterpret_cast<QueuePointer const volatile*>(address);
}

void NFS_THISCALL ActionQueueChannels::Drain(ActionQueueChannels* self) {
    message::ActionQueue* const initial = self->QueueAt(0);
    if (initial == nullptr || initial->IsEmpty()) return;
    do {
        self->QueueAt(0)->Advance();
    } while (!self->QueueAt(0)->IsEmpty());
}

void ActionQueueChannels::ResetFromCells(
    ActionQueueChannels* self, unsigned heldIndex,
    const volatile unsigned char* originalFlag) {
    const unsigned slot = heldIndex == 4u ? 0u : heldIndex;
    self->QueueAt(slot)->SetEnabled(0);
    // Both the actual flag cell and the channel pointer may change in that call.
    if (*originalFlag != 0) self->QueueAt(slot)->Reset();
}

unsigned char NFS_THISCALL ActionQueueChannels::ActiveDevice(
    ActionQueueChannels* self, unsigned index) {
    return self->QueueAt(index)->ActiveDevice();
}

bool NFS_THISCALL ActionQueueChannels::IsEnabled(
    ActionQueueChannels* self, unsigned index) {
    if (index == 4u) {
        // The original sentinel branch visits exactly one channel.
        for (unsigned slot = 0; slot < 1u; ++slot) {
            if (!self->QueueAt(slot)->IsEnabled()) return false;
        }
        return true;
    }
    return self->QueueAt(index)->IsEnabled() != false;
}

}  // namespace nfs::frontend
