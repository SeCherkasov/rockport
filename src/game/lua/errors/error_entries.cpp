#include "game/lua/errors/runtime_error.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/hook.h"
#include "core/preserve.h"

namespace nfs::lua {
// Address-facing compatibility entries. Internal diagnostic stages use the
// typed owner directly; the variadic entry must not copy the argument words.
void __attribute__((naked, noipa)) Throw_606980(void*, int) {
    asm volatile("jmp %P0" : : "i"(&RuntimeError::Throw) : "memory");
}
void __attribute__((naked, noipa)) RaiseError_6130b0(void*) {
    asm volatile("jmp %P0" : : "i"(&RuntimeError::Raise) : "memory");
}
void __attribute__((naked, noipa)) Raise_6137f0(void*) {
    asm volatile("jmp %P0" : : "i"(&RuntimeError::Raise) : "memory");
}
void __attribute__((naked, noipa)) RunError_613880(void*, const char*, ...) {
    asm volatile("jmp %P0" : : "i"(&RuntimeError::Format) : "memory");
}
int __attribute__((naked, noipa)) Error_615920(void*, const char*, ...) {
    asm volatile("jmp %P0" : : "i"(&RuntimeError::ArgumentFormat) : "memory");
}
void __attribute__((naked, noipa)) AddInfo_613800(const char*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
                 : : "i"(&RuntimeError::AddLocation) : "memory");
}
namespace {
void SetErrorObjectBody(int status, unsigned* slot, void* state) {
    RuntimeError::SetObject(status, reinterpret_cast<Value*>(slot), static_cast<ValueStack*>(state));
}
}
NFS_TAKE_EAX_ECX_EDI_CDECL_R(0, void, SetErrorObject_615000, (), SetErrorObjectBody)
int ToInteger_60d770(void* state, int index) {
    return nfs::math::IntegerConversion::ToInt32(static_cast<ValueStack*>(state)->Number(index));
}
}  // namespace nfs::lua

NFS_BIND_CODE(0x00606980, nfs::lua::Throw_606980);
NFS_DIAGNOSTIC_CODE(0x00606980, nfs::lua::Throw_606980);
NFS_BIND_CODE(0x006130b0, nfs::lua::RaiseError_6130b0);
NFS_DIAGNOSTIC_CODE(0x006130b0, nfs::lua::RaiseError_6130b0);
NFS_BIND_CODE(0x006137f0, nfs::lua::Raise_6137f0);
NFS_DIAGNOSTIC_CODE(0x006137f0, nfs::lua::Raise_6137f0);
NFS_BIND_CODE(0x00613880, nfs::lua::RunError_613880);
NFS_DIAGNOSTIC_CODE(0x00613880, nfs::lua::RunError_613880);
NFS_BIND_CODE(0x00613800, nfs::lua::AddInfo_613800);
NFS_DIAGNOSTIC_CODE(0x00613800, nfs::lua::AddInfo_613800);
NFS_BIND_CODE(0x00615000, nfs::lua::SetErrorObject_615000);
NFS_DIAGNOSTIC_CODE(0x00615000, nfs::lua::SetErrorObject_615000);
NFS_BIND_CODE(0x0060d770, nfs::lua::ToInteger_60d770);
NFS_DIAGNOSTIC_CODE(0x0060d770, nfs::lua::ToInteger_60d770);
NFS_BIND_CODE(0x00615920, nfs::lua::Error_615920);
NFS_DIAGNOSTIC_CODE(0x00615920, nfs::lua::Error_615920);
