#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::camera {

// Only the prefix touched by this storage lifecycle is described here.
struct __attribute__((may_alias)) CameraWordBuffer {
    char name[0x10];
    volatile unsigned wordCount;
    volatile unsigned pairWords[2];
    volatile unsigned thirdWord;
    volatile float scaledSecond;
    unsigned* volatile words;

    // The original five formal cells remain live through both callbacks.
    void Initialize(volatile unsigned* actualArguments);
    void ReleaseWords();
    CameraWordBuffer* Delete(const volatile unsigned char& actualFlags);
};
static_assert(offsetof(CameraWordBuffer, wordCount) == 0x10);
static_assert(offsetof(CameraWordBuffer, pairWords) == 0x14);
static_assert(offsetof(CameraWordBuffer, thirdWord) == 0x1c);
static_assert(offsetof(CameraWordBuffer, scaledSecond) == 0x20);
static_assert(offsetof(CameraWordBuffer, words) == 0x24);

struct __attribute__((may_alias)) CameraWordBufferSet {
    unsigned char unknown00[0x30];
    volatile unsigned count;
    CameraWordBuffer* volatile first;

    // The pointer slots follow inline, rather than behind a data pointer.
    void ReleaseBuffers();
};
static_assert(offsetof(CameraWordBufferSet, count) == 0x30);
static_assert(offsetof(CameraWordBufferSet, first) == 0x34);

void* NFS_THISCALL Construct_486190(void*, const char*, unsigned, unsigned,
                                  const unsigned*, float);
void* NFS_THISCALL Delete_486380(void*, unsigned);
void NFS_THISCALL FreeSlots_4864d0(void*);

}  // namespace nfs::camera
