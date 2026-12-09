#include "game/car/suspension/suspension_spline_steering.h"
#include "core/hook.h"

#if defined(__i386__)
namespace nfs::car {
void BuildSplineSteeringBorrowed(SuspensionSpline* self,
                                SuspensionSteeringArguments* arguments) {
    self->BuildSteeringDirections(*arguments);
}
// Retain the three original words, including the first word's scratch writes
// and the pointer reads on the far side of the two existing callbacks.
__attribute__((naked, noipa))
void NFS_THISCALL SuspensionSpline::BuildSteeringDirectionsEntry(
    void*, void*, float*, float*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $12"
                 :: "i"(&BuildSplineSteeringBorrowed) : "memory");
}
} // namespace nfs::car
NFS_BIND_CODE(0x00691860, nfs::car::SuspensionSpline::BuildSteeringDirectionsEntry);
NFS_DIAGNOSTIC_CODE(0x00691860, nfs::car::SuspensionSpline::BuildSteeringDirectionsEntry);

#else
namespace nfs::car {
void SuspensionSpline::BuildSteeringDirectionsEntry(void*self,void*state,float*scratch,float*output){SuspensionSteeringArguments a{{static_cast<ChassisState*>(state)},scratch,output};static_cast<SuspensionSpline*>(self)->BuildSteeringDirections(a);}
}
#endif
