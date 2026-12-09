#include "game/camera/controllers/cameraai_director.h"

#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs { unsigned HashString(const char*); }
namespace nfs::hash { unsigned long long Hash64String(const char*); }

namespace nfs::camera {

__attribute__((naked, noipa)) void CameraAI_Director::StartTotaledPacket(
    [[maybe_unused]] CameraAI_Director* director) {
    // 479D83..DD5: the two hash argument cells become key words two/three.
    asm volatile(
        "push %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 3,-8\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-12\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-16\n\t"
        "mov 16(%%esp),%%esi\n\tpush %[text]\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[wide]\n\tpush %[text]\n\t.cfi_adjust_cfa_offset 4\n\t"
        "mov %%eax,%%edi\n\tmov %%edx,%%ebx\n\tcall %P[narrow]\n\t"
        "mov %%eax,0x18(%%esi)\n\tmovl %[text],0x1c(%%esi)\n\t"
        "mov %%edi,0x10(%%esi)\n\tmov %%ebx,0x14(%%esi)\n\t"
        "movl $0x40000000,0x2b8(%%esi)\n\tmov 0x10(%%esi),%%ecx\n\t"
        "sub $8,%%esp\n\t.cfi_adjust_cfa_offset 8\n\tmov %%esp,%%eax\n\t"
        "mov %%ecx,(%%eax)\n\tmov 0x14(%%esi),%%edx\n\tmov %%edx,4(%%eax)\n\t"
        "mov 0x18(%%esi),%%ecx\n\tmov %%ecx,8(%%eax)\n\t"
        "mov 0x1c(%%esi),%%edx\n\tmov %%esi,%%ecx\n\tmov %%edx,12(%%eax)\n\t"
        "call " NFS_ASM_CODE(4691952) "\n\t.cfi_adjust_cfa_offset -16\n\t"
        "pop %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 7\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\t"
        "pop %%ebx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 3\n\tret"
        :: [wide] "i"(&hash::Hash64String), [narrow] "i"(&::nfs::HashString),
           [text] "i"(NFS_AT(rdata_00894FE8)) : "memory");
}

void CameraAI_Director::TotaledStart() {
    StartTotaledPacket(this);
}

void NFS_THISCALL StartTotaled_479d80(void* self) {
    static_cast<CameraAI_Director*>(self)->TotaledStart();
}

} // namespace nfs::camera

NFS_BIND_CODE(0x00479D80, nfs::camera::StartTotaled_479d80);
NFS_DIAGNOSTIC_CODE(0x00479D80, nfs::camera::StartTotaled_479d80);
