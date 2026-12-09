#include "core/original_data/shared/camera_support_tables.h"
#include "game/camera/actions/cd_action_debug.h"
#include "game/camera/original_data/interface_tables.h"
#include "game/camera/actions/camera_action_motion.h"
#include "game/camera/controllers/cameraai_director.h"
#include "game/camera/controllers/cameramover.h"
#include "game/camera/movers/input_driven_camera_mover.h"
#include "game/memory/legacy/memory.h"
#include "game/memory/runtime_memory.h"
#include "game/math/transforms/transform.h"
#include "core/hook.h"
#include "platform/runtime_cleanup.h"
#include "game/camera/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::array {
struct Reg_47b980; template<class T> void* NFS_THISCALL Register(void*);
struct List_47bdd0; template<class T> void NFS_THISCALL Unregister(void*);
}
namespace nfs::race { void* NFS_THISCALL Construct_5d8660(void*,unsigned); }
namespace nfs::math {
float* MultiplyAdd3IntoFirst(float*, const float*, const float*, float);
struct Matrix44 { float m[16]; };
void SwapBasis(const Matrix44*, Matrix44*);
}
namespace nfs::camera { void* InvertRigidTransform_6bde60(void*,const void*); }

namespace nfs::camera {
namespace {
template<class T> volatile T& Field(void* p, unsigned offset=0) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(p)+offset);
}
template<class F> F* Slot(void* p,unsigned offset) {
    return Field<F*>(Field<void*>(p),offset);
}
struct __attribute__((may_alias)) Parameters {
    unsigned char unknown00[8];
    unsigned record;
    unsigned char unknown0C[0x14];
    void* source;
};
static_assert(offsetof(Parameters,source)==0x20);
using Query = void* NFS_THISCALL(void*);
using DeleteOwned = void NFS_THISCALL(void*,unsigned);
void DestroyRegistered(CDActionDebug* self) {
    self->poseInterfaceTable=::nfs::camera::interface_tables::kActionMotion.Address();
    array::Unregister<array::List_47bdd0>(&self->queue);
}
struct Construction {
    CDActionDebug* self;
    void* const volatile* parameters;
    volatile int credit;
    void* rawMover;
};
void UnwindConstruction(void*);
void ReleaseConstructionCredit(void* payload) {
    auto& state=*static_cast<Construction*>(payload);
    switch(state.credit--) {
    // 652B40 consumes only the block; its accepted heap boundary is Release.
    case 3: memory::runtime::Release(state.rawMover); break;
    case 2: state.self->queue.Destroy(); break;
    case 1:
        CameraActionMotionState::Destroy(reinterpret_cast<CameraActionMotionState*>(
            const_cast<unsigned*>(&state.self->poseInterfaceTable)));
        break;
    case 0: (void)CameraDirectorAction::DestroyEntry(reinterpret_cast<CameraDirectorAction*>(state.self)); break;
    }
}
void UnwindConstruction(void* payload) {
    auto& state=*static_cast<Construction*>(payload);
    while(state.credit>=0)
        platform::RunWithRuntimeCleanup(ReleaseConstructionCredit,UnwindConstruction,&state);
}
void ConstructBody(void* payload) {
    auto& state=*static_cast<Construction*>(payload);
    auto* const self=state.self;
    race::Construct_5d8660(self->comList,0);
    self->table=NFS_AT(cameraDirectorActionDispatch);
    state.credit=0;
    array::Register<array::Reg_47b980>(&self->queue);
    self->poseInterfaceTable=::nfs::camera::interface_tables::kActionMotion.Address();
    state.credit=1;
    self->table=::nfs::camera::interface_tables::kDebug.Address();
    self->poseInterfaceTable=::nfs::camera::interface_tables::kDebugPose.Address();
    message::ActionQueue::Construct(&self->queue,0,0x98c7a2f5u,
        reinterpret_cast<const void*>(NFS_AT(rdata_00895228)),0);
    // Both source and record are read from the caller's current parameter cell,
    // on opposite sides of queue construction and mover allocation respectively.
    auto* const parameters=static_cast<volatile Parameters*>(*state.parameters);
    Field<unsigned>(&self->key,0)=0;
    Field<unsigned>(&self->key,4)=0;
    Field<unsigned>(&self->key,8)=0;
    Field<unsigned>(&self->key,12)=NFS_AT(sharedZeroSentinel);
    self->requested=0;
    void* const source=parameters->source;
    state.credit=2;
    alignas(16) float eye[4],target[4];
    Field<unsigned>(eye)=0; Field<unsigned>(eye,4)=0;
    Field<unsigned>(eye,8)=0x3f800000u;
    Field<unsigned>(target)=0; Field<unsigned>(target,4)=0;
    Field<unsigned>(target,8)=0x3f800000u;
    if(source!=nullptr) {
        self->CaptureBinding(source);
        self->SeedMover(source,eye,target);
    }
    state.rawMover=memory::runtime::Allocate(0xb0);
    state.credit=3;
    if(state.rawMover!=nullptr) {
        auto* const current=static_cast<volatile Parameters*>(*state.parameters);
        self->mover=static_cast<CameraMover*>(ConstructInputDrivenCameraMover(
            state.rawMover,current->record,eye,target,nullptr));
    } else self->mover=nullptr;
    state.credit=-1;
}
struct Destruction { CDActionDebug* self; volatile int credit; };
void UnwindDestruction(void*);
void ReleaseDestructionCredit(void* payload) {
    auto& state=*static_cast<Destruction*>(payload);
    switch(state.credit--) {
    case 2: state.self->queue.Destroy(); break;
    case 1:
        CameraActionMotionState::Destroy(reinterpret_cast<CameraActionMotionState*>(
            const_cast<unsigned*>(&state.self->poseInterfaceTable)));
        break;
    case 0: (void)CameraDirectorAction::DestroyEntry(reinterpret_cast<CameraDirectorAction*>(state.self)); break;
    }
}
void UnwindDestruction(void* payload) {
    auto& state=*static_cast<Destruction*>(payload);
    while(state.credit>=0)
        platform::RunWithRuntimeCleanup(ReleaseDestructionCredit,UnwindDestruction,&state);
}
void DestroyBody(void* payload) {
    auto& state=*static_cast<Destruction*>(payload);
    auto* const self=state.self;
    self->table=::nfs::camera::interface_tables::kDebug.Address();
    self->poseInterfaceTable=::nfs::camera::interface_tables::kDebugPose.Address();
    CameraMover* const owned=self->mover;
    state.credit=2;
    if(owned!=nullptr) Slot<DeleteOwned>(owned,4)(owned,1);
    state.credit=1;
    self->queue.Destroy();
    DestroyRegistered(self);
    state.credit=-1;
    (void)CameraDirectorAction::DestroyEntry(reinterpret_cast<CameraDirectorAction*>(self));
}
struct FactoryConstruction {
    CDActionDebug* block;
    void* const volatile* parameters;
    CDActionDebug* result;
    bool completed;
};
void BuildFactory(void* payload) {
    auto& state=*static_cast<FactoryConstruction*>(payload);
    // The factory copies its late parameter into the constructor's own packet.
    state.result=static_cast<CDActionDebug*>(
        ConstructDebugCameraAction(state.block,*state.parameters));
    state.completed=true;
}
void ReleaseFactory(void* payload) {
    auto& state=*static_cast<FactoryConstruction*>(payload);
    if(!state.completed) memory::FastMem::ReleaseBlock(state.block,0x2c8);
}
__attribute__((noipa)) CDActionDebug* ConstructIncoming(CDActionDebug* self,
                                                      void* const volatile* parameters) {
    return CDActionDebug::Construct(self,*parameters);
}
__attribute__((noipa)) CDActionDebug* FactoryIncoming(void* const volatile* parameters) {
    return CDActionDebug::Make(*parameters);
}
__attribute__((noipa)) CDActionDebug* DeleteIncoming(CDActionDebug* self,
                                                   const volatile unsigned* flags) {
    return CDActionDebug::Delete(self,*flags);
}
__attribute__((noipa)) unsigned char PoseIncoming(void* receiver,
                                                 DebugCameraPoseArguments* incoming) {
    auto* const self=reinterpret_cast<CDActionDebug*>(
        static_cast<unsigned char*>(receiver)-0x1c);
    return self->ReadPose(*incoming);
}
} // namespace

CDActionDebug* CDActionDebug::Construct(CDActionDebug* self,
                                      void* const volatile& parameters) {
    Construction state{self,&parameters,-1,nullptr};
    platform::RunWithRuntimeCleanup(ConstructBody,UnwindConstruction,&state);
    return self;
}
void CDActionDebug::CaptureBinding(void* source) {
    const void* const words=Slot<Query>(source,0xc)(source);
    // The name pointer is copied first, with each following word read only
    // after the preceding store, preserving overlapping source/action records.
    Field<unsigned>(&key,12)=Field<unsigned>(const_cast<void*>(words),12);
    Field<unsigned>(&key)=Field<unsigned>(const_cast<void*>(words));
    Field<unsigned>(&key,4)=Field<unsigned>(const_cast<void*>(words),4);
    Field<unsigned>(&key,8)=Field<unsigned>(const_cast<void*>(words),8);
}
void CDActionDebug::SeedMover(void* source,float* eye,float* target) {
    void* const record=Slot<Query>(source,0x14)(source);
    if(record==nullptr) return;
    const void* matrix=Field<void*>(record,0x1c);
    const void* freshMatrix;
    unsigned z;
    // FLD/FST32 quiets X/Y, whereas Z is transported as the original raw word.
    // The second matrix load occurs after X is loaded, before Y and raw Z.
    asm volatile("flds 0x40(%[matrix])\n\t"
        "movl 0x1c(%[record]),%[fresh]\n\t"
        "flds 0x44(%[matrix])\n\tmovl 0x48(%[matrix]),%[z]\n\t"
        "fxch %%st(1)\n\tfstps (%[eye])\n\tfstps 4(%[eye])\n\t"
        "movl %[z],8(%[eye])"
        : [fresh] "=&r"(freshMatrix),[z] "=&r"(z)
        : [matrix] "r"(matrix),[record] "r"(record),[eye] "r"(eye)
        : "memory","st","st(1)");
    const auto* const frame=static_cast<const float*>(freshMatrix);
    math::MultiplyAdd3IntoFirst(target,frame+16,frame+20,20.0f);
}
void CDActionDebug::Destroy() {
    Destruction state{this,-1};
    platform::RunWithRuntimeCleanup(DestroyBody,UnwindDestruction,&state);
}
CDActionDebug* CDActionDebug::Delete(CDActionDebug* self,const volatile unsigned& flags) {
    self->Destroy();
    if((*reinterpret_cast<const volatile unsigned char*>(&flags)&1u)!=0 && self!=nullptr)
        memory::FastMem::Global().Free(self,0x2c8,nullptr);
    return self;
}
CDActionDebug* CDActionDebug::Make(void* const volatile& parameters) {
    auto* const block=static_cast<CDActionDebug*>(memory::FastMem::Global().Allocate(0x2c8,nullptr));
    if(block==nullptr) return nullptr;
    FactoryConstruction state{block,&parameters,nullptr,false};
    platform::RunWithRuntimeCleanup(BuildFactory,ReleaseFactory,&state);
    return state.result;
}
void CDActionDebug::DrainActions() {
    while(!queue.IsEmpty()) {
        const auto* const action=queue.GetAction();
        if(action!=nullptr && Field<int>(const_cast<message::ActionQueue::Slot*>(action))==0x15 &&
           *reinterpret_cast<volatile unsigned char*>(NFS_AT_INT(bss_00911039))==0)
            requested=1;
        queue.Advance();
    }
}
unsigned char CDActionDebug::ReadPose(DebugCameraPoseArguments& incoming) {
    alignas(16) math::Matrix44 inverse;
    InvertRigidTransform_6bde60(&inverse,mover->target);
    math::SwapBasis(&inverse,static_cast<math::Matrix44*>(incoming.basis));
    // Both mover and target are reread after the two transform providers.
    const void* const frame=mover->target;
    unsigned x,y,z;
    asm volatile("flds 0x204(%[frame])\n\tmovl 0x208(%[frame]),%[y]\n\t"
        "movl 0x200(%[frame]),%[z]\n\tfchs\n\tfstps %[x]"
        : [x] "=m"(x),[y] "=&r"(y),[z] "=&r"(z)
        : [frame] "r"(frame) : "memory","st");
    void* const output=incoming.position;
    Field<unsigned>(output)=x;
    Field<unsigned>(output,4)=y;
    Field<unsigned>(output,8)=z;
    return 1;
}

#define DEBUG_BORROWED_FRONT(helper,words) \
    asm volatile("pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t" \
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t" \
        "andl $-16,%%esp\n\tsubl $8,%%esp\n\tleal 8(%%ebp),%%eax\n\t" \
        "pushl %%eax\n\tpushl %%ecx\n\tcall %c[body]\n\t" \
        "movl %%ebp,%%esp\n\tpopl %%ebp\n\t.cfi_restore 5\n\t" \
        ".cfi_def_cfa 4,4\n\tret $" #words : : [body] "i"(&helper) : "memory")
void* NFS_THISCALL ConstructDebugCameraAction(void*,void*) { DEBUG_BORROWED_FRONT(ConstructIncoming,4); }
void* NFS_THISCALL DeleteDebugCameraAction(void*,unsigned) { DEBUG_BORROWED_FRONT(DeleteIncoming,4); }
unsigned char NFS_THISCALL ReadDebugCameraPose(void*,void*,void*) { DEBUG_BORROWED_FRONT(PoseIncoming,8); }
#undef DEBUG_BORROWED_FRONT
void* MakeDebugCameraAction(void*) {
    asm volatile("pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tandl $-16,%%esp\n\t"
        "subl $12,%%esp\n\tleal 8(%%ebp),%%eax\n\tpushl %%eax\n\tcall %c[body]\n\t"
        "movl %%ebp,%%esp\n\tpopl %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [body] "i"(&FactoryIncoming) : "memory");
}
void* NFS_THISCALL DeleteDebugCameraPoseInterface(void*,unsigned) {
    asm volatile("subl $0x1c,%%ecx\n\tjmp %c[body]"
        : : [body] "i"(&DeleteDebugCameraAction) : "memory");
}
void NFS_THISCALL DestroyDebugCameraAction(CDActionDebug* self) { self->Destroy(); }
void NFS_THISCALL UpdateDebugCameraAction(CDActionDebug* self,unsigned) { self->DrainActions(); }
CameraMover* NFS_THISCALL GetDebugCameraMover(CDActionDebug* self) { return self->mover; }
void NFS_THISCALL ResetDebugCameraAction(CDActionDebug*) {}
void NFS_STDCALL SetDebugCameraSpecial(unsigned) {}
} // namespace nfs::camera
#define DEBUG_ENTRY(address,function) \
    NFS_BIND_CODE(address,nfs::camera::function); \
    NFS_DIAGNOSTIC_CODE(address,nfs::camera::function)
DEBUG_ENTRY(0x00481680,ConstructDebugCameraAction);
DEBUG_ENTRY(0x004841d0,MakeDebugCameraAction);
DEBUG_ENTRY(0x00481930,DestroyDebugCameraAction);
DEBUG_ENTRY(0x00484240,DeleteDebugCameraAction);
DEBUG_ENTRY(0x00481920,DeleteDebugCameraPoseInterface);
DEBUG_ENTRY(0x0046a870,UpdateDebugCameraAction);
DEBUG_ENTRY(0x0047ccf0,ReadDebugCameraPose);
DEBUG_ENTRY(0x00481900,GetDebugCameraMover);
DEBUG_ENTRY(0x0046a860,ResetDebugCameraAction);
DEBUG_ENTRY(0x00481910,SetDebugCameraSpecial);
#undef DEBUG_ENTRY
