#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/ai/goals/aiactionheliexit.h"
#include "core/hook.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"
namespace nfs::ai {
namespace {
using namespace heli_exit;
template<class T> T& Global(unsigned address) {return *reinterpret_cast<T*>(address);}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void FillDirection(void* body,Vector* output) {
    volatile unsigned frameAnchor=0;
    asm volatile(""::"m"(frameAnchor):"memory");
    asm volatile("movl %%esi,%%ecx\n\tmovl (%%ecx),%%edx\n\tpushl %%edi\n\tcall *0x38(%%edx)"
        ::"S"(body),"D"(output)
        :"eax","ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
}
}
struct AIActionHeliExit::Motion {
    void* playerBody;
    heli_exit::Vector position;
    heli_exit::Vector hereOrDirection;
    heli_exit::Vector velocity;
};
void AIActionHeliExit::AccumulateTime(const volatile unsigned& actualStep) {
    asm volatile("flds (%1)\n\tfadds %0\n\tfstps %0"
        :"+m"(elapsed):"r"(&actualStep):"memory","st");
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void AIActionHeliExit::ReadMotion(Motion& motion) {
    motion.playerBody=heli_exit::PlayerBody();
    // Native position copies capture three words first, then interleave their
    // stores with the next body/table capture. Velocity receives a pending1.
    asm volatile(
        "movl (%%edi),%%ebx\n\tmovl %%ebx,%%ecx\n\tmovl (%%ecx),%%eax\n\tcall *0x20(%%eax)\n\t"
        "movl (%%eax),%%ecx\n\tmovl 4(%%eax),%%edx\n\tmovl 8(%%eax),%%eax\n\t"
        "movl %%ecx,4(%%edi)\n\tmovl 0x50(%%esi),%%ecx\n\tmovl %%edx,8(%%edi)\n\t"
        "movl (%%ecx),%%edx\n\tmovl %%eax,0xc(%%edi)\n\tcall *0x20(%%edx)\n\t"
        "movl (%%eax),%%ecx\n\tmovl 4(%%eax),%%edx\n\tmovl 8(%%eax),%%eax\n\t"
        "movl %%eax,0x18(%%edi)\n\tleal 0x1c(%%edi),%%eax\n\t"
        "movl %%ecx,0x10(%%edi)\n\tmovl %%edx,0x14(%%edi)\n\t"
        "movl (%%ebx),%%edx\n\tpushl %%eax\n\tmovl %%ebx,%%ecx\n\tcall *0x34(%%edx)"
        ::"S"(this),"D"(&motion)
        :"eax","ebx","ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
}
void AIActionHeliExit::AdvanceClimb(Motion& motion) {
    bool above;
    asm volatile("flds %[hereY]\n\tfsubs %[playerY]\n\tfcomps %[height]\n\tfnstsw %%ax\n\ttestb $0x41,%%ah"
        :"=@ccz"(above):[hereY]"m"(motion.hereOrDirection.y),[playerY]"m"(motion.position.y),
         [height]"m"(NFS_OBJ(earlySharedFloatFifteen)):"eax","cc","memory","st");
    if(!above)return;
    // Component FSTP32s precede stage publication; rise is loaded before it.
    asm volatile(
        "flds %[vx]\n\tfmuls %[lead]\n\tfadds %[px]\n\tfstps 0x64(%%esi)\n\t"
        "flds %[vy]\n\tfmuls %[lead]\n\tfadds %[py]\n\tfstps 0x68(%%esi)\n\t"
        "flds %[vz]\n\tfmuls %[lead]\n\tfadds %[pz]\n\tfstps 0x6c(%%esi)\n\t"
        "flds %[rise]\n\tmovl $1,0x70(%%esi)\n\tfadds 0x68(%%esi)\n\tfstps 0x68(%%esi)"
        ::"S"(this),[vx]"m"(motion.velocity.x),[vy]"m"(motion.velocity.y),[vz]"m"(motion.velocity.z),
          [px]"m"(motion.position.x),[py]"m"(motion.position.y),[pz]"m"(motion.position.z),
          [lead]"m"(NFS_OBJ(rdata_00891610)),[rise]"m"(NFS_OBJ(data_008EB1F8))
        :"memory","st");
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void AIActionHeliExit::AdvanceRetreat(Motion& motion,volatile unsigned& actualStep) {
    static_assert(offsetof(Motion,position)==4);
    static_assert(offsetof(Motion,hereOrDirection)==0x10);
    static_assert(offsetof(Motion,velocity)==0x1c);
    bool close;
    asm volatile(
        "flds 0x6c(%%esi)\n\tfsubs 0x18(%%edi)\n\tflds 0x68(%%esi)\n\tfsubs 0x14(%%edi)\n\t"
        "flds 0x64(%%esi)\n\tfsubs 0x10(%%edi)\n\tfld %%st(0)\n\tfmul %%st(1),%%st\n\t"
        "fld %%st(2)\n\tfmul %%st(3),%%st\n\tfaddp %%st,%%st(1)\n\t"
        "fld %%st(3)\n\tfmul %%st(4),%%st\n\tfaddp %%st,%%st(1)\n\t"
        "fcomps %[limit]\n\tfstp %%st(0)\n\tfnstsw %%ax\n\tfstp %%st(0)\n\t"
        "testb $5,%%ah\n\tfstp %%st(0)"
        :"=@ccnp"(close):"S"(this),"D"(&motion),[limit]"m"(NFS_OBJ(earlySharedFloatTwentyFive))
        :"eax","cc","memory","st","st(1)","st(2)","st(3)","st(4)");
    if(!close)return;
    FillDirection(motion.playerBody,&motion.hereOrDirection);
    // Native427AC8 overwrites the ORIGINAL incoming step word before forward.
    // The callback can change that word; the positive scale is read afterward.
    asm volatile(
        "movl 0x50(%%esi),%%ecx\n\tmovl (%%ecx),%%edx\n\tmovl $0x40400000,(%%ebx)\n\tcall *0x24(%%edx)\n\t"
        "flds 0x18(%%edi)\n\tfmuls 8(%%eax)\n\tflds 0x14(%%edi)\n\tfmuls 4(%%eax)\n\t"
        "faddp %%st,%%st(1)\n\tflds 0x10(%%edi)\n\tfmuls (%%eax)\n\tfaddp %%st,%%st(1)\n\t"
        "fcomps %[zero]\n\tfnstsw %%ax\n\ttestb $1,%%ah\n\tjne 1f\n\t"
        "flds %[negative]\n\tjmp 2f\n\t1: flds (%%ebx)\n\t2:\n\t"
        "flds 0x10(%%edi)\n\tfmul %%st(1),%%st\n\tfadds 0x1c(%%edi)\n\tfstps 0x1c(%%edi)\n\t"
        "flds 0x14(%%edi)\n\tfmul %%st(1),%%st\n\tfadds 0x20(%%edi)\n\tfstps 0x20(%%edi)\n\t"
        "flds 0x18(%%edi)\n\tfmul %%st(1),%%st\n\tfadds 0x24(%%edi)\n\tfstps 0x24(%%edi)\n\tfstp %%st(0)\n\t"
        "flds 0x1c(%%edi)\n\tfmuls %[back]\n\tfadds 4(%%edi)\n\tfstps 0x64(%%esi)\n\t"
        "flds 0x20(%%edi)\n\tfmuls %[back]\n\tfadds 8(%%edi)\n\tfstps 0x68(%%esi)\n\t"
        "flds 0x24(%%edi)\n\tfmuls %[back]\n\tfadds 0xc(%%edi)\n\tfstps 0x6c(%%esi)\n\t"
        "flds %[rise]\n\tmovl $2,0x70(%%esi)\n\tfadds 8(%%edi)\n\tfadds %[extra]\n\tfstps 0x68(%%esi)"
        ::"S"(this),"D"(&motion),"b"(&actualStep),[zero]"m"(NFS_OBJ(sharedFloatZero)),
          [negative]"m"(NFS_OBJ(rdata_00891618)),[back]"m"(NFS_OBJ(rdata_00891614)),
          [rise]"m"(NFS_OBJ(data_008EB1F8)),[extra]"m"(NFS_OBJ(earlySharedFloatFive))
        :"eax","ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
unsigned AIActionHeliExit::Start() {
    volatile unsigned frameAnchor=0;
    asm volatile(""::"m"(frameAnchor):"memory");
    unsigned reply;
    asm volatile(
        "movl 0x50(%%esi),%%ecx\n\tmovl $0,0x70(%%esi)\n\tmovl (%%ecx),%%eax\n\tcall *0x20(%%eax)\n\t"
        "movl (%%eax),%%edx\n\tmovl %%edx,0x64(%%esi)\n\t"
        "movl 4(%%eax),%%edx\n\tmovl %%edx,0x68(%%esi)\n\t"
        "movl 8(%%eax),%%edx\n\tmovl %%edx,0x6c(%%esi)\n\t"
        "movl 0x54(%%esi),%%ecx\n\tmovl (%%ecx),%%eax\n\tleal 0x64(%%esi),%%edx\n\t"
        "pushl %%edx\n\tcall *0x2c(%%eax)\n\t"
        "flds %[rise]\n\tfadds 0x68(%%esi)\n\tfstps 0x68(%%esi)"
        :"=a"(reply):"S"(this),[rise]"m"(NFS_OBJ(data_008EB1F8))
        :"ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    return reply;
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
unsigned AIActionHeliExit::PublishCommands() {
    volatile unsigned frameAnchor=0;
    asm volatile(""::"m"(frameAnchor):"memory");
    unsigned reply;
    // Pilot table is held across body.forward, but the pilot instance is read
    // again afterward. Each RET consumes its native pending argument packet.
    asm volatile(
        "movl 0x54(%%esi),%%ecx\n\tmovl (%%ecx),%%eax\n\tsubl $12,%%esp\n\t"
        "movl 0x64(%%esi),%%edx\n\tmovl %%edx,(%%esp)\n\t"
        "movl 0x68(%%esi),%%edx\n\tmovl 0x6c(%%esi),%%ebx\n\t"
        "movl %%edx,4(%%esp)\n\tmovl %%ebx,8(%%esp)\n\tcall *0xc(%%eax)\n\t"
        "movl 0x48(%%esi),%%ecx\n\tmovl (%%ecx),%%eax\n\tpushl $0x42c80000\n\tcall *0x38(%%eax)\n\t"
        "movl 0x50(%%esi),%%ecx\n\tmovl 0x54(%%esi),%%edx\n\t"
        "movl (%%ecx),%%eax\n\tmovl (%%edx),%%ebx\n\tcall *0x24(%%eax)\n\t"
        "movl 0x54(%%esi),%%ecx\n\tpushl %%eax\n\tcall *0x14(%%ebx)\n\t"
        "movl 0x48(%%esi),%%ecx\n\tmovl (%%ecx),%%edx\n\tleal 0x64(%%esi),%%eax\n\t"
        "pushl %%eax\n\tcall *0x3c(%%edx)\n\t"
        "movl 0x48(%%esi),%%ecx\n\tmovl (%%ecx),%%eax\n\tpushl $7\n\tcall *0x2c(%%eax)"
        :"=a"(reply):"S"(this)
        :"ebx","ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    return reply;
}
unsigned AIActionHeliExit::Update(volatile unsigned& actualStep) {
    AccumulateTime(actualStep);
    Motion motion;
    ReadMotion(motion);
    const unsigned currentStage=stage;
    if(currentStage==0)AdvanceClimb(motion);
    else if(currentStage==1)AdvanceRetreat(motion,actualStep);
    return PublishCommands();
}
namespace {
__attribute__((noipa)) unsigned UpdateArgument(AIActionHeliExit* self,volatile unsigned* step) {
    return self->Update(*step);
}
}
unsigned NFS_THISCALL StartHeliExit_406e20(void* self,unsigned) {
    return static_cast<AIActionHeliExit*>(self)->Start();
}
__attribute__((naked)) unsigned NFS_THISCALL UpdateHeliExit_4279f0(void*,unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\taddl $8,%%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\tret $4"::"i"(&UpdateArgument));
}
}
NFS_BIND_CODE(0x00406e20,nfs::ai::StartHeliExit_406e20);
NFS_DIAGNOSTIC_CODE(0x00406e20,nfs::ai::StartHeliExit_406e20);
NFS_BIND_CODE(0x004279f0,nfs::ai::UpdateHeliExit_4279f0);
NFS_DIAGNOSTIC_CODE(0x004279f0,nfs::ai::UpdateHeliExit_4279f0);
