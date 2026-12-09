#include "game/lua/libraries/library_registration.h"
#include "core/hook.h"

namespace nfs::lua {
void* __attribute__((naked, noipa)) OpenLibrary_619530(void*, const char*, void*, int) {
    asm volatile("jmp %P0" : : "i"(&LibraryRegistration::Open) : "memory");
}
}  // namespace nfs::lua

NFS_BIND_CODE(0x00619530, nfs::lua::OpenLibrary_619530);
NFS_DIAGNOSTIC_CODE(0x00619530, nfs::lua::OpenLibrary_619530);

NFS_BIND_CODE(0x0061ba60, nfs::lua::LibraryRegistration::RegisterFunctionEntry);
NFS_DIAGNOSTIC_CODE(0x0061ba60, nfs::lua::LibraryRegistration::RegisterFunctionEntry);
