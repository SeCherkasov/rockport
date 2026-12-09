#pragma once

#include "core/original.h"

#include <cstddef>

#define NFS_NOTIFY_FRAME_SYMBOL "nfs_notify_native_frame_transfer"
#define NFS_NOTIFY_FRAME_REGISTER_CODE_SYMBOL "nfs_notify_native_frame_register_code"
#define NFS_IS_SCOPE_UNWINDING_SYMBOL "nfs_is_native_scope_unwinding"
#define NFS_HANDLE_NATIVE_SCOPE_FRAME_SYMBOL "nfs_handle_native_scope_frame"

namespace nfs::platform {

// Native scope tables link parent-EBP funclets. These pointer fields are
// for the frame dispatcher; the targets are not ordinary C++ callbacks.
struct [[gnu::may_alias]] NativeScopeTableEntry {
    unsigned enclosing;
    int (*filter)();
    void (*action)();
};
static_assert(sizeof(NativeScopeTableEntry) == 12);
static_assert(alignof(NativeScopeTableEntry) == 4);
static_assert(offsetof(NativeScopeTableEntry, filter) == 4);
static_assert(offsetof(NativeScopeTableEntry, action) == 8);

// Registration records carry this address for direct OS dispatch.
int HandleNativeScopeFrame(void* exception, void* registration, void* context,
                           void* dispatcher)
    __asm__(NFS_HANDLE_NATIVE_SCOPE_FRAME_SYMBOL);

void UnwindNativeRegistrationChain(void* registration);

// These physical entries read the caller's EBP. The debugger notification
// also takes the destination in EAX. Call them only from an ABI adapter.
void UnwindNativeScopes(void* registration, int stop);
void NFS_STDCALL NotifyNativeFrameTransfer(int code)
    __asm__(NFS_NOTIFY_FRAME_SYMBOL);
void NFS_STDCALL NotifyNativeFrameTransferWithRegisterCode(int unused)
    __asm__(NFS_NOTIFY_FRAME_REGISTER_CODE_SYMBOL);
int IsNativeScopeUnwinding() __asm__(NFS_IS_SCOPE_UNWINDING_SYMBOL);

}  // namespace nfs::platform
