#if !defined(__x86_64__)
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/ai/goals/aiactionram.h"
#include "game/math/vectors/vector_constants.h"
#include "game/ai/goals/ram_action_interfaces.h"
#include "game/math/legacy/rawmath.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"
namespace nfs::ai {
namespace ram {
struct SteeringFrame {
    Point position,ownVelocity,scratch;
    const float* targetVelocity;
    unsigned targetWords[3];
    float targetSpeed;
    unsigned aimWords[3];
    float deltaZ,lead,ledX,aimX,aimY,sumZ;
};
static_assert(offsetof(SteeringFrame,position)==0);
static_assert(offsetof(SteeringFrame,ownVelocity)==12);
static_assert(offsetof(SteeringFrame,scratch)==24);
static_assert(offsetof(SteeringFrame,targetVelocity)==36);
static_assert(offsetof(SteeringFrame,targetWords)==40);
static_assert(offsetof(SteeringFrame,targetSpeed)==52);
static_assert(offsetof(SteeringFrame,aimWords)==56);
static_assert(offsetof(SteeringFrame,deltaZ)==68);
static_assert(offsetof(SteeringFrame,lead)==72);
static_assert(offsetof(SteeringFrame,ledX)==76);
static_assert(offsetof(SteeringFrame,aimX)==80);
static_assert(offsetof(SteeringFrame,aimY)==84);
static_assert(offsetof(SteeringFrame,sumZ)==88);
}
namespace {
using namespace ram;
template<class T>T& Global(unsigned address){return *reinterpret_cast<T*>(address);}
// The first sqrt word remains pending through both roots and the point
// snapshot. The incoming point word becomes the rounded lead at413BF4.
// FST publishes the rounded speed while FCOMP consumes its wide value.
__attribute__((noipa,optimize("no-omit-frame-pointer")))
float* LeadAndPublishSteering(SteeringFrame& frame,const void* const* actualCells) {
    float* result;
    asm volatile("movl 36(%%esi),%%eax\n\tflds 16(%%esi)\n\tmovl (%%eax),%%ecx\n\tfmuls 16(%%esi)\n\t"
        "movl 4(%%eax),%%edx\n\tflds 20(%%esi)\n\tmovl 8(%%eax),%%eax\n\tfmuls 20(%%esi)\n\tpushl %%ecx\n\t"
        "movl %%ecx,40(%%esi)\n\tfaddp %%st,%%st(1)\n\tflds 12(%%esi)\n\tmovl %%edx,44(%%esi)\n\t"
        "fmuls 12(%%esi)\n\tmovl %%eax,48(%%esi)\n\tfaddp %%st,%%st(1)\n\tfstps (%%esp)\n\tcall %P[root]\n\tfstp %%st(0)\n\t"
        "flds 44(%%esi)\n\tfmuls 44(%%esi)\n\tflds 48(%%esi)\n\tfmuls 48(%%esi)\n\tfaddp %%st,%%st(1)\n\t"
        "flds 40(%%esi)\n\tfmuls 40(%%esi)\n\tfaddp %%st,%%st(1)\n\tfstps (%%esp)\n\tcall %P[root]\n\t"
        "movl 4(%%edi),%%ecx\n\tmovl (%%ecx),%%ecx\n\tfsts 52(%%esi)\n\tfcomps %[threshold]\n\tmovl (%%ecx),%%eax\n\tmovl %%eax,56(%%esi)\n\t"
        "movl 4(%%ecx),%%eax\n\tmovl 8(%%ecx),%%edx\n\tmovl %%eax,60(%%esi)\n\tfnstsw %%ax\n\taddl $4,%%esp\n\t"
        "testb $0x41,%%ah\n\tmovl %%edx,64(%%esi)\n\tjne 1f\n\t"
        "flds (%%ecx)\n\tfsubs (%%esi)\n\tflds 4(%%ecx)\n\tfsubs 4(%%esi)\n\tflds 8(%%ecx)\n\tfsubs 8(%%esi)\n\tfstps 68(%%esi)\n\t"
        "flds %[one]\n\tfdivs 52(%%esi)\n\tflds 44(%%esi)\n\tfmul %%st(2),%%st\n\tflds 68(%%esi)\n\tfmuls 48(%%esi)\n\t"
        "faddp %%st,%%st(1)\n\tfld %%st(3)\n\tfmuls 40(%%esi)\n\tfaddp %%st,%%st(1)\n\tfmul %%st(1),%%st\n\t"
        "fmul %%st(1),%%st\n\tfmuls %[gain]\n\tmovl 4(%%edi),%%edx\n\tfstps (%%edx)\n\tfstp %%st(0)\n\t"
        "flds (%%edx)\n\tfmuls 40(%%esi)\n\tfadd %%st(2),%%st\n\tfstps 76(%%esi)\n\t"
        "flds 44(%%esi)\n\tfmuls (%%edx)\n\tfadd %%st(1),%%st\n\tfstp %%st(2)\n\tfstp %%st(0)\n\t"
        "flds 48(%%esi)\n\tfmuls (%%edx)\n\tfadds 68(%%esi)\n\tflds 76(%%esi)\n\tfadds (%%esi)\n\tfstps 56(%%esi)\n\t"
        "flds 4(%%esi)\n\tfadd %%st(2),%%st\n\tfstps 60(%%esi)\n\tflds 8(%%esi)\n\tfadd %%st(1),%%st\n\t"
        "fstp %%st(2)\n\tfstp %%st(0)\n\tjmp 2f\n\t1: flds 64(%%esi)\n\t"
        "2: flds 40(%%esi)\n\tmovl (%%edi),%%eax\n\tmovl (%%eax),%%eax\n\tfadds 56(%%esi)\n\tflds 44(%%esi)\n\tfadds 60(%%esi)\n\t"
        "flds 48(%%esi)\n\tfadd %%st(3),%%st\n\tfstps 88(%%esi)\n\tfxch %%st(1)\n\tfsubs (%%esi)\n\tfstps (%%eax)\n\t"
        "fsubs 4(%%esi)\n\tfstps 4(%%eax)\n\tfstp %%st(0)\n\tflds 88(%%esi)\n\tfsubs 8(%%esi)\n\tfstps 8(%%eax)"
        :"=a"(result),"+m"(frame):"S"(&frame),"D"(actualCells),[root]"i"(&math::SquareRootRaw),
         [threshold]"m"(NFS_OBJ(earlySharedFloat0p01)),[one]"m"(NFS_OBJ(sharedUnitAndBaseInterface).unity),[gain]"m"(NFS_OBJ(sharedFloat0p7))
        :"ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    return result;
}
}
void AIActionRam::SnapshotSteering(ram::SteeringFrame& frame) {
    using namespace ram;
    void* body=rigidBody;
    const float* const position=TableOf<BodyTable>(body).position(body);
    asm volatile("movl (%%esi),%%ecx\n\tmovl 4(%%esi),%%edx\n\tmovl 8(%%esi),%%eax\n\t"
        "movl %%ecx,(%%edi)\n\tmovl 76(%%ebx),%%ecx\n\tmovl %%eax,8(%%edi)\n\tmovl %%edx,4(%%edi)"
        :"=c"(body),"+m"(frame):"S"(position),"D"(&frame),"b"(this):"eax","edx","memory");
    TableOf<BodyTable>(body).facing(body,&frame.scratch.x);
    body=rigidBody;
    const float* const own=TableOf<BodyTable>(body).velocity(body);
    void* heldVehicle;
    asm volatile("movl (%%esi),%%ecx\n\tmovl 4(%%esi),%%edx\n\tmovl 8(%%esi),%%eax\n\t"
        "movl %%ecx,12(%%edi)\n\tmovl 72(%%ebx),%%ecx\n\tmovl %%edx,16(%%edi)\n\tmovl %%eax,20(%%edi)"
        :"=c"(heldVehicle),"+m"(frame):"S"(own),"D"(&frame),"b"(this):"eax","edx","memory");
    auto* const target=static_cast<TargetRecord*>(TableOf<VehicleTable>(heldVehicle).target(heldVehicle));
    void* const mover=target->mover;
    const float* velocity=::nfs::math::vectorConstants.zeroVector;
    if(mover!=nullptr){body=TableOf<MoverTable>(mover).body(mover);velocity=TableOf<BodyTable>(body).velocity(body);}
    frame.targetVelocity=velocity;
}
float* AIActionRam::UpdateSeek(float* const& output,const float*& point,[[maybe_unused]] const unsigned& unused) {
    ram::SteeringFrame frame;
    SnapshotSteering(frame);
    const void* actual[2]={&output,&point};
    return LeadAndPublishSteering(frame,actual);
}
namespace {
__attribute__((noipa)) float* SteeringArguments(AIActionRam* action,unsigned* cells) {
    return action->UpdateSeek(*reinterpret_cast<float* const*>(cells),*reinterpret_cast<const float**>(cells+1),cells[2]);
}
}
__attribute__((naked)) float* NFS_THISCALL UpdateSeekRam_413ab0(void*,float*,const float*,unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\taddl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $12"::"i"(&SteeringArguments));
}
}
NFS_BIND_CODE(0x00413ab0,nfs::ai::UpdateSeekRam_413ab0);
NFS_DIAGNOSTIC_CODE(0x00413ab0,nfs::ai::UpdateSeekRam_413ab0);

#endif
