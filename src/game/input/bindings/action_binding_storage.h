#pragma once

#include "game/input/bindings/action_binding_runtime.h"

namespace nfs::input {

inline constexpr unsigned kCaptureSnapshotWords = 0x8cu;
using CaptureSnapshot = unsigned[kCaptureSnapshotWords];
static_assert(sizeof(CaptureSnapshot) == 0x230u);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
struct ActionBindingStorage {
    ActionBindingTable table;
    // These message-state bytes followed the table in the original data.
    unsigned char messageState[4];
};
static_assert(offsetof(ActionBindingStorage, messageState) == 0xf70u);
static_assert(sizeof(ActionBindingStorage) == 0xf74u);

extern ActionBindingStorage actionBindingStorage __asm__("actionBindingStorage");
extern CaptureSnapshot captureSnapshot __asm__("captureSnapshot");
extern ActionBindingTable defaultActionBindings __asm__("defaultActionBindings");
#endif

inline unsigned DefaultActionBindingsAddress() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return reinterpret_cast<unsigned>(&defaultActionBindings);
#else
    return 0x008f6d80u;
#endif
}

}  // namespace nfs::input
