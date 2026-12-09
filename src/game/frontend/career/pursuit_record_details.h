#pragma once
#include <cstddef>
#include "core/original.h"
#include "game/frontend/screens/base_screen.h"

namespace nfs::frontend {
// Table 89E678, allocation 0x30. The selector is stored as a DWORD;
// PublishDetails uses its low sixteen bits to choose a 0x38-byte record.
struct __attribute__((may_alias)) PursuitRecordDetailsScreen {
    BaseScreen base;
    unsigned recordIndex;

    PursuitRecordDetailsScreen* Initialize(void* setup);
    void Destroy();
    PursuitRecordDetailsScreen* Delete(const volatile unsigned& flags);
    static PursuitRecordDetailsScreen* Create(void* const volatile& setup);
    void PublishDetails();
    static void NFS_THISCALL __attribute__((naked, noipa))
        HandleMessage(PursuitRecordDetailsScreen* self, unsigned message,
                      unsigned, unsigned, unsigned);

private:
    static void __attribute__((noipa, force_align_arg_pointer))
        HandleBorrowed(volatile unsigned* arguments);
    struct Construction;
    struct Allocation;
    static void ConstructBody(void* payload);
    static void ReleaseBase(void* payload);
    static void AllocateBody(void* payload);
    static void ReleaseAllocation(void* payload);
};
static_assert(sizeof(PursuitRecordDetailsScreen) == 0x30);
static_assert(offsetof(PursuitRecordDetailsScreen, recordIndex) == 0x2c);
} // namespace nfs::frontend
