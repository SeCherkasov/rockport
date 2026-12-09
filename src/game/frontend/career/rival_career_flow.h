#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::frontend {

// Eight-byte rival career sequence published by 0x0051F690/0x0054EA80.
// The one-slot table at 0x0089B1EC names the deleting entry.
struct __attribute__((may_alias)) RivalCareerFlow {
    unsigned table;
    int currentStep;

    static RivalCareerFlow* __attribute__((naked, noipa)) CreateShared();
    static RivalCareerFlow* Current();
    static unsigned __attribute__((naked, noipa)) ReleaseShared();
    // Shutdown reads the next owner between deletion and clearing this slot.
    static void ReleaseStorage();
    static void ClearShared();
    static unsigned NFS_THISCALL __attribute__((naked, noipa)) Seek(
        RivalCareerFlow* self, unsigned step);
    static RivalCareerFlow* NFS_THISCALL __attribute__((naked, noipa)) Delete(
        RivalCareerFlow* self, unsigned flags);

    static RivalCareerFlow* CreateBorrowed(volatile unsigned* allocationSize);
    static unsigned ReleaseBorrowed(unsigned emptyReply, volatile unsigned* deleteFlag);
    void DeleteBorrowed(unsigned earlyFlags, volatile unsigned* allocation);

    static unsigned NFS_THISCALL __attribute__((naked, noipa)) Advance(
        RivalCareerFlow* self);
    unsigned long long AdvanceBorrowed(volatile unsigned* nativeFrame)
        __attribute__((noipa, force_align_arg_pointer));

private:
    struct Stack;
    struct Work;
    static void Execute(void* payload);
    static void ReleasePendingEvent(void* payload);
    unsigned long long AdvanceSequence(Stack& stack);
    unsigned PlayRivalMovie(Stack& stack);
    unsigned CompleteRankStep(Stack& stack);
    unsigned FinishSequence(Stack& stack);
    unsigned SwitchTo(Stack& stack, const char* name);
    unsigned OpenMovieAt(Stack& stack, void* heldHost, const char* name);
};

static_assert(offsetof(RivalCareerFlow, currentStep) == 0x4);
static_assert(sizeof(RivalCareerFlow) == 0x8);
}  // namespace nfs::frontend
