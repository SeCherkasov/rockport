#include "core/original_data/shared/view_state_publication_gate.h"
#include "game/camera/movers/roadside_camera_mover.h"
#include "core/hook.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "game/camera/original_data/objects.h"
#include "game/time/original_data/objects.h"
#include "core/original_data/shared/objects.h"
namespace nfs::camera {
void* NFS_THISCALL Construct_470890(void*,unsigned,unsigned);
void NFS_THISCALL Destroy_470a10(void*);
namespace {
volatile unsigned& Raw(void* object,unsigned offset) {
    return *reinterpret_cast<volatile unsigned*>(static_cast<unsigned char*>(object)+offset);
}
unsigned GlobalWord(unsigned address) {
    return *reinterpret_cast<const volatile unsigned*>(address);
}
}
struct RoadsideCameraMover::Construction {
    RoadsideCameraMover* self;
    unsigned record;
    void* const volatile* actualTarget;
    const volatile unsigned char* actualFlags;
    volatile int baseCredit;
};
RoadsideCameraMover* RoadsideCameraMover::Construct(unsigned record,
    void* const volatile& actualTarget,const volatile unsigned char& actualFlags) {
    Construction state{this,record,&actualTarget,&actualFlags,-1};
    platform::RunWithRuntimeCleanup(ConstructBody,UnwindConstruction,&state);
    return this;
}
void RoadsideCameraMover::ConstructBody(void* payload) {
    auto& state=*static_cast<Construction*>(payload);
    RoadsideCameraMover* const self=state.self;
    Construct_470890(self,state.record,6);
    void* const heldTarget=*state.actualTarget;
    const unsigned char heldFlags=*state.actualFlags;
    self->target=heldTarget;
    self->table=NFS_AT(rdata_00894CC8,0x48);
    Raw(self,0xa4)=0;
    Raw(self,0xa8)=0;
    Raw(self,0xac)=0;
    Raw(self,0xb0)=0;
    Raw(self,0xc4)=0;
    Raw(self,0xc8)=0x3f800000;
    self->turnCount=0;
    self->placementCount=1;
    Raw(self,0xb4)=0;
    Raw(self,0xb8)=0;
    Raw(self,0xbc)=0;
    Raw(self,0xc0)=0;
    // Native47AAB1 arms the completed base before flags/profile publication.
    state.baseCredit=0;
    self->flags=heldFlags;
    self->profile=0;
    self->PlaceEye();
    state.baseCredit=-1;
}
void RoadsideCameraMover::UnwindConstruction(void* payload) {
    auto& state=*static_cast<Construction*>(payload);
    if(state.baseCredit==0) {
        state.baseCredit=-1;
        Destroy_470a10(state.self);
    }
}
void RoadsideCameraMover::Destroy() {
    void* const first=renderer;
    table=NFS_AT(rdata_00894CC8,0x48);
    Raw(first,0xcc)=0x3f800000;
    if(GlobalWord(NFS_AT(viewStatePublicationGate))==0) {
        void* const rig=renderer;
        Raw(rig,0xb4)=0;
        if(GlobalWord(NFS_AT(viewStatePublicationGate))==0) {
            void* const freshRig=renderer;
            Raw(freshRig,0xb8)=0;
        }
    }
    void* const heldRig=renderer;
    *reinterpret_cast<volatile unsigned char*>(static_cast<unsigned char*>(heldRig)+0x2a0)=1;
    Raw(heldRig,0x2ac)=GlobalWord(NFS_AT(realTimeTicks));
    Destroy_470a10(this);
}
RoadsideCameraMover* RoadsideCameraMover::DeleteArgument(RoadsideCameraMover* self,
    const volatile unsigned& actualFlags) {
    self->Destroy();
    if((actualFlags&1)!=0) memory::runtime::Release(self);
    return self;
}
void* RoadsideCameraMover::Target() const {return target;}
void* __attribute__((noipa,optimize("no-optimize-sibling-calls"))) NFS_THISCALL
ConstructRoadsideCameraMover(void* self,unsigned record,void* target,unsigned flags) {
    void* const volatile* targetCell;
    const volatile unsigned* flagsCell;
    asm volatile("leal %1,%0":"=r"(targetCell):"m"(target):"memory");
    asm volatile("leal %1,%0":"=r"(flagsCell):"m"(flags):"memory");
    return static_cast<RoadsideCameraMover*>(self)->Construct(record,*targetCell,
        *reinterpret_cast<const volatile unsigned char*>(flagsCell));
}
void NFS_THISCALL DestroyRoadsideCameraMover(void* self) {static_cast<RoadsideCameraMover*>(self)->Destroy();}
void* __attribute__((noipa)) NFS_THISCALL DeleteRoadsideCameraMover(void* self,unsigned flags) {
    const volatile unsigned* actual;
    asm volatile("leal %1,%0":"=r"(actual):"m"(flags):"memory");
    return RoadsideCameraMover::DeleteArgument(static_cast<RoadsideCameraMover*>(self),*actual);
}
void* NFS_THISCALL RoadsideCameraTarget(const void* self) {return static_cast<const RoadsideCameraMover*>(self)->Target();}
}
NFS_BIND_CODE(0x0047aa20,nfs::camera::ConstructRoadsideCameraMover);
NFS_DIAGNOSTIC_CODE(0x0047aa20,nfs::camera::ConstructRoadsideCameraMover);
NFS_BIND_CODE(0x00474440,nfs::camera::DestroyRoadsideCameraMover);
NFS_DIAGNOSTIC_CODE(0x00474440,nfs::camera::DestroyRoadsideCameraMover);
NFS_BIND_CODE(0x0047aae0,nfs::camera::DeleteRoadsideCameraMover);
NFS_DIAGNOSTIC_CODE(0x0047aae0,nfs::camera::DeleteRoadsideCameraMover);
NFS_BIND_CODE(0x004744a0,nfs::camera::RoadsideCameraTarget);
NFS_DIAGNOSTIC_CODE(0x004744a0,nfs::camera::RoadsideCameraTarget);
