#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/ai/pursuit/aiactionpursuitoffroad.h"
#include "game/ai/pursuit/offroad_action_interfaces.h"
#include "game/math/legacy/rawmath.h"
#include "game/world/collision/wcollisionmgr.h"
#include "core/hook.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai {
namespace {
template<class T> T& Global(unsigned p) {return *reinterpret_cast<T*>(p);}
}

// The native scratch aliases the length with its rounded reciprocal, and
// the initial point with the collision filter and later the hit normal.
// Keep those publications in one object also passed to the world query.
struct AIActionPursuitOffRoad::WallProbe {
    float lengthOrInverse;
    float work[4];
    float heading[3];
    float place[3];
    float hit[3];
    float segment[8];
    float result[22];
};

__attribute__((noipa,optimize("no-omit-frame-pointer")))
unsigned AIActionPursuitOffRoad::SampleWallMotion(WallProbe& p,bool& slow) {
    static_assert(sizeof(WallProbe)==0xb0);
    static_assert(offsetof(WallProbe,heading)==0x14);
    static_assert(offsetof(WallProbe,place)==0x20);
    static_assert(offsetof(WallProbe,segment)==0x38);
    static_assert(offsetof(WallProbe,result)==0x58);
    volatile unsigned char below;
    unsigned reply;
    // The raw X word is already pending when the last square is added.
    // The body is reloaded before rounding length, then its table afterwards.
    asm volatile(
        "movl 0x4c(%%esi),%%ecx\n\tmovl (%%ecx),%%eax\n\tcall *0x24(%%eax)\n\t"
        "movl (%%eax),%%ecx\n\tmovl 4(%%eax),%%edx\n\tmovl 8(%%eax),%%eax\n\t"
        "movl %%eax,0x1c(%%edi)\n\tflds 0x1c(%%edi)\n\tfmuls 0x1c(%%edi)\n\t"
        "movl %%edx,0x18(%%edi)\n\tflds 0x18(%%edi)\n\tmovl %%ecx,0x14(%%edi)\n\tfmuls 0x18(%%edi)\n\t"
        "pushl %%ecx\n\tfaddp\n\tflds 0x14(%%edi)\n\tfmuls 0x14(%%edi)\n\tfaddp\n\tfstps (%%esp)\n\t"
        "call %P[root]\n\tmovl 0x4c(%%esi),%%ecx\n\tfstps (%%edi)\n\tmovl (%%ecx),%%edx\n\taddl $4,%%esp\n\tcall *0x20(%%edx)\n\t"
        "flds (%%edi)\n\tmovl (%%eax),%%ecx\n\tfcomps %[minimum]\n\tmovl 4(%%eax),%%edx\n\tmovl 8(%%eax),%%eax\n\t"
        "movl %%eax,0x28(%%edi)\n\tfnstsw %%ax\n\tmovl %%ecx,0x20(%%edi)\n\tmovl %%edx,0x24(%%edi)\n\t"
        "testb $5,%%ah\n\tsetnp %[below]"
        :"=a"(reply),[below]"=m"(below)
        :"S"(this),"D"(&p),[root]"i"(&math::SquareRootRaw),[minimum]"m"(NFS_OBJ(earlySharedFloatTwo))
        :"ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    slow=below!=0;return reply;
}

__attribute__((noipa,optimize("no-omit-frame-pointer")))
void AIActionPursuitOffRoad::BuildWallSegment(WallProbe& p) {
    volatile unsigned anchor=0;asm volatile(""::"m"(anchor):"memory");
    // Only the inverse publication narrows: the reach still multiplies the
    // unrounded reciprocal on ST(0). XYZ is evaluated X/Y/Z, stored Z/X/Y.
    asm volatile(
        "flds (%%edi)\n\tfadds %[extra]\n\tflds %[cap]\n\tfcomp %%st(1)\n\tfnstsw %%ax\n\ttestb $5,%%ah\n\tjp 1f\n\t"
        "fstp %%st(0)\n\tflds %[cap]\n\t1: flds %[one]\n\tmovl 0x20(%%edi),%%ecx\n\tfdivs (%%edi)\n\t"
        "movl 0x24(%%edi),%%edx\n\tmovl 0x28(%%edi),%%eax\n\tmovl %%ecx,4(%%edi)\n\tmovl %%ecx,0x38(%%edi)\n\t"
        "movl %%eax,0xc(%%edi)\n\tmovl $0x3f800000,0x10(%%edi)\n\tmovl 0x10(%%edi),%%ecx\n\t"
        "movl %%edx,8(%%edi)\n\tmovl %%eax,0x40(%%edi)\n\tmovl %%ecx,0x44(%%edi)\n\tmovl %%edx,0x3c(%%edi)\n\t"
        "movl $0x3f800000,0x10(%%edi)\n\tfsts (%%edi)\n\tfmulp\n\t"
        "flds 0x14(%%edi)\n\tfmul %%st(1),%%st\n\tfadds 0x20(%%edi)\n\t"
        "flds 0x18(%%edi)\n\tfmul %%st(2),%%st\n\tfadds 0x24(%%edi)\n\t"
        "flds 0x1c(%%edi)\n\tfmul %%st(3),%%st\n\tfadds 0x28(%%edi)\n\t"
        "fstps 0x34(%%edi)\n\tmovl 0x34(%%edi),%%edx\n\tfxch %%st(1)\n\tmovl %%edx,0xc(%%edi)\n\t"
        "fstps 4(%%edi)\n\tmovl 4(%%edi),%%eax\n\tmovl %%eax,0x48(%%edi)\n\tmovl 0x10(%%edi),%%eax\n\t"
        "fstps 8(%%edi)\n\tmovl 8(%%edi),%%ecx\n\tmovl %%ecx,0x4c(%%edi)\n\tfstp %%st(0)\n\t"
        "movl %%edx,0x50(%%edi)\n\tmovl %%eax,0x54(%%edi)"
        ::"D"(&p),[extra]"m"(NFS_OBJ(earlySharedFloatTen, .value)),[cap]"m"(NFS_OBJ(sharedFloat80)),[one]"m"(NFS_OBJ(sharedUnitAndBaseInterface, .unity))
        :"eax","ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
}

__attribute__((noipa,optimize("no-omit-frame-pointer")))
unsigned AIActionPursuitOffRoad::ProbeWall(WallProbe& p) {
    volatile unsigned anchor=0;asm volatile(""::"m"(anchor):"memory");unsigned reply;
    // All three query words precede publication of the overlaid filter.
    asm volatile(
        "leal 0x58(%%edi),%%ecx\n\tcall %P[construct]\n\tpushl $2\n\tleal 0x58(%%edi),%%ecx\n\tpushl %%ecx\n\t"
        "leal 0x38(%%edi),%%edx\n\tpushl %%edx\n\tleal 4(%%edi),%%ecx\n\tmovl $0,4(%%edi)\n\tmovl $3,8(%%edi)\n\tcall %P[query]"
        :"=a"(reply):"D"(&p),[construct]"i"(&world::Construct_4048c0),[query]"i"(&world::WCollisionMgr::CheckSegment)
        :"ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");return reply;
}

__attribute__((noipa,optimize("no-omit-frame-pointer")))
unsigned AIActionPursuitOffRoad::ProjectWallResponse(WallProbe& p,float* const volatile& actualOutput) {
    volatile unsigned anchor=0;asm volatile(""::"m"(anchor):"memory");unsigned reply;
    // Keep the second root wide, its argument pending through FMUL and FLD,
    // and the caller's pointer cell unread until the leaning branch accepts.
    asm volatile(
        "movl 0x58(%%edi),%%eax\n\tmovl 0x5c(%%edi),%%ecx\n\tmovl 0x60(%%edi),%%edx\n\t"
        "movl %%eax,0x2c(%%edi)\n\tflds 0x2c(%%edi)\n\tfsubs 0x20(%%edi)\n\t"
        "movl %%ecx,0x30(%%edi)\n\tflds 0x30(%%edi)\n\tmovl 0x6c(%%edi),%%ecx\n\tfsubs 0x24(%%edi)\n\t"
        "movl %%edx,0x34(%%edi)\n\tflds 0x34(%%edi)\n\tmovl 0x68(%%edi),%%eax\n\tfsubs 0x28(%%edi)\n\tmovl 0x70(%%edi),%%edx\n\t"
        "pushl %%ecx\n\tmovl %%eax,4(%%edi)\n\tfld %%st(0)\n\tmovl %%ecx,8(%%edi)\n\tfmul %%st(1),%%st\n\t"
        "movl %%edx,0xc(%%edi)\n\tfld %%st(2)\n\tfmul %%st(3),%%st\n\tfaddp\n\tfld %%st(3)\n\tfmul %%st(4),%%st\n\tfaddp\n\t"
        "fstps (%%esp)\n\tfstp %%st(0)\n\tfstp %%st(0)\n\tfstp %%st(0)\n\tcall %P[root]\n\t"
        "fmuls (%%edi)\n\tflds 0xc(%%edi)\n\taddl $4,%%esp\n\tfmuls 0x1c(%%edi)\n\t"
        "flds 8(%%edi)\n\tfmuls 0x18(%%edi)\n\tfaddp\n\tflds 4(%%edi)\n\tfmuls 0x14(%%edi)\n\tfaddp\n\tfmuls (%%edi)\n\t"
        "fcoms %[zero]\n\tfnstsw %%ax\n\ttestb $1,%%ah\n\tje 1f\n\tfld %%st(0)\n\tmovl (%%esi),%%eax\n\t"
        "fmul %%st(1),%%st\n\tfmuls %[factor]\n\tfld %%st(2)\n\tfmul %%st(3),%%st\n\tfdivrp %%st,%%st(1)\n\t"
        "fstp %%st(2)\n\tfstp %%st(0)\n\tflds 4(%%edi)\n\tfmul %%st(1),%%st\n\tfstps (%%eax)\n\t"
        "flds 8(%%edi)\n\tfmul %%st(1),%%st\n\tfstps 4(%%eax)\n\tflds 0xc(%%edi)\n\tfmul %%st(1),%%st\n\tfstps 8(%%eax)\n\t"
        "fstp %%st(0)\n\tjmp 2f\n\t1: fstp %%st(0)\n\tfstp %%st(0)\n\t2:"
        :"=a"(reply):"D"(&p),"S"(&actualOutput),[root]"i"(&math::SquareRootRaw),[zero]"m"(NFS_OBJ(sharedFloatZero)),[factor]"m"(NFS_OBJ(rdata_0089103C))
        :"ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");return reply;
}

unsigned AIActionPursuitOffRoad::AvoidWallsArgument(float* const volatile& actualOutput) {
    WallProbe p;bool slow;
    const unsigned sampled=SampleWallMotion(p,slow);if(slow)return sampled;
    BuildWallSegment(p);const unsigned hit=ProbeWall(p);if(hit==0)return hit;
    return ProjectWallResponse(p,actualOutput);
}
namespace {
__attribute__((noipa)) unsigned AvoidWallsArgument(AIActionPursuitOffRoad* self,float* const volatile* actual) {
    return self->AvoidWallsArgument(*actual);
}
}
__attribute__((naked)) void NFS_THISCALL AIActionPursuitOffRoad_UpdateAvoidWalls(void*,float*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\taddl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"::[body]"i"(&AvoidWallsArgument):"memory");
}
}
NFS_BIND_CODE(0x00412310,nfs::ai::AIActionPursuitOffRoad_UpdateAvoidWalls);
NFS_DIAGNOSTIC_CODE(0x00412310,nfs::ai::AIActionPursuitOffRoad_UpdateAvoidWalls);
