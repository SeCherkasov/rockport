#include "game/lua/debug/variable_inspection.h"
#include "core/hook.h"

namespace nfs::lua {

const char* __attribute__((naked, noipa)) CopyOut_606190(void*, int, int) {
    asm volatile("jmp %P0" :: "i"(&VariableInspection::PushUpvalue) : "memory");
}
const char* __attribute__((naked, noipa)) CopyIn_606210(void*, int, int) {
    asm volatile("jmp %P0" :: "i"(&VariableInspection::SetUpvalue) : "memory");
}
const char* __attribute__((naked, noipa)) Find_607360(void*, int, int) {
    asm volatile("jmp %P0" :: "i"(&VariableInspection::FindLocal) : "memory");
}

}  // namespace nfs::lua

NFS_BIND_CODE(0x00606190, nfs::lua::CopyOut_606190);
NFS_DIAGNOSTIC_CODE(0x00606190, nfs::lua::CopyOut_606190);
NFS_BIND_CODE(0x00606210, nfs::lua::CopyIn_606210);
NFS_DIAGNOSTIC_CODE(0x00606210, nfs::lua::CopyIn_606210);
NFS_BIND_CODE(0x00607360, nfs::lua::Find_607360);
NFS_DIAGNOSTIC_CODE(0x00607360, nfs::lua::Find_607360);

NFS_BIND_CODE(0x0060b200, nfs::lua::VariableInspection::PushLocal);
NFS_DIAGNOSTIC_CODE(0x0060b200, nfs::lua::VariableInspection::PushLocal);
