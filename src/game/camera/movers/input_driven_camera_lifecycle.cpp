#include "game/memory/pools/fast_memory.h"
#include "game/camera/movers/input_driven_camera_mover.h"
#include "game/camera/original_data/interface_tables.h"
#include "core/hook.h"
#include "game/memory/legacy/memory.h"
#include "game/memory/runtime_memory.h"
#include "game/message/queues/actionqueue.h"
#include "platform/runtime_cleanup.h"
#include "game/camera/original_data/objects.h"
#include "core/original_data/shared/objects.h"
namespace nfs::camera {
void* NFS_THISCALL Construct_470890(void*,unsigned,unsigned);
void NFS_THISCALL Destroy_470a10(void*);
struct InputDrivenCameraMover::Lifetime {
    InputDrivenCameraMover* self;
    unsigned recordIndex;
    const float* const volatile* actualOrigin;
    const float* const volatile* actualExtent;
    void* const volatile* actualHandle;
    volatile int credit;
    void* allocation;
    volatile unsigned* actualRecord;
};
InputDrivenCameraMover* InputDrivenCameraMover::Construct(volatile unsigned& actualRecord,
    const float* const volatile& actualOrigin,
    const float* const volatile& actualExtent, void* const volatile& actualHandle) {
    Lifetime state{this,actualRecord,&actualOrigin,&actualExtent,&actualHandle,-1,nullptr,&actualRecord};
    platform::RunWithRuntimeCleanup(ConstructBody,UnwindLifetime,&state);
    return this;
}
void InputDrivenCameraMover::ConstructBody(void* payload) {
    auto& state=*static_cast<Lifetime*>(payload);
    auto* const self=state.self;
    Construct_470890(self,state.recordIndex,2);
    void* const handle=*state.actualHandle;
    const float* const origin=*state.actualOrigin;
    self->inputHandle=handle;
    self->table=::nfs::camera::interface_tables::kInputDrivenMover.Address();
    // Native zeroes these four words before the two rate halfwords.
    asm volatile("movl $0,%0\n\tmovl $0,%1\n\tmovl $0,%2\n\tmovl $0,%3"
        : "=m"(self->liftInput),"=m"(self->planarInput),
          "=m"(self->axisInput),"=m"(self->quarterInput) : : "memory");
    self->headingRate=0;
    self->elevationRate=0;
    static_cast<volatile unsigned&>(PrimaryCameraSpeedModifier()) = 0;
    static_cast<volatile unsigned&>(SecondaryCameraSpeedModifier()) = 0;
    self->SeedPositions(state,origin);
    // Native state1 owns the raw allocation while ActionQueue constructs.
    state.credit=1;
    self->inputs=state.allocation!=nullptr
        ? message::ActionQueue::Construct(state.allocation,
            static_cast<int>(reinterpret_cast<unsigned>(self->inputHandle)),
            0x98c7a2f5u,reinterpret_cast<const void*>(NFS_AT(rdata_00894DF0,4)),0)
        : nullptr;
    state.credit=-1;
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void InputDrivenCameraMover::SeedPositions(Lifetime& state,const float* heldOrigin) {
    static_assert(offsetof(Lifetime,actualExtent)==0xc);
    static_assert(offsetof(Lifetime,credit)==0x14);
    static_assert(offsetof(Lifetime,actualRecord)==0x1c);
    const float* scratch=heldOrigin;
    void* block;
    // Native4764B2..476528: late actual extent, raw Z, pending tag before
    // extentY FSTP and pending size before credit0/rendererBC publication.
    asm volatile(
        "movl %[origin],%%eax\n\t"
        "flds (%%eax)\n\t"
        "movl 8(%%eax),%%edx\n\t"
        "flds 4(%%eax)\n\t"
        "movl %%edx,%%eax\n\t"
        "fxch %%st(1)\n\t"
        "fstps " NFS_ASM_AT(data_008EE260, +0x0, 0x008ee260) "\n\t"
        "movl %%eax," NFS_ASM_AT(data_008EE268, +0x0, 0x008ee268) "\n\t"
        "movl 0xc(%[state]),%%eax\n\t"
        "movl (%%eax),%%eax\n\t"
        "fstps " NFS_ASM_AT(data_008EE264, +0x0, 0x008ee264) "\n\t"
        "movl 8(%%eax),%%ecx\n\t"
        "flds (%%eax)\n\t"
        "movl 0x1c(%[state]),%[origin]\n\t"
        "movl %%edx,(%[origin])\n\t"
        "flds 4(%%eax)\n\t"
        "movl %%ecx,%%edx\n\t"
        "fxch %%st(1)\n\t"
        "movl %%edx," NFS_ASM_AT(bss_009110E8, +0x0, 0x009110e8) "\n\t"
        "fstps " NFS_ASM_AT(bss_009110E0, +0x0, 0x009110e0) "\n\t"
        "movl %%ecx,(%[origin])\n\t"
        "pushl $0\n\t"
        "fstps " NFS_ASM_AT(bss_009110E4, +0x0, 0x009110e4) "\n\t"
        "movl 0(%[state]),%%eax\n\t"
        "movl 0x1c(%%eax),%%eax\n\t"
        "movl 0xbc(%%eax),%%ecx\n\t"
        "movl 0(%[state]),%%edx\n\t"
        "movl %%ecx,0xa0(%%edx)\n\t"
        "movl " NFS_ASM_AT(data_008F86F4, +0x0, 0x008f86f4) ",%%edx\n\t"
        "pushl $0x28c\n\t"
        "movl $0,0x14(%[state])\n\t"
        "movl %%edx,0xbc(%%eax)\n\t"
        "movl $" NFS_ASM_AT(fastMemoryPool, +0x0, 0x00925b30) ",%%ecx\n\t"
        "call %c[allocate]\n\t"
        "movl 0x1c(%[state]),%%edx\n\t"
        "movl %%eax,(%%edx)"
        : "=&a"(block),[origin] "+&r"(scratch)
        : [state] "r"(&state),
          [allocate] "i"(&memory::FastMemAlloc)
        : "ecx","edx","cc","memory","st","st(1)",
          "st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    state.allocation=block;
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void InputDrivenCameraMover::ReleaseAllocation(void* payload) {
    auto& state=*static_cast<Lifetime*>(payload);
    // Native86A3B8 pushes size before rereading the original first formal.
    state.credit=0;
    asm volatile("pushl $0x28c\n\t"
                 "movl (%[actual]),%%eax\n\t"
                 "pushl %%eax\n\t"
                 "call %c[release]\n\t"
                 "addl $8,%%esp"
        : : [actual] "r"(state.actualRecord),[release] "i"(&memory::FastMem::ReleaseBlock)
        : "eax","ecx","edx","cc","memory","st","st(1)",
          "st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
}
void InputDrivenCameraMover::UnwindLifetime(void* payload) {
    auto& state=*static_cast<Lifetime*>(payload);
    if(state.credit==1)
        platform::RunWithRuntimeCleanup(ReleaseAllocation,UnwindLifetime,&state);
    if(state.credit==0) {
        state.credit=-1;
        Destroy_470a10(state.self);
    }
}
void InputDrivenCameraMover::Destroy() {
    Lifetime state{this,0,nullptr,nullptr,nullptr,-1,nullptr,nullptr};
    platform::RunWithRuntimeCleanup(DestroyBody,UnwindLifetime,&state);
}
void InputDrivenCameraMover::DestroyBody(void* payload) {
    auto& state=*static_cast<Lifetime*>(payload);
    auto* const self=state.self;
    self->table=::nfs::camera::interface_tables::kInputDrivenMover.Address();
    message::ActionQueue* const first=self->inputs;
    state.credit=0;
    if(first!=nullptr) {
        // Native restores through x87; the saved word is not a raw copy here.
        asm volatile("flds 0xa0(%0)\n\tmovl 0x1c(%0),%%eax\n\tfstps 0xbc(%%eax)"
            : : "r"(self) : "eax","memory","st");
        message::ActionQueue* const held=self->inputs;
        if(held!=nullptr) {
            held->Destroy();
            memory::FastMemFree(reinterpret_cast<memory::FastMem*>(NFS_AT(fastMemoryPool)),
                held,0x28c,nullptr);
        }
        self->inputs=nullptr;
    }
    state.credit=-1;
    Destroy_470a10(self);
}
InputDrivenCameraMover* InputDrivenCameraMover::DeleteArgument(
    InputDrivenCameraMover* self,const volatile unsigned& actualFlags) {
    self->Destroy();
    if((actualFlags&1)!=0) memory::runtime::Release(self);
    return self;
}
void* __attribute__((noipa,optimize("no-optimize-sibling-calls"))) NFS_THISCALL
ConstructInputDrivenCameraMover(void* self,unsigned recordIndex,const float* origin,
    const float* extent,void* handle) {
    return static_cast<InputDrivenCameraMover*>(self)->Construct(recordIndex,origin,extent,handle);
}
void NFS_THISCALL DestroyInputDrivenCameraMover(void* self) {
    static_cast<InputDrivenCameraMover*>(self)->Destroy();
}
void* __attribute__((noipa,optimize("no-optimize-sibling-calls"))) NFS_THISCALL
DeleteInputDrivenCameraMover(void* self,unsigned flags) {
    return InputDrivenCameraMover::DeleteArgument(static_cast<InputDrivenCameraMover*>(self),flags);
}
}  // namespace nfs::camera
NFS_BIND_CODE(0x00476440,nfs::camera::ConstructInputDrivenCameraMover);
NFS_DIAGNOSTIC_CODE(0x00476440,nfs::camera::ConstructInputDrivenCameraMover);
NFS_BIND_CODE(0x00476590,nfs::camera::DestroyInputDrivenCameraMover);
NFS_DIAGNOSTIC_CODE(0x00476590,nfs::camera::DestroyInputDrivenCameraMover);
NFS_BIND_CODE(0x0047aec0,nfs::camera::DeleteInputDrivenCameraMover);
NFS_DIAGNOSTIC_CODE(0x0047aec0,nfs::camera::DeleteInputDrivenCameraMover);
