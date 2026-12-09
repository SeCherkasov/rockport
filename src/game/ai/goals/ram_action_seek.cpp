#if !defined(__x86_64__)
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/ai/goals/aiactionram.h"
#include "game/math/vectors/vector_constants.h"
#include "game/ai/goals/ram_action_interfaces.h"
#include "game/math/legacy/rawmath.h"
#include "core/hook.h"
#include "game/ai/original_data/objects.h"
#include "game/math/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
long double UMath_Normalize(float*);
long double LengthOf_410180(const float*);
bool WWorldMath_IntersectCircle(float,float,float,float,float,float,float,float*,float*);
}
namespace nfs::sweep06 { long double Distance_4100a0(const float*,const float*); }
namespace nfs::ai {
namespace ram {
struct SeekFrame {
    TargetRecord* target;
    Point base,motion,other,forward,right;
    const float* seated;
    unsigned offsetWords[3];
    Point apart,offset,aim;
    float offsetSpan,apartSpan,aimSpan,clearance;
    float roots[2];
    Point arc,leftward,rightward;
    float swing,alongZ;
    Point temporaryAim,temporaryRight;
};
static_assert(offsetof(SeekFrame,base)==4);
static_assert(offsetof(SeekFrame,motion)==16);
static_assert(offsetof(SeekFrame,other)==28);
static_assert(offsetof(SeekFrame,forward)==40);
static_assert(offsetof(SeekFrame,right)==52);
static_assert(offsetof(SeekFrame,seated)==64);
static_assert(offsetof(SeekFrame,offsetWords)==68);
static_assert(offsetof(SeekFrame,apart)==80);
static_assert(offsetof(SeekFrame,offset)==92);
static_assert(offsetof(SeekFrame,aim)==104);
static_assert(offsetof(SeekFrame,offsetSpan)==116);
static_assert(offsetof(SeekFrame,apartSpan)==120);
static_assert(offsetof(SeekFrame,aimSpan)==124);
static_assert(offsetof(SeekFrame,clearance)==128);
static_assert(offsetof(SeekFrame,roots)==132);
static_assert(offsetof(SeekFrame,arc)==140);
static_assert(offsetof(SeekFrame,leftward)==152);
static_assert(offsetof(SeekFrame,rightward)==164);
static_assert(offsetof(SeekFrame,swing)==176);
static_assert(offsetof(SeekFrame,alongZ)==180);
static_assert(offsetof(SeekFrame,temporaryAim)==184);
static_assert(offsetof(SeekFrame,temporaryRight)==196);
static_assert(sizeof(SeekFrame)==208);
}
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
using namespace ram;
void SnapshotWords3(void* destination,const void* source) {
    asm volatile("movl (%%esi),%%eax\n\tmovl 4(%%esi),%%edx\n\tmovl 8(%%esi),%%ecx\n\t"
        "movl %%eax,(%%edi)\n\tmovl %%edx,4(%%edi)\n\tmovl %%ecx,8(%%edi)"
        ::"S"(source),"D"(destination):"eax","ecx","edx","memory");
}
bool Below(long double value,const volatile float& threshold) {
    unsigned char result;
    asm volatile("fcomps %[threshold]\n\tfnstsw %%ax\n\ttestb $5,%%ah\n\tsetnp %[result]"
        :[result]"=qm"(result):"t"(value),[threshold]"m"(threshold):"eax","st","cc","memory");
    return result!=0;
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void NormalizeAndReadOffset(AIActionRam* action,SeekFrame& frame) {
    unsigned negativeX;
    asm volatile("leal 40(%%edi),%%eax\n\tpushl %%eax\n\tcall %P[normalize]\n\tfstp %%st(0)\n\t"
        "movl 48(%%edi),%%ecx\n\tflds 40(%%edi)\n\tfchs\n\tmovl %%ecx,52(%%edi)\n\tfstps %[negative]\n\t"
        "movl %[negative],%%ecx\n\tleal 52(%%edi),%%eax\n\tpushl %%eax\n\t"
        "movl $0,56(%%edi)\n\tmovl %%ecx,60(%%edi)\n\tcall %P[normalize]\n\tfstp %%st(0)\n\t"
        "movl 84(%%esi),%%ecx\n\tmovl (%%ecx),%%edx\n\taddl $8,%%esp\n\tcall *84(%%edx)\n\tmovl %%eax,64(%%edi)"
        :[negative]"=m"(negativeX):"S"(action),"D"(&frame),[normalize]"i"(&math::UMath_Normalize)
        :"eax","ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
}
// One physical sqrt word is reused through all three length publications.
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void BuildGeometryAndSpans(SeekFrame& frame) {
    asm volatile("movl 64(%%esi),%%edi\n\tflds 4(%%esi)\n\tfsubs 28(%%esi)\n\tmovl (%%edi),%%ecx\n\t"
        "flds 8(%%esi)\n\tmovl 4(%%edi),%%edx\n\tfsubs 32(%%esi)\n\tmovl 8(%%edi),%%eax\n\t"
        "flds 12(%%esi)\n\tmovl %%eax,76(%%esi)\n\tfsubs 36(%%esi)\n\tmovl %%ecx,68(%%esi)\n\tmovl %%edx,72(%%esi)\n\t"
        "fstps 88(%%esi)\n\tfxch %%st(1)\n\tfstps 80(%%esi)\n\tfstps 84(%%esi)\n\t"
        "flds 76(%%esi)\n\tfmuls 40(%%esi)\n\tflds 44(%%esi)\n\tfmuls 76(%%esi)\n\t"
        "flds 76(%%esi)\n\tfmuls 48(%%esi)\n\tfstps 180(%%esi)\n\t"
        "flds 52(%%esi)\n\tfmuls 68(%%esi)\n\tfadd %%st(2),%%st\n\tfstps 92(%%esi)\n\t"
        "flds 56(%%esi)\n\tfmuls 68(%%esi)\n\tfadd %%st(1),%%st\n\tfstps 96(%%esi)\n\tfstp %%st(0)\n\tfstp %%st(0)\n\t"
        "flds 60(%%esi)\n\tfmuls 68(%%esi)\n\tfadds 180(%%esi)\n\tfstps 100(%%esi)\n\t"
        "flds 80(%%esi)\n\tfadds 92(%%esi)\n\tflds 84(%%esi)\n\tfadds 96(%%esi)\n\tflds 88(%%esi)\n\tfadds 100(%%esi)\n\t"
        "fstps 192(%%esi)\n\tfxch %%st(1)\n\tfstps 184(%%esi)\n\tmovl 192(%%esi),%%edx\n\tfstps 188(%%esi)\n\t"
        "flds 92(%%esi)\n\tmovl 184(%%esi),%%ecx\n\tfmuls 92(%%esi)\n\tmovl 188(%%esi),%%eax\n\tflds 100(%%esi)\n\t"
        "pushl %%ecx\n\tfmuls 100(%%esi)\n\tmovl %%edx,112(%%esi)\n\tmovl %%eax,108(%%esi)\n\tfaddp %%st,%%st(1)\n\tmovl %%ecx,104(%%esi)\n\t"
        "fstps (%%esp)\n\tcall %P[root]\n\tfstps 116(%%esi)\n\t"
        "flds 80(%%esi)\n\tfmuls 80(%%esi)\n\tflds 88(%%esi)\n\tfmuls 88(%%esi)\n\tfaddp %%st,%%st(1)\n\tfstps (%%esp)\n\tcall %P[root]\n\tfstps 120(%%esi)\n\t"
        "flds 112(%%esi)\n\tfmuls 112(%%esi)\n\tflds 104(%%esi)\n\tfmuls 104(%%esi)\n\tfaddp %%st,%%st(1)\n\tfstps (%%esp)\n\tcall %P[root]\n\tfstps 124(%%esi)\n\taddl $4,%%esp"
        :"+m"(frame):"S"(&frame),[root]"i"(&math::SquareRootRaw)
        :"eax","ecx","edx","edi","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
bool ReadLateDetourAndClearance(SeekFrame& frame,const unsigned* actualFlag) {
    unsigned char flag;
    asm volatile("flds 116(%%esi)\n\tfcomps 120(%%esi)\n\tfnstsw %%ax\n\ttestb $5,%%ah\n\tjp 1f\n\t"
        "flds 116(%%esi)\n\tjmp 2f\n\t1: flds 120(%%esi)\n\t2: fsubs %[margin]\n\t"
        "movb (%%edi),%%al\n\ttestb %%al,%%al\n\tfstps 128(%%esi)\n\tsetne %[flag]"
        :[flag]"=qm"(flag),"+m"(frame):"S"(&frame),"D"(actualFlag),[margin]"m"(NFS_OBJ(aiOneFifth).value)
        :"eax","cc","memory","st","st(1)");
    return flag!=0;
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
bool CirclePacket(SeekFrame& frame,unsigned* actualFlag) {
    unsigned reply;
    asm volatile("movl 128(%%esi),%%edx\n\tflds 88(%%esi)\n\tfchs\n\tleal 132(%%esi),%%eax\n\tpushl %%eax\n\tfstps (%%edi)\n\t"
        "movl 100(%%esi),%%eax\n\tflds 80(%%esi)\n\tfchs\n\tleal 136(%%esi),%%ecx\n\tpushl %%ecx\n\tmovl 92(%%esi),%%ecx\n\t"
        "pushl %%edx\n\tmovl (%%edi),%%edx\n\tpushl $0\n\tpushl $0\n\tpushl %%eax\n\tpushl %%ecx\n\tpushl %%edx\n\tpushl %%ecx\n\tfstps (%%esp)\n\t"
        "call %P[circle]\n\taddl $36,%%esp"
        :"=a"(reply),"+m"(frame):"S"(&frame),"D"(actualFlag),[circle]"i"(&math::WWorldMath_IntersectCircle)
        :"ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    return static_cast<unsigned char>(reply)!=0;
}
// Seven cdecl words remain live across arc construction, scaling and distance.
// The real detour word is scratch first for -apartZ, then for swing32 and leftDistance32.
__attribute__((noipa,optimize("no-omit-frame-pointer")))
bool ScaleArcsAndChooseRight(SeekFrame& frame,unsigned* actualFlag) {
    unsigned char right;
    asm volatile("movl (%%edi),%%eax\n\tflds 116(%%esi)\n\tfmuls %[swing]\n\tmovl 80(%%esi),%%ecx\n\tmovl %%eax,140(%%esi)\n\tfstps (%%edi)\n\t"
        "leal 140(%%esi),%%edx\n\tpushl %%edx\n\tmovl $0,144(%%esi)\n\tmovl %%ecx,148(%%esi)\n\tcall %P[length]\n\tfdivrs (%%edi)\n\t"
        "flds 140(%%esi)\n\tfmul %%st(1),%%st\n\tfstps 140(%%esi)\n\tflds 144(%%esi)\n\tfmul %%st(1),%%st\n\tfstps 144(%%esi)\n\tfmuls 148(%%esi)\n\t"
        "flds 140(%%esi)\n\tfadds 80(%%esi)\n\tflds 144(%%esi)\n\tfadds 84(%%esi)\n\tfld %%st(2)\n\tfadds 88(%%esi)\n\tfstps 160(%%esi)\n\tfxch %%st(1)\n\tfstps 152(%%esi)\n\tfstps 156(%%esi)\n\t"
        "flds 80(%%esi)\n\tfsubs 140(%%esi)\n\tflds 84(%%esi)\n\tfsubs 144(%%esi)\n\tflds 88(%%esi)\n\tfsub %%st(3),%%st\n\t"
        "fstps 204(%%esi)\n\tmovl 204(%%esi),%%ecx\n\tfxch %%st(1)\n\tfstps 196(%%esi)\n\tmovl 196(%%esi),%%edx\n\tmovl %%edx,164(%%esi)\n\t"
        "fstps 200(%%esi)\n\tmovl 200(%%esi),%%eax\n\tleal 152(%%esi),%%edx\n\tpushl %%edx\n\tfstp %%st(0)\n\tmovl %%eax,168(%%esi)\n\tmovl %%ecx,172(%%esi)\n\t"
        "call %P[length]\n\tfdivrs 124(%%esi)\n\tleal 164(%%esi),%%eax\n\tpushl %%eax\n\t"
        "flds 152(%%esi)\n\tfmul %%st(1),%%st\n\tfstps 152(%%esi)\n\tflds 156(%%esi)\n\tfmul %%st(1),%%st\n\tfstps 156(%%esi)\n\tflds 160(%%esi)\n\tfmul %%st(1),%%st\n\tfstps 160(%%esi)\n\tfstp %%st(0)\n\t"
        "call %P[length]\n\tfdivrs 124(%%esi)\n\tflds 164(%%esi)\n\tfmul %%st(1),%%st\n\tfstps 164(%%esi)\n\t"
        "flds 168(%%esi)\n\tfmul %%st(1),%%st\n\tleal 104(%%esi),%%ecx\n\tpushl %%ecx\n\tleal 152(%%esi),%%edx\n\tfstps 168(%%esi)\n\tpushl %%edx\n\t"
        "flds 172(%%esi)\n\tfmul %%st(1),%%st\n\tfstps 172(%%esi)\n\tfstp %%st(0)\n\tcall %P[distance]\n\tfstps (%%edi)\n\t"
        "leal 104(%%esi),%%eax\n\tpushl %%eax\n\tleal 164(%%esi),%%ecx\n\tpushl %%ecx\n\tcall %P[distance]\n\tfcomps (%%edi)\n\taddl $28,%%esp\n\t"
        "fnstsw %%ax\n\ttestb $5,%%ah\n\tsetnp %[right]"
        :[right]"=qm"(right),"+m"(frame):"S"(&frame),"D"(actualFlag),[swing]"m"(NFS_OBJ(rdata_00891084)),[length]"i"(&math::LengthOf_410180),[distance]"i"(&sweep06::Distance_4100a0)
        :"eax","ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    return right!=0;
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
float* PublishRoundedSeek(SeekFrame& frame,float* const* actualOutput,bool detour) {
    float* result;
    if(detour){
        asm volatile("flds 152(%%esi)\n\tmovl (%%edi),%%eax\n\tfadds 4(%%esi)\n\tfstps (%%eax)\n\t"
            "flds 156(%%esi)\n\tfadds 8(%%esi)\n\tfstps 4(%%eax)\n\tflds 160(%%esi)\n\tfadds 12(%%esi)\n\tfstps 8(%%eax)"
            :"=a"(result):"S"(&frame),"D"(actualOutput):"memory","st");
    }else{
        asm volatile("flds 4(%%esi)\n\tmovl (%%edi),%%eax\n\tfadds 92(%%esi)\n\tfstps (%%eax)\n\t"
            "flds 96(%%esi)\n\tfadds 8(%%esi)\n\tfstps 4(%%eax)\n\tflds 12(%%esi)\n\tfadds 100(%%esi)\n\tfstps 8(%%eax)"
            :"=a"(result):"S"(&frame),"D"(actualOutput):"memory","st");
    }
    return result;
}
}

float* AIActionRam::GetSeekPosition(float* const& output,unsigned& detour) {
    SeekFrame frame;
    SnapshotAnchorMotion(frame);
    ChooseSeekDirection(frame);
    NormalizeSeekBasis(frame);
    BuildSeekGeometry(frame);
    const bool chooseDetour=ShouldDetour(frame,detour)&&IntersectsDetourCircle(frame,detour);
    if(chooseDetour)SelectDetour(frame,detour);
    return PublishSeek(frame,output,chooseDetour);
}
void AIActionRam::SnapshotAnchorMotion(SeekFrame& frame) {
    void* const current=vehicle;
    frame.target=static_cast<TargetRecord*>(TableOf<VehicleTable>(current).target(current));
    void* mover;
    asm volatile("movl 16(%%esi),%%edx\n\tmovl 20(%%esi),%%eax\n\tmovl 24(%%esi),%%ecx\n\t"
        "movl %%eax,8(%%edi)\n\tmovl 28(%%esi),%%eax\n\ttestl %%eax,%%eax\n\tmovl %%edx,4(%%edi)\n\tmovl %%ecx,12(%%edi)"
        :"=a"(mover),"+m"(frame):"S"(frame.target),"D"(&frame):"ecx","edx","cc","memory");
    const float* source=::nfs::math::vectorConstants.zeroVector;
    if(mover!=nullptr){void* const body=TableOf<MoverTable>(mover).body(mover);source=TableOf<BodyTable>(body).velocity(body);}
    SnapshotWords3(&frame.motion,source);
}
void AIActionRam::ChooseSeekDirection(SeekFrame& frame) {
    void* const body=rigidBody;
    const float* const position=TableOf<BodyTable>(body).position(body);
    void* mover;
    asm volatile("movl (%%ebx),%%ecx\n\tmovl 4(%%ebx),%%edx\n\tmovl 8(%%ebx),%%eax\n\t"
        "movl %%eax,36(%%edi)\n\tmovl 28(%%esi),%%eax\n\ttestl %%eax,%%eax\n\tmovl %%ecx,28(%%edi)\n\tmovl %%edx,32(%%edi)"
        :"=a"(mover),"+m"(frame):"b"(position),"S"(frame.target),"D"(&frame):"ecx","edx","cc","memory");
    bool moving=false;
    if(mover!=nullptr){void* const inner=TableOf<MoverTable>(mover).body(mover);moving=!Below(TableOf<BodyTable>(inner).directionSpeed(inner),NFS_OBJ(rdata_00891080));}
    SnapshotWords3(&frame.forward,moving?static_cast<const void*>(&frame.motion):static_cast<const void*>(frame.target->direction));
}
void AIActionRam::NormalizeSeekBasis(SeekFrame& frame) { NormalizeAndReadOffset(this,frame); }
void AIActionRam::BuildSeekGeometry(SeekFrame& frame) { BuildGeometryAndSpans(frame); }
bool AIActionRam::ShouldDetour(SeekFrame& frame,unsigned& actualFlag) {
    if(!ReadLateDetourAndClearance(frame,&actualFlag))return false;
    unsigned char result;
    asm volatile("flds %[clearance]\n\tfcomps %[limit]\n\tfnstsw %%ax\n\ttestb $0x41,%%ah\n\tsetp %[result]"
        :[result]"=qm"(result):[clearance]"m"(frame.clearance),[limit]"m"(NFS_OBJ(earlySharedFloat0p1))
        :"eax","st","cc","memory");
    return result!=0;
}
bool AIActionRam::IntersectsDetourCircle(SeekFrame& frame,unsigned& actualFlag) { return CirclePacket(frame,&actualFlag); }
void AIActionRam::SelectDetour(SeekFrame& frame,unsigned& actualFlag) {
    if(ScaleArcsAndChooseRight(frame,&actualFlag))SnapshotWords3(&frame.leftward,&frame.rightward);
}
float* AIActionRam::PublishSeek(SeekFrame& frame,float* const& output,bool detour) { return PublishRoundedSeek(frame,&output,detour); }

namespace {
__attribute__((noipa)) float* SeekArguments(AIActionRam* action,unsigned* cells) {
    return action->GetSeekPosition(*reinterpret_cast<float* const*>(cells),cells[1]);
}
}
__attribute__((naked)) float* NFS_THISCALL SeekRam_4135f0(void*,float*,unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\taddl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"::"i"(&SeekArguments));
}
}
NFS_BIND_CODE(0x004135f0,nfs::ai::SeekRam_4135f0);
NFS_DIAGNOSTIC_CODE(0x004135f0,nfs::ai::SeekRam_4135f0);

#endif
