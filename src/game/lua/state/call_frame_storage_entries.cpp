#include "game/lua/state/call_frame_storage.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::lua {
void* __attribute__((naked, noipa)) NFS_REGPARM3 Rebase_606a20(void*, void*) {
    asm volatile("push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
                 :: "i"(&CallFrameStorage::RebaseValues) : "memory");
}
// The original call-info growth entry borrows the state from ESI.
void __attribute__((naked, noipa)) GrowCallInfo_606be0() {
    asm volatile("push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t"
                 ".cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&CallFrameStorage::GrowFrames) : "memory");
}
}  // namespace nfs::lua

NFS_BIND_CODE(0x00606a20, nfs::lua::Rebase_606a20);
NFS_DIAGNOSTIC_CODE(0x00606a20, nfs::lua::Rebase_606a20);
NFS_BIND_CODE(0x00606aa0, nfs::lua::CallFrameStorage::ResizeValues);
NFS_DIAGNOSTIC_CODE(0x00606aa0, nfs::lua::CallFrameStorage::ResizeValues);
NFS_BIND_CODE(0x00606af0, nfs::lua::CallFrameStorage::ResizeFrames);
NFS_DIAGNOSTIC_CODE(0x00606af0, nfs::lua::CallFrameStorage::ResizeFrames);
NFS_BIND_CODE(0x00606b60, nfs::lua::CallFrameStorage::GrowValues);
NFS_DIAGNOSTIC_CODE(0x00606b60, nfs::lua::CallFrameStorage::GrowValues);

NFS_BIND_CODE(0x00606be0, nfs::lua::GrowCallInfo_606be0);
NFS_DIAGNOSTIC_CODE(0x00606be0, nfs::lua::GrowCallInfo_606be0);
NFS_BIND_CODE(0x0060ae50, nfs::lua::CallFrameStorage::EnsureValueRoom);
NFS_DIAGNOSTIC_CODE(0x0060ae50, nfs::lua::CallFrameStorage::EnsureValueRoom);
