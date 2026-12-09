#include "game/frontend/input/joy_input.h"
#include "game/message/queues/actionqueue.h"
#include "game/memory/legacy/memory.h"
#include "game/memory/runtime_memory.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <new>

namespace nfs::frontend {
JoyInput* JoyInput::Current() {
    return CurrentJoyInputSlot();
}
message::ActionQueue*& JoyInput::Queue(int slot) {
    return *reinterpret_cast<message::ActionQueue**>(
        reinterpret_cast<unsigned>(this) + static_cast<unsigned>(slot) * 4u);
}
JoyInput* JoyInput::Construct(void* storage) {
    auto* const self = ::new (storage) JoyInput;
    void* const block = memory::PoolAlloc(sizeof(message::ActionQueue), nullptr);
    auto* const queue = block == nullptr ? nullptr : message::ActionQueue::Construct(
        block, 0, 0x82d21520u, reinterpret_cast<const void*>(NFS_AT(rdata_0089B370)), 0);
    // The original constructor's sole unwind callback (86e340 -> 50ddc0)
    // is empty. It neither destroys nor frees the pending allocation.
    self->queue = queue;
    queue->SetEnabled(1);
    self->Queue()->ActiveDevice();
    return self;
}
void JoyInput::Deactivate() {
    Queue()->SetEnabled(0);
    Queue()->Reset();
}
JoyInput* InitializeJoyInput() {
    void* const block = memory::runtime::Allocate(sizeof(JoyInput));
    auto* const built = block == nullptr ? nullptr : JoyInput::Construct(block);
    CurrentJoyInputSlot() = built;
    return built;
}
void* NFS_THISCALL Construct_514960(void* self) { return JoyInput::Construct(self); }
}  // namespace nfs::frontend
NFS_BIND_CODE(0x00514960, nfs::frontend::Construct_514960);
NFS_DIAGNOSTIC_CODE(0x00514960, nfs::frontend::Construct_514960);
NFS_BIND_CODE(0x00516d70, nfs::frontend::InitializeJoyInput);
NFS_DIAGNOSTIC_CODE(0x00516d70, nfs::frontend::InitializeJoyInput);
