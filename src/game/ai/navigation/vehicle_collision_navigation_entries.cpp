#include "game/ai/vehicles/aivehicle.h"
#include "core/hook.h"

namespace nfs::ai {
struct CollisionNavigationEntry {
    __attribute__((noinline, noipa))
    static void* Run(AIVehicle* owner, const volatile unsigned* arguments) {
        return owner->CollisionNavigationArguments(arguments);
    }
};
// Both formals stay in the caller's original cells through all callbacks.
__attribute__((naked, noipa))
void* NFS_THISCALL AIVehicle_GetCollNav(void*, void*, unsigned) {
    asm volatile(
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[run]\n\t"
        "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "ret $8"
        : : [run] "i"(&CollisionNavigationEntry::Run));
}
unsigned char* NFS_THISCALL Field_405370(void* self) {
    return static_cast<AIVehicle*>(self)->GetBodyReference();
}
unsigned char NFS_THISCALL IsOnLegalRoad_405410(void* self) {
    return static_cast<AIVehicle*>(self)->IsOnLegalRoad();
}
} // namespace nfs::ai
NFS_BIND_CODE(0x00415c30, nfs::ai::AIVehicle_GetCollNav);
NFS_DIAGNOSTIC_CODE(0x00415c30, nfs::ai::AIVehicle_GetCollNav);
NFS_BIND_CODE(0x00405370, nfs::ai::Field_405370);
NFS_DIAGNOSTIC_CODE(0x00405370, nfs::ai::Field_405370);
NFS_BIND_CODE(0x00405410, nfs::ai::IsOnLegalRoad_405410);
NFS_DIAGNOSTIC_CODE(0x00405410, nfs::ai::IsOnLegalRoad_405410);
