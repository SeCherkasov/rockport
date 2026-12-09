#pragma once

#include <cstddef>

namespace nfs::message { struct ActionQueue; }
namespace nfs::frontend {

// The frontend owns one queue. Player-slot aliases retain the input protocol's
// raw indexing; only PublishEvents is restricted to the single frontend slot.
struct JoyInput {
    static JoyInput* Construct(void* storage);
    static JoyInput* Current();
    message::ActionQueue*& Queue(int slot = 0);
    bool BindControllers();
    void PublishEvents();
    void Deactivate();

    message::ActionQueue* queue;
};
static_assert(sizeof(JoyInput) == 4);
static_assert(offsetof(JoyInput, queue) == 0);
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern JoyInput* currentJoyInput __asm__("currentJoyInput");
#endif

[[gnu::always_inline]] inline JoyInput*& CurrentJoyInputSlot() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return currentJoyInput;
#else
    return *reinterpret_cast<JoyInput**>(0x0091cad0u);
#endif
}

JoyInput* InitializeJoyInput();

}  // namespace nfs::frontend
