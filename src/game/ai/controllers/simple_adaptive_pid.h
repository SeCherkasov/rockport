#pragma once

#include <cstddef>

#include "game/ai/controllers/adaptive_pid.h"
#include "game/ai/controllers/pid_error.h"

namespace nfs::ai {

// The controller prefix shared by the simple PID's constructor and virtual terms.
struct __attribute__((may_alias)) SimpleAdaptivePidController {
    AdaptivePidController controller;
    PidError error;

    SimpleAdaptivePidController* Initialize(void* owner, unsigned durationBits,
        const unsigned& capacity, const unsigned& derivativeCapacity);
    void Destroy();
    static void NFS_THISCALL DestroyEntry(SimpleAdaptivePidController*)
        __attribute__((force_align_arg_pointer));
    static SimpleAdaptivePidController* NFS_THISCALL DeleteEntry(
        SimpleAdaptivePidController*, unsigned) __attribute__((naked, noipa));
    long double Term(int index) const;
    unsigned Track(volatile unsigned* actualArguments, volatile unsigned& error);

private:
    struct ErrorConstruction;
    static void ConstructError(void* payload);
    static void UnwindBase(void* payload);
    static void DestroyError(void*);
    static void DestroyBase(void*);
    static SimpleAdaptivePidController* DeleteIncoming(
        SimpleAdaptivePidController*, const volatile unsigned char*)
        __attribute__((force_align_arg_pointer, noipa));
};

static_assert(offsetof(SimpleAdaptivePidController, controller) == 0);
static_assert(offsetof(SimpleAdaptivePidController, error) == 0xac);
static_assert(sizeof(SimpleAdaptivePidController) == 0x130);

unsigned NFS_THISCALL SimplePidTrackEntry(SimpleAdaptivePidController*, unsigned, unsigned, unsigned, unsigned, unsigned);

}  // namespace nfs::ai
