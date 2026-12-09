#pragma once

#define NFS_DISPATCH_CXX_FRAME_SYMBOL "nfs_dispatch_cxx_frame"

namespace nfs::runtime {
// Physical x86 entry adapters supply eight cdecl words; only the low
// byte of the final word belongs to the dispatch protocol.
int DispatchCxxFrame(void* exception, void* registration, void* context,
                     void* dispatcher, void* info, int depth, void* marker,
                     unsigned char recursive)
    __asm__(NFS_DISPATCH_CXX_FRAME_SYMBOL);
}  // namespace nfs::runtime
