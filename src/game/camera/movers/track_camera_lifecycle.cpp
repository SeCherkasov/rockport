#include "core/original_data/shared/view_state_publication_gate.h"
#include "game/camera/movers/track_camera_mover.h"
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
volatile unsigned& Raw(void* p,unsigned offset) { return *reinterpret_cast<volatile unsigned*>(static_cast<unsigned char*>(p)+offset); }
unsigned Word(unsigned address) { return *reinterpret_cast<const volatile unsigned*>(address); }
}
struct TrackCameraMover::Construction {
    TrackCameraMover* self;
    unsigned recordIndex;
    void* const volatile* actualTarget;
    const volatile unsigned char* actualPublishRoll;
    volatile int baseCredit;
};
TrackCameraMover* TrackCameraMover::Construct(unsigned recordIndex,
    void* const volatile& actualTarget,const volatile unsigned char& actualPublishRoll) {
    Construction state{this,recordIndex,&actualTarget,&actualPublishRoll,-1};
    platform::RunWithRuntimeCleanup(ConstructBody,UnwindConstruction,&state);
    return this;
}
void TrackCameraMover::ConstructBody(void* payload) {
    auto& state=*static_cast<Construction*>(payload);
    Construct_470890(state.self,state.recordIndex,7);
    state.self->InitializeRanges(state);
    state.self->StartTrack();
    state.baseCredit=-1;
}
void TrackCameraMover::UnwindConstruction(void* payload) {
    auto& state=*static_cast<Construction*>(payload);
    if(state.baseCredit==0) { state.baseCredit=-1; Destroy_470a10(state.self); }
}
void TrackCameraMover::InitializeRanges(Construction& state) {
    table = NFS_AT(rdata_00894D60);
    lens.ranges[3] = 0xbf800000u;
    lens.ranges[6] = 0xc0c00000u;

    lens.samples = nullptr;
    lens.ranges[4] = 0u;
    lens.ranges[8] = 0u;
    lens.ranges[9] = 0u;
    lens.ranges[12] = 0u;
    lens.ranges[13] = 0u;
    lens.ranges[14] = 0u;

    lens.ranges[2] = 0x40400000u;
    lens.ranges[5] = 0x40400000u;
    lens.ranges[7] = 0x40400000u;
    lens.ranges[10] = 0x40400000u;

    lens.ranges[0] = 0x3f800000u;
    lens.ranges[15] = 0x3f800000u;

    lens.ranges[1] = 0xc0400000u;
    lens.ranges[11] = 0xc0400000u;

    lens.phase = 0u;
    eye.ranges[2] = 0x40400000u;
    eye.ranges[5] = 0x40400000u;
    eye.ranges[7] = 0x40400000u;
    eye.ranges[10] = 0x40400000u;
    eye.samples = nullptr;
    eye.ranges[0] = 0x3f800000u;
    eye.ranges[1] = 0xc0400000u;
    eye.ranges[3] = 0xbf800000u;
    eye.ranges[4] = 0u;
    eye.ranges[6] = 0xc0c00000u;
    eye.ranges[8] = 0u;
    eye.ranges[9] = 0u;
    eye.ranges[11] = 0xc0400000u;
    eye.ranges[12] = 0u;
    eye.ranges[13] = 0u;
    eye.ranges[14] = 0u;
    eye.ranges[15] = 0x3f800000u;

    eye.phase = 0u;
    aim.ranges[2] = 0x40400000u;
    aim.ranges[5] = 0x40400000u;
    aim.ranges[7] = 0x40400000u;
    aim.ranges[10] = 0x40400000u;
    void* const heldTarget = *state.actualTarget;
    aim.samples = nullptr;
    aim.ranges[0] = 0x3f800000u;
    aim.ranges[1] = 0xc0400000u;
    aim.ranges[3] = 0xbf800000u;
    aim.ranges[4] = 0u;
    aim.ranges[6] = 0xc0c00000u;
    aim.ranges[8] = 0u;
    aim.ranges[9] = 0u;
    aim.ranges[11] = 0xc0400000u;
    aim.ranges[12] = 0u;
    aim.ranges[13] = 0u;
    aim.ranges[14] = 0u;
    aim.ranges[15] = 0x3f800000u;

    target = heldTarget;
    aim.phase = 0u;
    // Native47ACAC arms only after phase250, before roll initialization.
    state.baseCredit = 0;
    roll = 0u;
    unk_25c = 0u;
    rollTarget = 0u;
    rollVelocity = 0u;
    unk_268[4] = 0u;
    trackRate = 0x3f800000u;
    rollMode = 0u;
    trackMode = 1u;
    unk_268[0] = 0u;
    const unsigned char heldPublishRoll = *state.actualPublishRoll;
    unk_268[1] = 0u;
    unk_268[2] = 0u;
    unk_268[3] = 0u;
    enabled = 1u;
    publishRoll = heldPublishRoll;

}
void TrackCameraMover::Destroy() {
    table=NFS_AT(rdata_00894D60);
    *reinterpret_cast<volatile unsigned char*>(NFS_AT(bss_00911092))=0;
    Raw(renderer,0xcc)=0x3f800000;
    if(Word(NFS_AT(viewStatePublicationGate))==0) {
        Raw(renderer,0xb4)=0;
        if(Word(NFS_AT(viewStatePublicationGate))==0) Raw(renderer,0xb8)=0;
    }
    void* const held=renderer;
    *reinterpret_cast<volatile unsigned char*>(static_cast<unsigned char*>(held)+0x2a0)=1;
    Raw(held,0x2ac)=Word(NFS_AT(realTimeTicks));
    Destroy_470a10(this);
}
TrackCameraMover* TrackCameraMover::DeleteArgument(TrackCameraMover* self,const volatile unsigned& actualFlags) {
    self->Destroy();
    if((*reinterpret_cast<const volatile unsigned char*>(&actualFlags)&1)!=0) memory::runtime::Release(self);
    return self;
}
void* NFS_THISCALL ConstructTrackCameraMover(void* self,unsigned recordIndex,void* target,unsigned publishRoll) {
    void* const volatile* targetCell;
    const volatile unsigned* flagCell;
    asm volatile("leal %1,%0" : "=r"(targetCell) : "m"(target) : "memory");
    asm volatile("leal %1,%0" : "=r"(flagCell) : "m"(publishRoll) : "memory");
    return static_cast<TrackCameraMover*>(self)->Construct(recordIndex,*targetCell,
        *reinterpret_cast<const volatile unsigned char*>(flagCell));
}
void NFS_THISCALL DestroyTrackCameraMover(void* self) { static_cast<TrackCameraMover*>(self)->Destroy(); }
void* __attribute__((noipa)) NFS_THISCALL DeleteTrackCameraMover(void* self,unsigned flags) {
    const volatile unsigned* actual;
    asm volatile("leal %1,%0" : "=r"(actual) : "m"(flags) : "memory");
    return TrackCameraMover::DeleteArgument(static_cast<TrackCameraMover*>(self),*actual);
}
unsigned NFS_THISCALL TrackCameraTarget(void* self) { return static_cast<TrackCameraMover*>(self)->TargetWord(); }
unsigned char NFS_THISCALL TrackCameraEnabled(void* self) { return static_cast<TrackCameraMover*>(self)->Enabled(); }
}
NFS_BIND_CODE(0x0047ab00,nfs::camera::ConstructTrackCameraMover);
NFS_DIAGNOSTIC_CODE(0x0047ab00,nfs::camera::ConstructTrackCameraMover);
NFS_BIND_CODE(0x004750f0,nfs::camera::DestroyTrackCameraMover);
NFS_DIAGNOSTIC_CODE(0x004750f0,nfs::camera::DestroyTrackCameraMover);
NFS_BIND_CODE(0x0047ad30,nfs::camera::DeleteTrackCameraMover);
NFS_DIAGNOSTIC_CODE(0x0047ad30,nfs::camera::DeleteTrackCameraMover);
NFS_BIND_CODE(0x00475150,nfs::camera::TrackCameraTarget);
NFS_DIAGNOSTIC_CODE(0x00475150,nfs::camera::TrackCameraTarget);
NFS_BIND_CODE(0x00475160,nfs::camera::TrackCameraEnabled);
NFS_DIAGNOSTIC_CODE(0x00475160,nfs::camera::TrackCameraEnabled);
