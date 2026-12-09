#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::audio {

// cPathLine, as its methods read it, from the object base.
// Native scalar stage arrays retain the original offsets. The i686 bodies
// continue to address their borrowed stack words and opaque storage directly.
struct cPathLine {
    // Original thiscall4 entry borrows the caller's four mutable stack words.
    static int NFS_THISCALL AddStage(void*, float first, float second, int millis, int tag);
    typedef unsigned Word __attribute__((may_alias));
    static int AddStageIncoming(void*, volatile Word*);
    // The update borrows its actual float word; easing paths reuse it as scratch.
    static void NFS_THISCALL Update(void*, float step);
    static void UpdateIncoming(void*, volatile Word*);
    static void NFS_THISCALL ClearStages(void*);
    static void* NFS_THISCALL Construct(void*);
    static void NFS_THISCALL Destroy(cPathLine*);
    static void NFS_THISCALL Rewind(void*);
    static int NFS_THISCALL AppendContinuous(void*, unsigned endBits, unsigned millis, unsigned shape);
    float field_0;
#if defined(__x86_64__)
    float durations[6];
    union { unsigned field_1c; float starts[6]; };
    float finishes[6];
    unsigned char continuous[6];
    unsigned char unk_52[2];
    int shapes[6];
#else
    unsigned char pad_4[0x18];
    unsigned field_1c;
    unsigned char pad_20[0x4c];
#endif
    int field_6c;
    unsigned field_70;
    unsigned field_74;
    unsigned char field_78;
};
static_assert(offsetof(cPathLine, field_0) == 0x0);
static_assert(offsetof(cPathLine, field_1c) == 0x1c);
static_assert(offsetof(cPathLine, field_6c) == 0x6c);
static_assert(offsetof(cPathLine, field_70) == 0x70);
static_assert(offsetof(cPathLine, field_74) == 0x74);
static_assert(offsetof(cPathLine, field_78) == 0x78);
#if defined(__x86_64__)
static_assert(offsetof(cPathLine, durations) == 0x04);
static_assert(offsetof(cPathLine, starts) == 0x1c);
static_assert(offsetof(cPathLine, finishes) == 0x34);
static_assert(offsetof(cPathLine, continuous) == 0x4c);
static_assert(offsetof(cPathLine, shapes) == 0x54);
static_assert(sizeof(cPathLine) == 0x7c);
#endif

}  // namespace nfs::audio
