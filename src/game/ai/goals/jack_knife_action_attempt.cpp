#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/ai/goals/aiactionjackknife.h"
#include "game/ai/goals/jack_knife_action_interfaces.h"
#include "game/ai/steering/flock_steering.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"
namespace nfs::math {
float CirclesMeetOnGround_41a2c0(const float*,const float*,float,const float*,const float*,float);
}
namespace nfs::ai {
unsigned Handle_425200(unsigned);
using namespace jackknife;
namespace {
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void* ReadPlayerBody() {
    void* result;
    // The lookup word remains pending through the first returned table load.
    asm volatile("pushl $1\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[handle]\n\t"
        "movl (%%eax),%%edx\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "movl %%eax,%%ecx\n\tcall *4(%%edx)\n\tmovl (%%eax),%%edx\n\tmovl %%eax,%%ecx\n\tcall *0x54(%%edx)"
        :"=a"(result):[handle]"i"(&Handle_425200)
        :"ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    return result;
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
unsigned ReadAttemptSpeed(AIActionJackKnife* self,float* limit,unsigned reply) {
    asm volatile("flds " NFS_ASM_AT(data_008EB1FC, +0x0, 0x008eb1fc) "\n\tmovl 0x48(%%esi),%%ecx\n\t"
        "fmuls " NFS_ASM_AT(sharedMetresPerSecondPerMilePerHour, +0x0, 0x00890958) "\n\tmovl (%%ecx),%%edx\n\tfstps (%%edi)\n\t"
        "call *0x90(%%edx)\n\tfcomps (%%edi)\n\tfnstsw %%ax"
        :"+a"(reply):"S"(self),"D"(limit)
        :"ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    return reply;
}
}
struct AIActionJackKnife::AttemptState {
    unsigned unk00[4];
    const unsigned* playerVelocity;
    const unsigned* selfVelocity;
    const unsigned* selfPlace;
    float facing[3];
    void* playerBody;
    void* selfBody;
    const unsigned* playerPlace;
    unsigned accepted;
    float limit;
};
void AIActionJackKnife::CaptureBodies(AttemptState& s) {
    void* const player=ReadPlayerBody();
    void* const current=actor;
    void* const own=TableOf<ActorTable>(current).owner(current);
    void* const body=TableOf<OwnerTable>(own).body(own);
    s.playerBody=player;s.selfBody=body;
}
void AIActionJackKnife::CaptureMotion(AttemptState& s) {
    void* const player=s.playerBody;void* const own=s.selfBody;
    s.playerPlace=TableOf<BodyTable>(player).place(player);
    s.selfPlace=TableOf<BodyTable>(own).place(own);
    TableOf<BodyTable>(own).facing(own,s.facing);
    s.playerVelocity=TableOf<BodyTable>(player).velocity(player);
    s.selfVelocity=TableOf<BodyTable>(own).velocity(own);
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
unsigned AIActionJackKnife::CompareApproach(AttemptState& s) {
    static_assert(offsetof(AttemptState,playerVelocity)==0x10);
    static_assert(offsetof(AttemptState,selfVelocity)==0x14);
    static_assert(offsetof(AttemptState,selfPlace)==0x18);
    static_assert(offsetof(AttemptState,facing)==0x1c);
    static_assert(offsetof(AttemptState,playerPlace)==0x30);
    static_assert(offsetof(AttemptState,accepted)==0x34);
    unsigned reply=reinterpret_cast<unsigned>(s.selfVelocity);
    // Both radius FSTPs occur into already pending physical words. The first
    // triple spans the second callback; all six span FCOM before ADD24.
    asm volatile("movl $0,0x34(%%ebx)\n\tmovl (%%edi),%%edx\n\tmovl %%edi,%%ecx\n\tcall *0x14(%%edx)\n\t"
        "movl 0x10(%%ebx),%%eax\n\tmovl (%%esi),%%edx\n\tpushl %%ecx\n\tfstps (%%esp)\n\tpushl %%eax\n\tpushl 0x30(%%ebx)\n\t"
        "movl %%esi,%%ecx\n\tcall *0x14(%%edx)\n\tmovl 0x14(%%ebx),%%eax\n\tmovl 0x18(%%ebx),%%edx\n\t"
        "pushl %%ecx\n\tfstps (%%esp)\n\tpushl %%eax\n\tpushl %%edx\n\tcall %P[meet]\n\t"
        "fcoms " NFS_ASM_AT(rdata_0089163C, +0x0, 0x0089163c) "\n\taddl $24,%%esp\n\tfnstsw %%ax\n\ttestb $0x41,%%ah\n\tje 1f\n\t"
        "fcomps " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\tfnstsw %%ax\n\ttestb $0x41,%%ah\n\tjnp 2f\n\t"
        "pushl 0x30(%%ebx)\n\tleal 0x1c(%%ebx),%%ecx\n\tpushl %%ecx\n\tpushl 0x18(%%ebx)\n\tcall %P[turn]\n\t"
        "fcomps " NFS_ASM_AT(rdata_00891638, +0x0, 0x00891638) "\n\taddl $12,%%esp\n\tfnstsw %%ax\n\ttestb $0x41,%%ah\n\tje 2f\n\t"
        "movl $1,0x34(%%ebx)\n\tjmp 2f\n\t1: fstp %%st(0)\n\t2:"
        :"+a"(reply):"b"(&s),"S"(s.selfBody),"D"(s.playerBody),
          [meet]"i"(&math::CirclesMeetOnGround_41a2c0),[turn]"i"(&FlockSteering::TurnsToward)
        :"ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    return reply;
}
unsigned AIActionJackKnife::CanBeAttempted() {
    unsigned reply=reinterpret_cast<unsigned>(controls);
    if(reply==0)return 0;
    void* const current=actor;reply=reinterpret_cast<unsigned>(current);
    if(current==nullptr)return 0;
    void* const other=target;
    if(other==nullptr)return LowFalse(reply);
    void* const held=TableOf<TargetTable>(other).owner(other);
    reply=reinterpret_cast<unsigned>(held);
    if(held==nullptr)return 0;
    const unsigned char pending=pendingMessage;
    if(pending!=0){pendingMessage=0;return (reply&0xffffff00u)|1;}
    AttemptState state;
    reply=ReadAttemptSpeed(this,&state.limit,LowFalse(reply));
    const unsigned masked=(reply>>8)&5;
    if(masked==1||masked==4)return LowFalse(reply);
    CaptureBodies(state);CaptureMotion(state);
    reply=CompareApproach(state);
    if(state.accepted!=0){
        asm volatile("movl $0x3f000000,%0":"=m"(elapsed)::"memory");
        return (reply&0xffffff00u)|1;
    }
    return LowFalse(reply);
}
unsigned NFS_THISCALL AttemptJackKnife_428300(void* s,unsigned){return static_cast<AIActionJackKnife*>(s)->CanBeAttempted();}
}
NFS_BIND_CODE(0x00428300,nfs::ai::AttemptJackKnife_428300);
NFS_DIAGNOSTIC_CODE(0x00428300,nfs::ai::AttemptJackKnife_428300);
