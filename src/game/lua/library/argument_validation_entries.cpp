#include "game/lua/library/argument_validation.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::lua {
int __attribute__((naked, noipa)) ArgError_619180(void*, int, const char*) {
    asm volatile("jmp %P0" : : "i"(&LibraryArgumentValidation::RejectArgument) : "memory");
}
void __attribute__((naked, noipa)) TypeErrorEntry_619230(void*, int, const char*) {
    asm volatile("jmp %P0" : : "i"(&LibraryArgumentValidation::RejectType) : "memory");
}
void NFS_REGPARM3 TagError_619290(int kind, unsigned, void* state, int index) {
    LibraryArgumentValidation::RejectTag(static_cast<ValueStack*>(state), index, kind);
}
void __attribute__((naked, noipa)) CheckType_6192d0(void*, int, int) {
    asm volatile("jmp %P0" : : "i"(&LibraryArgumentValidation::CheckType) : "memory");
}
}  // namespace nfs::lua

NFS_BIND_CODE(0x00619180, nfs::lua::ArgError_619180);
NFS_DIAGNOSTIC_CODE(0x00619180, nfs::lua::ArgError_619180);
NFS_BIND_CODE(0x00619230, nfs::lua::TypeErrorEntry_619230);
NFS_DIAGNOSTIC_CODE(0x00619230, nfs::lua::TypeErrorEntry_619230);
NFS_BIND_CODE(0x00619290, nfs::lua::TagError_619290);
NFS_DIAGNOSTIC_CODE(0x00619290, nfs::lua::TagError_619290);
NFS_BIND_CODE(0x006192d0, nfs::lua::CheckType_6192d0);
NFS_DIAGNOSTIC_CODE(0x006192d0, nfs::lua::CheckType_6192d0);

NFS_BIND_CODE(0x00615b70, nfs::lua::LibraryArgumentValidation::CheckStack);
NFS_DIAGNOSTIC_CODE(0x00615b70, nfs::lua::LibraryArgumentValidation::CheckStack);
NFS_BIND_CODE(0x00619330, nfs::lua::LibraryArgumentValidation::CheckAny);
NFS_DIAGNOSTIC_CODE(0x00619330, nfs::lua::LibraryArgumentValidation::CheckAny);
