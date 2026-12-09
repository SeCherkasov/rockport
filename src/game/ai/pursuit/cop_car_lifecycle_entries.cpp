#include "game/ai/pursuit/aivehiclecopcar.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai {
struct CopCarVehicleAIFace;

// IVehicleAI (+0x4c) slots +0xcc and +0xd0 override the base float defaults.
template<unsigned Slot>
__attribute__((naked, noipa)) float NFS_THISCALL CopCarVehicleAIFloatDefault(
        const CopCarVehicleAIFace*) {
    asm volatile("flds %0\n\tret"
        :: "m"(*reinterpret_cast<const volatile float*>(NFS_AT(sharedUnitAndBaseInterface))));
}

AIVehicleCopCar* CreateCopCarArgument(const volatile unsigned*);
void* DeleteCopCarArgument(AIVehicleCopCar*, const volatile unsigned*);

void NFS_THISCALL DestroyCopCar_4334b0(AIVehicleCopCar* owner) { owner->Destroy(); }

__attribute__((naked, noipa)) void* NFS_THISCALL AIVehicleCopCar::ScalarDelete(void*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c[run]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [run] "i"(&DeleteCopCarArgument) : "memory");
}

__attribute__((naked, noipa)) AIVehicleCopCar* CreateCopCar_43d2c0(void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[run]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [run] "i"(&CreateCopCarArgument) : "memory");
}
} // namespace nfs::ai

NFS_BIND_CODE(0x0043d270, nfs::ai::AIVehicleCopCar::Construct);
NFS_DIAGNOSTIC_CODE(0x0043d270, nfs::ai::AIVehicleCopCar::Construct);
NFS_BIND_CODE(0x004334b0, nfs::ai::DestroyCopCar_4334b0);
NFS_DIAGNOSTIC_CODE(0x004334b0, nfs::ai::DestroyCopCar_4334b0);
NFS_BIND_CODE(0x00435290, nfs::ai::AIVehicleCopCar::ScalarDelete);
NFS_DIAGNOSTIC_CODE(0x00435290, nfs::ai::AIVehicleCopCar::ScalarDelete);
NFS_BIND_CODE(0x0043d2c0, nfs::ai::CreateCopCar_43d2c0);
NFS_DIAGNOSTIC_CODE(0x0043d2c0, nfs::ai::CreateCopCar_43d2c0);

namespace nfs::ai {

template <unsigned Offset>
__attribute__((naked, noipa)) void* NFS_THISCALL DeleteAIVehicleCopCarFromInterface(void*, unsigned) {
    // The destructor reads the original flags cell after cleanup.
    asm volatile("subl %[offset],%%ecx\n\tjmp %c[target]"
                 : : [offset] "i"(Offset), [target] "i"(&AIVehicleCopCar::ScalarDelete) : "memory");
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x00433500, nfs::ai::DeleteAIVehicleCopCarFromInterface<0x08u>);
NFS_DIAGNOSTIC_CODE(0x00433500, nfs::ai::DeleteAIVehicleCopCarFromInterface<0x08u>);
NFS_BIND_CODE(0x00433510, nfs::ai::DeleteAIVehicleCopCarFromInterface<0x4cu>);
NFS_DIAGNOSTIC_CODE(0x00433510, nfs::ai::DeleteAIVehicleCopCarFromInterface<0x4cu>);
NFS_BIND_CODE(0x00433520, nfs::ai::DeleteAIVehicleCopCarFromInterface<0x54u>);
NFS_DIAGNOSTIC_CODE(0x00433520, nfs::ai::DeleteAIVehicleCopCarFromInterface<0x54u>);
NFS_BIND_CODE(0x00433530, nfs::ai::DeleteAIVehicleCopCarFromInterface<0x758u>);
NFS_DIAGNOSTIC_CODE(0x00433530, nfs::ai::DeleteAIVehicleCopCarFromInterface<0x758u>);

NFS_BIND_CODE(0x004334e0, nfs::ai::CopCarVehicleAIFloatDefault<0xcc>);
NFS_DIAGNOSTIC_CODE(0x004334e0, nfs::ai::CopCarVehicleAIFloatDefault<0xcc>);

NFS_BIND_CODE(0x004334f0, nfs::ai::CopCarVehicleAIFloatDefault<0xd0>);
NFS_DIAGNOSTIC_CODE(0x004334f0, nfs::ai::CopCarVehicleAIFloatDefault<0xd0>);
