#pragma once

#include "core/original.h"

#define NFS_UNWIND_NATIVE_FRAMES_SYMBOL "nfs_unwind_native_frames"

namespace nfs::platform {
// RtlUnwind receives the existing stdcall frame and may resume at continuation.
void NFS_STDCALL UnwindNativeFrames(void* targetFrame, void* continuation,
                                    void* exception, void* returnValue)
    __asm__(NFS_UNWIND_NATIVE_FRAMES_SYMBOL);

// The four stack words and return address are passed to the platform import
// untouched. Any EAX left by that service is forwarded to the caller.
unsigned NFS_STDCALL RaiseNativeException(unsigned code, unsigned flags,
                                         unsigned count, const void* arguments);
}  // namespace nfs::platform
