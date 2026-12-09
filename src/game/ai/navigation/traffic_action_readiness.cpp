#include "game/world/roads/wroadnav.h"
#include "game/ai/navigation/aiactiontraffic.h"
#include "game/ai/navigation/traffic_action_interfaces.h"
#include "game/ai/navigation/traffic_lifecycle_interfaces.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"

namespace nfs::sweep13 {
void* NFS_THISCALL Constructor_77b9e0(void*);
void NFS_THISCALL Destructor_76e220(void*);
}
namespace nfs::ai {
namespace {
// The second vehicle and both vptrs are fresh. Only AL is transformed;
// the road predicate's physical upper EAX is part of the original reply.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
unsigned QueryExistingRoad(AIActionTraffic* action) {
    volatile unsigned anchor=0; asm volatile(""::"m"(anchor):"memory");
    unsigned reply;
    asm volatile("movl 0x40(%%esi),%%ecx\n\tmovl (%%ecx),%%edx\n\tcall *0xa0(%%edx)\n\t"
        "movl (%%eax),%%edx\n\tmovl %%eax,%%ecx\n\tcall *0x28(%%edx)\n\t"
        "negb %%al\n\tsbbb %%al,%%al\n\tincb %%al"
        : "=a"(reply) : "S"(action)
        : "ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    return reply;
}
// 4069C8: the heading pointer is already pending when credit0 is acquired.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void ReadHeading(traffic::RoadEligibility& state) {
    volatile unsigned anchor=0; asm volatile(""::"m"(anchor):"memory");
    asm volatile("movl 0x2f8(%%esi),%%eax\n\tmovl 0x5c(%%eax),%%ecx\n\tmovl (%%ecx),%%eax\n\t"
        "pushl %%esi\n\tmovl $0,0x2f4(%%esi)\n\tcall *0x34(%%eax)"
        : : "S"(&state)
        : "eax","ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
}
// Scale/mode precede the two navigator publications. Heading remains pending
// across position(), and the full four-word packet is consumed by Init RET16.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
unsigned ProbeCurrentRoad(traffic::RoadEligibility& state) {
    volatile unsigned anchor=0; asm volatile(""::"m"(anchor):"memory");
    unsigned reply;
    asm volatile("movl 0x2f8(%%esi),%%eax\n\tmovl 0x5c(%%eax),%%ecx\n\t"
        "pushl $0x3f800000\n\tpushl $1\n\tmovl %%esi,%%eax\n\t"
        "movl $1,0x84(%%esi)\n\tmovl $1,0x8c(%%esi)\n\tmovl (%%ecx),%%edx\n\t"
        "pushl %%eax\n\tcall *0x20(%%edx)\n\tpushl %%eax\n\tleal 12(%%esi),%%ecx\n\tcall %P[initialize]\n\t"
        "movb 0x5c(%%esi),%%al\n\ttestb %%al,%%al\n\t"
        "leal 12(%%esi),%%ecx\n\tmovl $-1,0x2f4(%%esi)\n\t"
        "jz 1f\n\tcall %P[destroy]\n\tmovb $1,%%al\n\tjmp 2f\n\t"
        "1: call %P[destroy]\n\txorb %%al,%%al\n\t2:"
        : "=a"(reply) : "S"(&state), [initialize]"i"(&::nfs::world::WRoadNav::InitializeAtPoint), [destroy]"i"(&sweep13::Destructor_76e220)
        : "ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    return reply;
}
void UnwindRoadProbe(void* payload) {
    auto& state=*static_cast<traffic::RoadEligibility*>(payload);
    if(state.credit==0) {state.credit=-1; sweep13::Destructor_76e220(&state.road);}
}
void EvaluateRoadProbe(void* payload) {
    auto& state=*static_cast<traffic::RoadEligibility*>(payload);
    sweep13::Constructor_77b9e0(&state.road);
    ReadHeading(state);
    state.reply=ProbeCurrentRoad(state);
}
}
unsigned AIActionTraffic::CanBeAttempted() {
    void* const currentNavigator=navigator;
    if(currentNavigator==nullptr) return 0;
    void* const currentVehicle=vehicle;
    if(currentVehicle==nullptr) return reinterpret_cast<unsigned>(currentNavigator)&0xffffff00u;
    if(actor==nullptr) return 0;
    if(controller==nullptr) return 0;
    if(traffic::TableOf<traffic::VehicleTable>(currentVehicle).road(currentVehicle)!=nullptr)
        return QueryExistingRoad(this);
    // Scratch is deliberately uninitialized, as in the native frame.
    traffic::RoadEligibility state;
    state.credit=-1;state.action=this;
    platform::RunWithRuntimeCleanup(EvaluateRoadProbe,UnwindRoadProbe,&state);
    return state.reply;
}
unsigned NFS_THISCALL AttemptTraffic_406930(void* self,unsigned) {
    return static_cast<AIActionTraffic*>(self)->CanBeAttempted();
}
}
NFS_BIND_CODE(0x00406930,nfs::ai::AttemptTraffic_406930);
NFS_DIAGNOSTIC_CODE(0x00406930,nfs::ai::AttemptTraffic_406930);
