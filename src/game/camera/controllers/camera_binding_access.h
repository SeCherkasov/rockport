#pragma once
#include "core/original.h"

namespace nfs::camera {

// These records borrow the address-bound caller's original argument cells.
struct __attribute__((may_alias)) CameraBindingPairArguments {
    void* volatile first;
    void* volatile second;
};
struct __attribute__((may_alias)) CameraFrameOutputArguments {
    void* volatile matrix;
    unsigned* volatile position;
};

struct CameraBinding;
struct CameraBindingCallbacks {
    void* destroy;
    void NFS_THISCALL (*setFirst)(CameraBinding*, void*);
    void NFS_THISCALL (*setSecond)(CameraBinding*, void*);
};
struct __attribute__((may_alias)) CameraBinding {
    const CameraBindingCallbacks* volatile callbacks;
    bool ApplyPair(CameraBindingPairArguments& incoming);
};

struct __attribute__((may_alias)) CameraBindingHolder {
    unsigned unk_00;
    void* volatile bindings;
    CameraBinding* FindCameraBinding();
    bool ApplyPair(CameraBindingPairArguments& incoming);
};

// A key is two raw wide-hash words, a short hash, and its original text word.
struct __attribute__((may_alias)) CameraBindingKey {
    volatile unsigned words[4];
    static CameraBindingKey Empty();
    void* CopyTo(void* volatile& destination) const;
};

struct __attribute__((may_alias)) CameraFrameBinding {
    unsigned char unk_00[0x10];
    const void* volatile basis;
    const float* volatile position;
    bool Publish(CameraFrameOutputArguments& incoming);
};
static_assert(sizeof(CameraBindingPairArguments) == 8);
static_assert(sizeof(CameraFrameOutputArguments) == 8);
static_assert(sizeof(CameraBindingKey) == 16);
static_assert(__builtin_offsetof(CameraFrameBinding, basis) == 0x10);
static_assert(__builtin_offsetof(CameraFrameBinding, position) == 0x14);

unsigned char NFS_THISCALL ApplyCameraPair28(void*, void*, void*);
unsigned char NFS_THISCALL ApplyCameraPair24(void*, void*, void*);
unsigned char NFS_THISCALL ApplyCameraPair24Alternate(void*, void*, void*);
void* NFS_THISCALL CopyCameraKey2E8(void*, void*);
void* NFS_THISCALL CopyCameraKey2C0(void*, void*);
unsigned char NFS_THISCALL PublishCameraFrameBinding(CameraFrameBinding*, void*, unsigned*);
} // namespace nfs::camera
