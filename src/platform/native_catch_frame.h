#pragma once

#include "core/original.h"

#define NFS_DESTROY_THROWN_CXX_EXCEPTION_SYMBOL "nfs_destroy_thrown_cxx_exception"
// The assembly caller already supplies a two-word stdcall frame.
#define NFS_UNWIND_NESTED_CXX_FRAMES_SYMBOL "nfs_unwind_nested_cxx_frames"

namespace nfs::platform {
// These operations transfer control through a native exception frame.
void NFS_STDCALL ResumeCxxCatchContinuation(void* address, void* registration);
void NFS_STDCALL UnwindNestedCxxFrames(void* registration, void* exception)
    __asm__(NFS_UNWIND_NESTED_CXX_FRAMES_SYMBOL);

void* RunCxxCatch(void* exception, void* registration, void* context, void* info,
                  void* handler, int depth, unsigned flags);
void DestroyThrownCxxException(void* exception, unsigned char throwNotAllowed)
    __asm__(NFS_DESTROY_THROWN_CXX_EXCEPTION_SYMBOL);

// The target receives the original return address and cleans its own words.
void NFS_STDCALL InvokeCxxExceptionCopyConstructor(void* object, void* constructor,
                                                   const void* source);
void NFS_STDCALL InvokeCxxExceptionVirtualBaseCopyConstructor(
    void* object, void* constructor, const void* source, int initializeVirtualBases);
}  // namespace nfs::platform
