#include "game/lua/bindings/native_binding_registry.h"
#include "core/hook.h"
#include "core/preserve.h"

namespace nfs::lua {
namespace {
Value* __attribute__((noipa)) RegisterClosureIncoming(ValueStack* state,
    const char* space, const NativeClosureBinding* actual,
    bindings::NativeFunction* body) {
    NativeBindingRegistry registry(state);
    return registry.RegisterClosure(space, *actual, body);
}
Value* __attribute__((noipa)) RegisterPropertyIncoming(ValueStack* state,
    const char* owner, const NativePropertyBinding* actual,
    bindings::NativeFunction* body) {
    NativeBindingRegistry registry(state);
    return registry.RegisterProperty(owner, *actual, body);
}
} // namespace

// ESI state, EDI namespace, and two original cdecl words; RET0.
template <bindings::NativeFunction* Body>
NFS_TAKES_ESI_EDI_CDECL __attribute__((naked, noipa))
Value* BindClosure(const char*, unsigned) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%ebp,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register %%ebp\n\t"
        "leal 8(%%ebp),%%ecx\n\tpushl %[body]\n\tpushl %%ecx\n\t"
        "pushl %%edi\n\tpushl %%esi\n\tcall %P[call]\n\taddl $16,%%esp\n\t"
        "leave\n\t.cfi_restore %%ebp\n\t.cfi_def_cfa %%esp,4\n\tret\n\t"
        : : [body] "i" (Body), [call] "i" (&RegisterClosureIncoming) : "memory");
}

// ESI state, EAX owner, and three original cdecl words; RET0.
template <bindings::NativeFunction* Body>
NFS_TAKES_ESI_EAX_CDECL __attribute__((naked, noipa))
Value* BindProperty(const char*, unsigned, unsigned) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%ebp,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register %%ebp\n\t"
        "leal 8(%%ebp),%%ecx\n\tpushl %[body]\n\tpushl %%ecx\n\t"
        "pushl %%eax\n\tpushl %%esi\n\tcall %P[call]\n\taddl $16,%%esp\n\t"
        "leave\n\t.cfi_restore %%ebp\n\t.cfi_def_cfa %%esp,4\n\tret\n\t"
        : : [body] "i" (Body), [call] "i" (&RegisterPropertyIncoming) : "memory");
}
} // namespace nfs::lua

NFS_BIND_CODE(0x0061a270, nfs::lua::BindClosure<&nfs::lua::bindings::CallObjectProcedure>);
NFS_DIAGNOSTIC_CODE(0x0061a270, nfs::lua::BindClosure<&nfs::lua::bindings::CallObjectProcedure>);
NFS_BIND_CODE(0x0061a2f0, nfs::lua::BindClosure<&nfs::lua::bindings::BooleanFromProcedure>);
NFS_DIAGNOSTIC_CODE(0x0061a2f0, nfs::lua::BindClosure<&nfs::lua::bindings::BooleanFromProcedure>);
NFS_BIND_CODE(0x0061a370, nfs::lua::BindClosure<&nfs::lua::bindings::IntegerFromInteger>);
NFS_DIAGNOSTIC_CODE(0x0061a370, nfs::lua::BindClosure<&nfs::lua::bindings::IntegerFromInteger>);
NFS_BIND_CODE(0x0061a3f0, nfs::lua::BindClosure<&nfs::lua::bindings::CallNumberProcedure>);
NFS_DIAGNOSTIC_CODE(0x0061a3f0, nfs::lua::BindClosure<&nfs::lua::bindings::CallNumberProcedure>);
NFS_BIND_CODE(0x0061a470, nfs::lua::BindClosure<&nfs::lua::bindings::CallSimulationObjectNumberProcedure>);
NFS_DIAGNOSTIC_CODE(0x0061a470, nfs::lua::BindClosure<&nfs::lua::bindings::CallSimulationObjectNumberProcedure>);
NFS_BIND_CODE(0x0061a4f0, nfs::lua::BindClosure<&nfs::lua::bindings::CallSimulationObjectProcedure>);
NFS_DIAGNOSTIC_CODE(0x0061a4f0, nfs::lua::BindClosure<&nfs::lua::bindings::CallSimulationObjectProcedure>);
NFS_BIND_CODE(0x0061a570, nfs::lua::BindClosure<&nfs::lua::bindings::CallIntegerProcedure>);
NFS_DIAGNOSTIC_CODE(0x0061a570, nfs::lua::BindClosure<&nfs::lua::bindings::CallIntegerProcedure>);
NFS_BIND_CODE(0x0061a5f0, nfs::lua::BindClosure<&nfs::lua::bindings::CallIntegerObjectProcedure>);
NFS_DIAGNOSTIC_CODE(0x0061a5f0, nfs::lua::BindClosure<&nfs::lua::bindings::CallIntegerObjectProcedure>);
NFS_BIND_CODE(0x0061a670, nfs::lua::BindClosure<&nfs::lua::bindings::CallTwoIntegersProcedure>);
NFS_DIAGNOSTIC_CODE(0x0061a670, nfs::lua::BindClosure<&nfs::lua::bindings::CallTwoIntegersProcedure>);
NFS_BIND_CODE(0x0061a6f0, nfs::lua::BindClosure<&nfs::lua::bindings::CallObjectSimulationObjectIntegerProcedure>);
NFS_DIAGNOSTIC_CODE(0x0061a6f0, nfs::lua::BindClosure<&nfs::lua::bindings::CallObjectSimulationObjectIntegerProcedure>);
NFS_BIND_CODE(0x0061a770, nfs::lua::BindClosure<&nfs::lua::bindings::CallTwoObjectsSimulationObjectNumberProcedure>);
NFS_DIAGNOSTIC_CODE(0x0061a770, nfs::lua::BindClosure<&nfs::lua::bindings::CallTwoObjectsSimulationObjectNumberProcedure>);
NFS_BIND_CODE(0x0061a7f0, nfs::lua::BindClosure<&nfs::lua::bindings::CallSimulationObjectIntegerProcedure>);
NFS_DIAGNOSTIC_CODE(0x0061a7f0, nfs::lua::BindClosure<&nfs::lua::bindings::CallSimulationObjectIntegerProcedure>);
NFS_BIND_CODE(0x0061a870, nfs::lua::BindClosure<&nfs::lua::bindings::CallBooleanProcedure>);
NFS_DIAGNOSTIC_CODE(0x0061a870, nfs::lua::BindClosure<&nfs::lua::bindings::CallBooleanProcedure>);
NFS_BIND_CODE(0x0061a8f0, nfs::lua::BindClosure<&nfs::lua::bindings::CallObjectTwoNumbersProcedure>);
NFS_DIAGNOSTIC_CODE(0x0061a8f0, nfs::lua::BindClosure<&nfs::lua::bindings::CallObjectTwoNumbersProcedure>);
NFS_BIND_CODE(0x0061a970, nfs::lua::BindClosure<&nfs::lua::bindings::CallThreeObjectsNumberProcedure>);
NFS_DIAGNOSTIC_CODE(0x0061a970, nfs::lua::BindClosure<&nfs::lua::bindings::CallThreeObjectsNumberProcedure>);
NFS_BIND_CODE(0x0061a9f0, nfs::lua::BindClosure<&nfs::lua::bindings::BooleanFromObject>);
NFS_DIAGNOSTIC_CODE(0x0061a9f0, nfs::lua::BindClosure<&nfs::lua::bindings::BooleanFromObject>);
NFS_BIND_CODE(0x0061aa70, nfs::lua::BindClosure<&nfs::lua::bindings::NumberFromProcedure>);
NFS_DIAGNOSTIC_CODE(0x0061aa70, nfs::lua::BindClosure<&nfs::lua::bindings::NumberFromProcedure>);
NFS_BIND_CODE(0x0061aaf0, nfs::lua::BindClosure<&nfs::lua::bindings::IntegerFromSimulationObject>);
NFS_DIAGNOSTIC_CODE(0x0061aaf0, nfs::lua::BindClosure<&nfs::lua::bindings::IntegerFromSimulationObject>);
NFS_BIND_CODE(0x0061ab70, nfs::lua::BindClosure<&nfs::lua::bindings::IntegerFromProcedure>);
NFS_DIAGNOSTIC_CODE(0x0061ab70, nfs::lua::BindClosure<&nfs::lua::bindings::IntegerFromProcedure>);
NFS_BIND_CODE(0x0061abf0, nfs::lua::BindClosure<&nfs::lua::bindings::NumberFromSimulationObject>);
NFS_DIAGNOSTIC_CODE(0x0061abf0, nfs::lua::BindClosure<&nfs::lua::bindings::NumberFromSimulationObject>);
NFS_BIND_CODE(0x0061ac70, nfs::lua::BindClosure<&nfs::lua::bindings::BooleanFromInteger>);
NFS_DIAGNOSTIC_CODE(0x0061ac70, nfs::lua::BindClosure<&nfs::lua::bindings::BooleanFromInteger>);
NFS_BIND_CODE(0x0061acf0, nfs::lua::BindClosure<&nfs::lua::bindings::BooleanFromSimulationObject>);
NFS_DIAGNOSTIC_CODE(0x0061acf0, nfs::lua::BindClosure<&nfs::lua::bindings::BooleanFromSimulationObject>);
NFS_BIND_CODE(0x0061ad70, nfs::lua::BindClosure<&nfs::lua::bindings::NumberFromSimulationObjectAndObject>);
NFS_DIAGNOSTIC_CODE(0x0061ad70, nfs::lua::BindClosure<&nfs::lua::bindings::NumberFromSimulationObjectAndObject>);
NFS_BIND_CODE(0x0061b120, nfs::lua::BindClosure<&nfs::lua::bindings::CallTwoObjectsNumberBooleanProcedure>);
NFS_DIAGNOSTIC_CODE(0x0061b120, nfs::lua::BindClosure<&nfs::lua::bindings::CallTwoObjectsNumberBooleanProcedure>);
NFS_BIND_CODE(0x0061b1a0, nfs::lua::BindClosure<&nfs::lua::bindings::IntegerFromSimulationObjectAndInteger>);
NFS_DIAGNOSTIC_CODE(0x0061b1a0, nfs::lua::BindClosure<&nfs::lua::bindings::IntegerFromSimulationObjectAndInteger>);
NFS_BIND_CODE(0x0061bae0, nfs::lua::BindClosure<&nfs::lua::bindings::CallProcedure>);
NFS_DIAGNOSTIC_CODE(0x0061bae0, nfs::lua::BindClosure<&nfs::lua::bindings::CallProcedure>);
NFS_BIND_CODE(0x0061cd50, nfs::lua::BindClosure<&nfs::lua::bindings::CallTextBooleanProcedure>);
NFS_DIAGNOSTIC_CODE(0x0061cd50, nfs::lua::BindClosure<&nfs::lua::bindings::CallTextBooleanProcedure>);
NFS_BIND_CODE(0x0061cdd0, nfs::lua::BindClosure<&nfs::lua::bindings::CallTwoTextsProcedure>);
NFS_DIAGNOSTIC_CODE(0x0061cdd0, nfs::lua::BindClosure<&nfs::lua::bindings::CallTwoTextsProcedure>);
NFS_BIND_CODE(0x0061ce50, nfs::lua::BindClosure<&nfs::lua::bindings::CallObjectTwoTextsIntegerTwoTextsProcedure>);
NFS_DIAGNOSTIC_CODE(0x0061ce50, nfs::lua::BindClosure<&nfs::lua::bindings::CallObjectTwoTextsIntegerTwoTextsProcedure>);
NFS_BIND_CODE(0x0061ced0, nfs::lua::BindClosure<&nfs::lua::bindings::CallTextProcedure>);
NFS_DIAGNOSTIC_CODE(0x0061ced0, nfs::lua::BindClosure<&nfs::lua::bindings::CallTextProcedure>);
NFS_BIND_CODE(0x0061cf50, nfs::lua::BindClosure<&nfs::lua::bindings::CallTextNumberProcedure>);
NFS_DIAGNOSTIC_CODE(0x0061cf50, nfs::lua::BindClosure<&nfs::lua::bindings::CallTextNumberProcedure>);
NFS_BIND_CODE(0x0061cfd0, nfs::lua::BindClosure<&nfs::lua::bindings::CallObjectTextProcedure>);
NFS_DIAGNOSTIC_CODE(0x0061cfd0, nfs::lua::BindClosure<&nfs::lua::bindings::CallObjectTextProcedure>);
NFS_BIND_CODE(0x0061d050, nfs::lua::BindClosure<&nfs::lua::bindings::CallObjectTextTwoBooleansProcedure>);
NFS_DIAGNOSTIC_CODE(0x0061d050, nfs::lua::BindClosure<&nfs::lua::bindings::CallObjectTextTwoBooleansProcedure>);
NFS_BIND_CODE(0x0061d0d0, nfs::lua::BindClosure<&nfs::lua::bindings::SimulationObjectFromInteger>);
NFS_DIAGNOSTIC_CODE(0x0061d0d0, nfs::lua::BindClosure<&nfs::lua::bindings::SimulationObjectFromInteger>);
NFS_BIND_CODE(0x0061d150, nfs::lua::BindClosure<&nfs::lua::bindings::RuntimeInstanceFromInteger>);
NFS_DIAGNOSTIC_CODE(0x0061d150, nfs::lua::BindClosure<&nfs::lua::bindings::RuntimeInstanceFromInteger>);
NFS_BIND_CODE(0x0061d1d0, nfs::lua::BindClosure<&nfs::lua::bindings::CallBooleanTextProcedure>);
NFS_DIAGNOSTIC_CODE(0x0061d1d0, nfs::lua::BindClosure<&nfs::lua::bindings::CallBooleanTextProcedure>);

NFS_BIND_CODE(0x0061ae80, nfs::lua::BindProperty<&nfs::lua::bindings::CallMember>);
NFS_DIAGNOSTIC_CODE(0x0061ae80, nfs::lua::BindProperty<&nfs::lua::bindings::CallMember>);
NFS_BIND_CODE(0x0061aef0, nfs::lua::BindProperty<&nfs::lua::bindings::CallMemberWithObject>);
NFS_DIAGNOSTIC_CODE(0x0061aef0, nfs::lua::BindProperty<&nfs::lua::bindings::CallMemberWithObject>);
NFS_BIND_CODE(0x0061af60, nfs::lua::BindProperty<&nfs::lua::bindings::CallMemberWithTwoObjects>);
NFS_DIAGNOSTIC_CODE(0x0061af60, nfs::lua::BindProperty<&nfs::lua::bindings::CallMemberWithTwoObjects>);
NFS_BIND_CODE(0x0061afd0, nfs::lua::BindProperty<&nfs::lua::bindings::CallMemberWithBoolean>);
NFS_DIAGNOSTIC_CODE(0x0061afd0, nfs::lua::BindProperty<&nfs::lua::bindings::CallMemberWithBoolean>);
NFS_BIND_CODE(0x0061b040, nfs::lua::BindProperty<&nfs::lua::bindings::CallMemberWithNumber>);
NFS_DIAGNOSTIC_CODE(0x0061b040, nfs::lua::BindProperty<&nfs::lua::bindings::CallMemberWithNumber>);
NFS_BIND_CODE(0x0061b0b0, nfs::lua::BindProperty<&nfs::lua::bindings::BooleanFromSimulationMember>);
NFS_DIAGNOSTIC_CODE(0x0061b0b0, nfs::lua::BindProperty<&nfs::lua::bindings::BooleanFromSimulationMember>);
