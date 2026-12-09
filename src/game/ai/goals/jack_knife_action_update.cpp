#include "game/message/events/vector_event.h"
#include "game/ai/goals/aiactionjackknife.h"
#include "game/ai/goals/jack_knife_action_interfaces.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"
namespace nfs::memory {void* BumpAllocate(unsigned);}
namespace nfs::ai {
using namespace jackknife;
struct AIActionJackKnife::UpdateState {
    AIActionJackKnife* self;
    volatile unsigned* actualStep;
    unsigned point[4]; // The fourth native scratch word is intentionally unwritten.
    volatile int credit;
    unsigned reply;
};
unsigned AIActionJackKnife::Update(volatile unsigned& step) {
    UpdateState state;state.self=this;state.actualStep=&step;state.credit=-1;
    platform::RunWithRuntimeCleanup(UpdateBody,UnwindUpdate,&state);
    return state.reply;
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void AIActionJackKnife::UnwindUpdate(void* payload) {
    auto& s=*static_cast<UpdateState*>(payload);
    if(s.credit==0){
        s.credit=-1;
        // Native867820 keeps size pending before reloading the actual cell.
        asm volatile("pushl $0x44\n\tmovl (%%esi),%%eax\n\tpushl %%eax\n\t"
            "call " NFS_ASM_CODE(6452256) "\n\taddl $8,%%esp"
            ::"S"(s.actualStep)
            :"eax","ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    }
}
void AIActionJackKnife::UpdateBody(void* payload) {
    auto& s=*static_cast<UpdateState*>(payload);auto* self=s.self;
    void* current=self->controls;
    s.reply=TableOf<ControlsTable>(current).throttle(current,0x3f800000);
    current=self->controls;
    s.reply=TableOf<ControlsTable>(current).brake(current,0);
    if(self->AdvanceTimer(s)){
        current=self->controls;s.reply=TableOf<ControlsTable>(current).steering(current,0);return;
    }
    self->EmitFirstEvent(s);
    s.reply=self->ApplyRecoveryControls();
    s.reply=self->LimitTarget(s,s.reply);
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
bool AIActionJackKnife::AdvanceTimer(UpdateState& s) {
    unsigned reply=s.reply;bool active;
    asm volatile("flds 0x5c(%%esi)\n\tfsubs (%%edi)\n\t"
        "fcoms " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\tfnstsw %%ax\n\ttestb $0x41,%%ah\n\tje 1f\n\t"
        "fstp %%st(0)\n\tflds " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"
        "1: fsts 0x5c(%%esi)\n\tfcomps " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\tfnstsw %%ax\n\ttestb $0x41,%%ah"
        :"+a"(reply),"=@ccz"(active):"S"(this),"D"(s.actualStep)
        :"cc","memory","st","st(1)");
    s.reply=reply;return active;
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void* AIActionJackKnife::CaptureEventPoint(UpdateState& s) {
    static_assert(offsetof(UpdateState,point)==8);
    static_assert(offsetof(UpdateState,credit)==24);
    void* allocation;
    // Fresh actor/table reads precede each raw point publication. The size
    // word is pending before Z, and the original step cell becomes allocation.
    asm volatile("movl 0x48(%%esi),%%ecx\n\tmovb $1,0x61(%%esi)\n\tmovl (%%ecx),%%edx\n\tcall *12(%%edx)\n\t"
        "movl 0x48(%%esi),%%ecx\n\tmovl (%%eax),%%eax\n\tmovl (%%ecx),%%edx\n\tmovl %%eax,8(%%ebx)\n\tcall *12(%%edx)\n\t"
        "movl 0x48(%%esi),%%ecx\n\tmovl 4(%%eax),%%eax\n\tmovl (%%ecx),%%edx\n\tmovl %%eax,12(%%ebx)\n\tcall *12(%%edx)\n\t"
        "movl 8(%%eax),%%eax\n\tpushl $0x44\n\tmovl %%eax,16(%%ebx)\n\tcall %P[allocate]\n\taddl $4,%%esp\n\t"
        "movl 4(%%ebx),%%edx\n\tmovl %%eax,(%%edx)\n\ttestl %%eax,%%eax\n\tmovl $0,24(%%ebx)"
        :"=a"(allocation):"S"(this),"b"(&s),[allocate]"i"(&memory::BumpAllocate)
        :"ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    return allocation;
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void AIActionJackKnife::BuildEventPacket(UpdateState& s,void* allocation) {
    // Fifteen physical words are built in the native order. In particular,
    // the untouched fourth point word is copied as a raw assembly load.
    asm volatile("movl " NFS_ASM_AT(nfs_math_vector_constants, +0x0c, 0x008a2fc0) ",%%ecx\n\tmovl " NFS_ASM_AT(nfs_math_vector_constants, +0x10, 0x008a2fc4) ",%%edx\n\t"
        "movl " NFS_ASM_AT(nfs_math_vector_constants, +0x14, 0x008a2fc8) ",%%edi\n\tmovl " NFS_ASM_AT(nfs_math_vector_constants, +0x18, 0x008a2fcc) ",%%ebx\n\t"
        "pushl $0x5202c045\n\tpushl $0\n\tpushl $0\n\tsubl $16,%%esp\n\t"
        "movl %%ecx,(%%esp)\n\tmovl %%edx,4(%%esp)\n\tmovl %%edi,8(%%esp)\n\tmovl %%ebx,12(%%esp)\n\t"
        "subl $16,%%esp\n\tmovl %%ecx,(%%esp)\n\tmovl %%edx,4(%%esp)\n\tmovl 8(%%esi),%%edx\n\t"
        "movl %%edi,8(%%esp)\n\tsubl $16,%%esp\n\tmovl %%ebx,28(%%esp)\n\tmovl %%esp,%%ecx\n\t"
        "movl %%edx,(%%ecx)\n\tmovl 12(%%esi),%%edx\n\tmovl %%edx,4(%%ecx)\n\t"
        "movl 16(%%esi),%%edx\n\tmovl %%edx,8(%%ecx)\n\tmovl 20(%%esi),%%edx\n\tmovl %%edx,12(%%ecx)\n\t"
        "movl %%eax,%%ecx\n\tcall %P[construct]"
        :"+a"(allocation):"S"(&s),[construct]"i"(&message::VectorEvent::ConstructStorage)
        :"ecx","edx","ebx","edi","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
}
void AIActionJackKnife::EmitFirstEvent(UpdateState& s) {
    if(eventSent!=0)return;
    void* const allocation=CaptureEventPoint(s);
    if(allocation!=nullptr)BuildEventPacket(s,allocation);
    s.credit=-1;
}
unsigned AIActionJackKnife::ApplyRecoveryControls() {
    void* current=controls;
    TableOf<ControlsTable>(current).handbrake(current,0x3f800000);
    current=controls;return TableOf<ControlsTable>(current).steering(current,0xbf800000);
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
unsigned AIActionJackKnife::LimitTarget(UpdateState& s,unsigned reply) {
    void* current=target;
    if(current==nullptr)return reply;
    void* const held=TableOf<TargetTable>(current).owner(current);
    current=target;reply=TableOf<TargetTable>(current).active(current);
    if(static_cast<unsigned char>(reply)==0||held==nullptr)return reply;
    bool below;
    asm volatile("flds " NFS_ASM_AT(data_008EB1FC, +0x0, 0x008eb1fc) "\n\tmovl 0x48(%%esi),%%ecx\n\t"
        "fmuls " NFS_ASM_AT(rdata_00890D54, +0x0, 0x00890d54) "\n\tmovl (%%ecx),%%eax\n\tfstps (%%edi)\n\t"
        "call *0x90(%%eax)\n\tfcomps (%%edi)\n\tfnstsw %%ax\n\ttestb $5,%%ah"
        :"=a"(reply),"=@ccnp"(below):"S"(this),"D"(s.actualStep)
        :"ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    if(below){current=target;reply=TableOf<TargetTable>(current).clear(current,0);}
    return reply;
}
namespace {__attribute__((noipa)) unsigned UpdateArgument(AIActionJackKnife* s,volatile unsigned* step){return s->Update(*step);}}
__attribute__((naked)) unsigned NFS_THISCALL UpdateJackKnife_4071c0(void*,unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\taddl $8,%%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\tret $4"::"i"(&UpdateArgument));
}
}
NFS_BIND_CODE(0x004071c0,nfs::ai::UpdateJackKnife_4071c0);
NFS_DIAGNOSTIC_CODE(0x004071c0,nfs::ai::UpdateJackKnife_4071c0);
