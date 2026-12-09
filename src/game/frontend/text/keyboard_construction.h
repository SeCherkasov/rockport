#pragma once
#include "game/frontend/text/fekeyboard.h"

namespace nfs::frontend {
// S is the incoming return-address home. Handler control words stay private;
// native action8735A0 reads the actual selfS-10, not a held self snapshot.
struct __attribute__((may_alias)) KeyboardConstructionFrame {
    unsigned baseSetupArgument;            // S-1c
    unsigned savedEDI;                     // S-18
    unsigned savedESI;                     // S-14
    FEKeyboard* unwindSelf;                // S-10
    unsigned privateNativeMetadata[2];     // S-c/S-8
    int cleanupState;                      // S-4
};
static_assert(offsetof(KeyboardConstructionFrame, unwindSelf) == 0xc);
static_assert(offsetof(KeyboardConstructionFrame, cleanupState) == 0x18);
static_assert(sizeof(KeyboardConstructionFrame) == 0x1c);
}  // namespace nfs::frontend
