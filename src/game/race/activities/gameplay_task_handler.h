#pragma once

#include "core/original.h"

#include <cstddef>

namespace nfs::race {

// A borrowed task-handler prefix. GameplayActivity itself ends at +0x40;
// the task kind belongs to this observed receiver, not to that base layout.
struct __attribute__((may_alias)) GameplayTaskHandler {
    unsigned char unknown_00[0x40];
    void* taskKind;

    static bool NFS_THISCALL OnTask(GameplayTaskHandler* handler, void* kind,
                                   void* payload);

private:
    static void DispatchGameplayNotification(void* scratch);
};

static_assert(offsetof(GameplayTaskHandler, taskKind) == 0x40);

}  // namespace nfs::race
