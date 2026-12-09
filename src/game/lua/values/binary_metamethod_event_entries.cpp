#include "game/lua/values/binary_metamethod_event.h"
#include "core/hook.h"

namespace nfs::lua {
int __attribute__((naked, noipa)) RunBinaryEvent_612820(
    void*, void*, void*, void*, unsigned) {
    asm volatile("jmp %P0" :: "i"(&BinaryMetamethodEvent::Run) : "memory");
}
}  // namespace nfs::lua

NFS_BIND_CODE(0x00612820, nfs::lua::RunBinaryEvent_612820);
NFS_DIAGNOSTIC_CODE(0x00612820, nfs::lua::RunBinaryEvent_612820);
