#include "game/lua/state/call_execution.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::lua {
void __attribute__((naked, noipa)) Call_6126a0(void*, unsigned char*, int) {
    asm volatile("jmp %P0" :: "i"(&CallExecution::Call) : "memory");
}
void __attribute__((naked, noipa)) Resume_612710(unsigned char*, const int*) {
    asm volatile("jmp %P0" :: "i"(&CallExecution::Resume) : "memory");
}
}  // namespace nfs::lua

NFS_BIND_CODE(0x006126a0, nfs::lua::Call_6126a0);
NFS_DIAGNOSTIC_CODE(0x006126a0, nfs::lua::Call_6126a0);
NFS_BIND_CODE(0x00612710, nfs::lua::Resume_612710);
NFS_DIAGNOSTIC_CODE(0x00612710, nfs::lua::Resume_612710);
