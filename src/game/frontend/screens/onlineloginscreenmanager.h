#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::frontend {

struct OnlineLoginScreenManager;

// Borrowed flow record. Only the two callback slots read by this owner are known.
struct LoginScreenFlowDescriptor {
    using SelectPackage = const char* NFS_THISCALL(OnlineLoginScreenManager* manager);
    unsigned char unk_00[0xc];
    SelectPackage* nextPackage;
    SelectPackage* previousPackage;
};

// Observed prefix only: no constructor, allocation size, or complete lifetime is known.
struct __attribute__((may_alias)) OnlineLoginScreenManager {
    unsigned char unk_00[0x11];
    volatile unsigned char advanceRequested;
    unsigned char unk_12[0x146];
    LoginScreenFlowDescriptor* volatile flow;
    const char* volatile previousStopPackage;
    const char* volatile nextStopPackage;

    static void NFS_THISCALL MoveNext(OnlineLoginScreenManager* manager);
    static void NFS_THISCALL MovePrevious(OnlineLoginScreenManager* manager);

private:
    void SwitchPackage(const char* package);
    static void PublishAndQueue(OnlineLoginScreenManager*, LoginScreenFlowDescriptor*, const char*);
    static void ReleaseCurrentManager();
    static void FinishPrevious();
};

static_assert(offsetof(LoginScreenFlowDescriptor, nextPackage) == 0xc);
static_assert(offsetof(LoginScreenFlowDescriptor, previousPackage) == 0x10);
static_assert(offsetof(OnlineLoginScreenManager, advanceRequested) == 0x11);
static_assert(offsetof(OnlineLoginScreenManager, flow) == 0x158);
static_assert(offsetof(OnlineLoginScreenManager, previousStopPackage) == 0x15c);
static_assert(offsetof(OnlineLoginScreenManager, nextStopPackage) == 0x160);

}  // namespace nfs::frontend
