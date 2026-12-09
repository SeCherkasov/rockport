#include "game/net/original_data/objects.h"
#include "platform/imports.h"
#include "core/opaque.h"
#include "game/thread/system_mutex.h"
#include "core/hook.h"
#include "core/original.h"

#include "game/runtime/original_data/objects.h"

namespace nfs::thread {
// Each native member passes its embedded section to a stdcall import.
// Keep the physical import reply without assigning a C++ result to that import.
unsigned NFS_THISCALL SystemMutex::InitializeNative(SystemMutex*) {
    asm volatile("add $4,%%ecx\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call *" NFS_ASM_IMPORT(InitializeCriticalSection) "\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 ::: "memory");
}
unsigned NFS_THISCALL SystemMutex::DestroyNative(SystemMutex*) {
    asm volatile("add $4,%%ecx\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call *" NFS_ASM_IMPORT(DeleteCriticalSection) "\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 ::: "memory");
}
unsigned NFS_THISCALL SystemMutex::LockNative(SystemMutex*) {
    asm volatile("add $4,%%ecx\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call *" NFS_ASM_IMPORT(EnterCriticalSection) "\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 ::: "memory");
}
unsigned NFS_THISCALL SystemMutex::UnlockNative(SystemMutex*) {
    asm volatile("add $4,%%ecx\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call *" NFS_ASM_IMPORT(LeaveCriticalSection) "\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 ::: "memory");
}
}  // namespace nfs::thread

NFS_BIND_CODE(0x007ec1a7, nfs::thread::SystemMutex::InitializeNative);
NFS_BIND_CODE(0x007ec196, nfs::thread::SystemMutex::ClearStorage);
NFS_DIAGNOSTIC_CODE(0x007ec196, nfs::thread::SystemMutex::ClearStorage);
NFS_DIAGNOSTIC_CODE(0x007ec1a7, nfs::thread::SystemMutex::InitializeNative);
NFS_BIND_CODE(0x007ec1b2, nfs::thread::SystemMutex::DestroyNative);
NFS_DIAGNOSTIC_CODE(0x007ec1b2, nfs::thread::SystemMutex::DestroyNative);
NFS_BIND_CODE(0x007ec1bd, nfs::thread::SystemMutex::LockNative);
NFS_DIAGNOSTIC_CODE(0x007ec1bd, nfs::thread::SystemMutex::LockNative);
NFS_BIND_CODE(0x007ec1c8, nfs::thread::SystemMutex::UnlockNative);
NFS_DIAGNOSTIC_CODE(0x007ec1c8, nfs::thread::SystemMutex::UnlockNative);
NFS_BIND_CODE(0x0045cff0, nfs::thread::SystemMutex::DestroyNative);
NFS_DIAGNOSTIC_CODE(0x0045cff0, nfs::thread::SystemMutex::DestroyNative);
NFS_BIND_CODE(0x0045d000, nfs::thread::SystemMutex::LockNative);
NFS_DIAGNOSTIC_CODE(0x0045d000, nfs::thread::SystemMutex::LockNative);
NFS_BIND_CODE(0x0045d010, nfs::thread::SystemMutex::UnlockNative);
NFS_DIAGNOSTIC_CODE(0x0045d010, nfs::thread::SystemMutex::UnlockNative);
NFS_BIND_CODE(0x0045d020, nfs::thread::SystemMutex::InitializeNative);
NFS_DIAGNOSTIC_CODE(0x0045d020, nfs::thread::SystemMutex::InitializeNative);
NFS_BIND_CODE(0x0045d030, nfs::thread::SystemMutex::DestroyNative);
NFS_DIAGNOSTIC_CODE(0x0045d030, nfs::thread::SystemMutex::DestroyNative);
NFS_BIND_CODE(0x0045d040, nfs::thread::SystemMutex::LockNative);
NFS_DIAGNOSTIC_CODE(0x0045d040, nfs::thread::SystemMutex::LockNative);
NFS_BIND_CODE(0x0045d050, nfs::thread::SystemMutex::UnlockNative);
NFS_DIAGNOSTIC_CODE(0x0045d050, nfs::thread::SystemMutex::UnlockNative);
NFS_BIND_CODE(0x004ac120, nfs::thread::SystemMutex::DestroyNative);
NFS_DIAGNOSTIC_CODE(0x004ac120, nfs::thread::SystemMutex::DestroyNative);
NFS_BIND_CODE(0x004ac130, nfs::thread::SystemMutex::LockNative);
NFS_DIAGNOSTIC_CODE(0x004ac130, nfs::thread::SystemMutex::LockNative);
NFS_BIND_CODE(0x004ac140, nfs::thread::SystemMutex::UnlockNative);
NFS_DIAGNOSTIC_CODE(0x004ac140, nfs::thread::SystemMutex::UnlockNative);
NFS_BIND_CODE(0x0064cec0, nfs::thread::SystemMutex::DestroyNative);
NFS_DIAGNOSTIC_CODE(0x0064cec0, nfs::thread::SystemMutex::DestroyNative);
NFS_BIND_CODE(0x0064ced0, nfs::thread::SystemMutex::LockNative);
NFS_DIAGNOSTIC_CODE(0x0064ced0, nfs::thread::SystemMutex::LockNative);
NFS_BIND_CODE(0x0064cee0, nfs::thread::SystemMutex::UnlockNative);
NFS_DIAGNOSTIC_CODE(0x0064cee0, nfs::thread::SystemMutex::UnlockNative);

namespace nfs::thread {

// Preserve the native lock import reply through the embedded receiver.
__attribute__((naked, noipa)) unsigned NFS_THISCALL LockEmbeddedSystemMutex(void*) {
    asm volatile("addl $4, %%ecx\n\tjmp %P0"
                 : : "i"(&SystemMutex::LockNative) : "memory");
}

namespace {

void* ClearNetworkSystemMutexStorage() {
    return SystemMutex::ClearStorage(OpaqueAt<void>(NFS_AT(bss_009B4234)));
}

void* ClearNetworkPeerMutexStorage() {
    return SystemMutex::ClearStorage(OpaqueAt<void>(NFS_AT(bss_009B46EC)));
}

}  // namespace

}  // namespace nfs::thread

NFS_BIND_CODE(0x00526390, nfs::thread::LockEmbeddedSystemMutex);
NFS_DIAGNOSTIC_CODE(0x00526390, nfs::thread::LockEmbeddedSystemMutex);

NFS_BIND_CODE(0x0088d990, nfs::thread::ClearNetworkSystemMutexStorage);
NFS_DIAGNOSTIC_CODE(0x0088d990, nfs::thread::ClearNetworkSystemMutexStorage);
NFS_BIND_CODE(0x0088d9f0, nfs::thread::ClearNetworkPeerMutexStorage);
NFS_DIAGNOSTIC_CODE(0x0088d9f0, nfs::thread::ClearNetworkPeerMutexStorage);
