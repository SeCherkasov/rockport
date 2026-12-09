#pragma once
#include <cstdint>
#include "core/original.h"

namespace nfs::ai {

// Borrowed collision geometry; no vehicle or capsule ownership is transferred.
// Float parameters cross the compatibility boundary as unmodified raw words.
using CapsuleVectorFill = void NFS_THISCALL(void*, float*);
struct __attribute__((may_alias)) CapsuleVehicleTable {
    void* unk_00;
    CapsuleVectorFill* basis;
    CapsuleVectorFill* motion;
    void* unk_0c;
    CapsuleVectorFill* extent;
};
struct __attribute__((may_alias)) CapsuleVehicle {
    CapsuleVehicleTable* volatile table;
};
class CapsuleAvoidanceSteering {
public:
    // The i686 compatibility entry borrows and overwrites its five incoming words.
    // Its physical reply is EAX=Y bits, EDX=Z bits, ECX=output, empty x87.
#if !defined(__x86_64__)
    static unsigned ClosestSegmentOffsetEntry(float*, const float*, const float*,
        const float*, const float*) __attribute__((naked, noipa));
#endif
    static void ClosestSegmentOffset(float* output, const float* firstFrom,
        const float* firstTo, const float* secondFrom, const float* secondTo);

    static void BuildCapsule(void* vehicle, float* from, float* to, float* radius);
    static void AccumulateCapsulePush(float* steer, const float* firstFrom,
                                     const float* firstTo, unsigned firstRadiusWord,
                                     const float* secondFrom, const float* secondTo,
                                     unsigned secondRadiusWord);
    static void AccumulateVehiclePush(float* steer, void* first, void* second,
                                     unsigned baseWord, unsigned weightWord);
private:
    struct SegmentOffsetArguments;
    static unsigned long long ComputeSegmentOffset(SegmentOffsetArguments&,
        std::uintptr_t&) __attribute__((noipa, force_align_arg_pointer));
};

}  // namespace nfs::ai
