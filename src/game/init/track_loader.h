#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::init {

// Only the prefix used by the load methods is known. This is not a
// construction, allocation-size, or complete-lifetime contract.
struct TrackLoader {
    unsigned unk_00;
    unsigned operation;  // Live reads and writes inside load stages are explicit asm.

    static void NFS_THISCALL Poll(TrackLoader* self);
    static void NFS_THISCALL Start(TrackLoader* self);
    static void GlobalCallback();
    __attribute__((naked, noipa)) static unsigned Unload();

private:
    __attribute__((noipa, force_align_arg_pointer)) static void ReleaseWorldResources();
    __attribute__((noipa, force_align_arg_pointer)) static void ClearWorldResources();
    __attribute__((noipa, force_align_arg_pointer)) static unsigned FinishUnload();
    static unsigned PollStages(TrackLoader* self);
    static void Begin(TrackLoader* self);
};

struct LoadProgress {
    unsigned volatile callback;
    unsigned char unk_04[0x10];
    unsigned char volatile scopeActive;
    unsigned char unk_15[3];
    const char* volatile scopeName;
    unsigned volatile scopeValue;
    unsigned volatile waitReason;

    static LoadProgress& Current();
    void ClearScope();
    void PublishScope(unsigned value, unsigned previousCallback);
};

static_assert(offsetof(TrackLoader, operation) == 4);
static_assert(offsetof(LoadProgress, scopeActive) == 0x14);
static_assert(offsetof(LoadProgress, scopeName) == 0x18);
static_assert(offsetof(LoadProgress, scopeValue) == 0x1c);
static_assert(offsetof(LoadProgress, waitReason) == 0x20);

}  // namespace nfs::init
