#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "core/original_data/shared/camera_support_tables.h"
#include "game/memory/pools/fast_memory.h"
#include "game/sim/interface_index_storage.h"
#include "game/camera/original_data/interface_tables.h"
#include "game/attrib/legacy/cameraanchor.h"
#include "game/stl/vectors/releasevectorstorage.h"
#include "game/sim/registered_interface.h"
#include "game/camera/actions/track_camera_action.h"
#include "game/containers/linked_list.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/camera/movers/track_camera_mover.h"
#include "game/memory/runtime_memory.h"
#include "game/memory/legacy/memory.h"
#include "game/stl/algorithms/sortedmap.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::math {
void CopyMatrix4x4_444fe0(void*, const void*);
}
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void*, unsigned);
}
namespace nfs::array {
struct Reg_47b980; template<class T> void* NFS_THISCALL Register(void*);
struct List_47bdd0; template<class T> void NFS_THISCALL Unregister(void*);
}
namespace nfs::attrib { void* NFS_THISCALL Construct_4716a0(void*,unsigned); }
namespace nfs::race { void* NFS_THISCALL Construct_5d8660(void*,unsigned); }
namespace nfs::str { unsigned Hash(const char*); }
namespace nfs::sweep06 { void NFS_THISCALL CameraAnchor_SetModel(void*,unsigned); }
namespace nfs::sweep04 { void* NFS_THISCALL WorldConn_Reference_Reference(void*,void*); }
namespace nfs::sim {
bool NFS_THISCALL Attach_6fbf80(void*,void*);
bool NFS_THISCALL Detach_6fc060(void*,void*);
}
namespace nfs::camera {
namespace {
template<class T> volatile T& At(void* object, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset);
}
template<class Fn> Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(At<void*>(object), offset);
}
volatile TrackCameraAction* Fields(TrackCameraAction* self) { return self; }
void* Holder(TrackCameraAction* self) { return reinterpret_cast<unsigned char*>(self) + 0x18; }
struct __attribute__((may_alias)) Parameters {
    unsigned char unk_00[8];
    void* record;
};
struct __attribute__((may_alias)) Attachments {
    unsigned table;
    unsigned unk_04;
    void* head;
    unsigned size;
    void* holder;
};
struct __attribute__((may_alias)) AnchorPrefix {
    unsigned char unk_00[0x94];
    unsigned key;
};
static_assert(offsetof(Parameters, record) == 8);
static_assert(sizeof(Attachments) == 0x14);
static_assert(offsetof(Attachments, head) == 8);
static_assert(offsetof(Attachments, holder) == 0x10);
static_assert(offsetof(AnchorPrefix, key) == 0x94);
struct Construction {
    TrackCameraAction* self;
    const volatile TrackActionArguments* arguments;
    volatile int stage;
    void* volatile raw;
    void* volatile heldParameters;
    volatile unsigned char enabled;
};
struct Destruction { TrackCameraAction* self; volatile int stage; };
static_assert(offsetof(Construction, stage) == 8);
static_assert(offsetof(Construction, raw) == 12);
static_assert(offsetof(Construction, heldParameters) == 16);
static_assert(offsetof(Construction, enabled) == 20);
static_assert(offsetof(Destruction, stage) == 4);

// Add's two outgoing words precede arm0 and interface/list publication.
__attribute__((naked,noipa)) void NFS_STDCALL InitializeHolder([[maybe_unused]] Construction*) {
    asm volatile("movl 4(%%esp),%%eax\n\tmovl (%%eax),%%ecx\n\tleal 0x18(%%ecx),%%edx\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl $" NFS_ASM_CODE(4204576) "\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl $0,8(%%eax)\n\tmovl $" NFS_ASM_AT(sharedUnitAndBaseInterface, +0x4, 0x00890970) ",(%%edx)\n\t"
        "addl $4,%%ecx\n\tmovl %%ecx,4(%%edx)\n\t"
        "call %c[insert]\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [insert] "i"(&stl::SortedInsert8));
}
__attribute__((naked,noipa)) void NFS_STDCALL InitializeReference([[maybe_unused]] Construction*) {
    asm volatile("movl 4(%%esp),%%eax\n\tmovl (%%eax),%%ecx\n\t"
        "pushl $0\n\t.cfi_adjust_cfa_offset 4\n\tmovl $2,8(%%eax)\n\t"
        "movl $" NFS_ASM_AT(rdata_00895120, +0x0, 0x00895120) "+0xb0,(%%ecx)\n\t"
        "movl $" NFS_ASM_AT(rdata_00895120, +0x0, 0x00895120) "+0x94,0x18(%%ecx)\n\tmovl $" NFS_ASM_AT(rdata_00895120, +0x0, 0x00895120) "+0x8c,0x20(%%ecx)\n\taddl $0x2c,%%ecx\n\t"
        "call %c[initialize]\n\t.cfi_adjust_cfa_offset -4\n\tret $4"
        : : [initialize] "i"(&sweep04::WorldConn_Reference_Reference));
}
// Actual S8/S4 are sampled after reference construction. Both allocation
// words are pending before credit3 and the saved record store.
__attribute__((naked,noipa)) void* NFS_STDCALL AllocateAttachments([[maybe_unused]] Construction*) {
    asm volatile("pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "movl 8(%%esp),%%eax\n\tmovl (%%eax),%%edx\n\tmovl 4(%%eax),%%ecx\n\t"
        "movl 4(%%ecx),%%esi\n\tmovl (%%ecx),%%ecx\n\tmovl %%esi,0x3c(%%edx)\n\t"
        "movl $0,0x44(%%edx)\n\tmovl 8(%%ecx),%%ecx\n\t"
        "pushl $0\n\t.cfi_adjust_cfa_offset 4\n\tpushl $0x14\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl $3,8(%%eax)\n\tmovl %%ecx,0x48(%%edx)\n\tmovl $" NFS_ASM_AT(fastMemoryPool, +0x0, 0x00925b30) ",%%ecx\n\t"
        "call %c[allocate]\n\t.cfi_adjust_cfa_offset -8\n\t"
        "popl %%esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\tret $4"
        : : [allocate] "i"(&memory::FastMemAlloc));
}
__attribute__((naked,noipa)) void NFS_STDCALL PublishAttachments([[maybe_unused]] Construction*) {
    asm volatile("movl 4(%%esp),%%eax\n\tmovl (%%eax),%%edx\n\tmovl 12(%%eax),%%ecx\n\t"
        "pushl 0x3c(%%edx)\n\t.cfi_adjust_cfa_offset 4\n\tmovl $3,8(%%eax)\n\t"
        "movl %%ecx,0x40(%%edx)\n\tcall %c[attach]\n\t"
        ".cfi_adjust_cfa_offset -4\n\tret $4"
        : : [attach] "i"(&sim::Attach_6fbf80));
}
__attribute__((naked,noipa)) void NFS_STDCALL RemoveHolder([[maybe_unused]] Destruction*) {
    asm volatile("movl 4(%%esp),%%eax\n\tmovl (%%eax),%%ecx\n\tleal 0x18(%%ecx),%%edx\n\t"
        "movl $" NFS_ASM_AT(sharedUnitAndBaseInterface, +0x4, 0x00890970) ",(%%edx)\n\tmovl 4(%%edx),%%ecx\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\tmovl $0,4(%%eax)\n\t"
        "call %c[remove]\n\t.cfi_adjust_cfa_offset -4\n\tret $4"
        : : [remove] "i"(&stl::SortedRemoveValue8));
}
// Hash's word remains pending until the current anchor has been loaded.
__attribute__((naked,noipa)) void NFS_STDCALL PublishModel(
    [[maybe_unused]] TrackCameraAction*, [[maybe_unused]] const char*) {
    asm volatile("pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "movl 8(%%esp),%%esi\n\tpushl 12(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[hash]\n\tmovl 0x28(%%esi),%%ecx\n\t"
        "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[model]\n\t.cfi_adjust_cfa_offset -4\n\t"
        "movl 0x28(%%esi),%%eax\n\tmovl 0x2c(%%esi),%%edx\n\tmovl %%edx,0x94(%%eax)\n\t"
        "popl %%esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\tret $8"
        : : [hash] "i"(&str::Hash), [model] "i"(&sweep06::CameraAnchor_SetModel));
}
// Update clears X only after the flag word has become outgoing.
__attribute__((naked,noipa)) void NFS_STDCALL SeatForUpdate(
    [[maybe_unused]] void*, [[maybe_unused]] float*) {
    asm volatile("movl 4(%esp),%ecx\n\tmovl 8(%esp),%eax\n\t"
        "pushl $0\n\t.cfi_adjust_cfa_offset 4\n\tmovl $0,(%eax)\n\tmovl (%ecx),%edx\n\t"
        "pushl %eax\n\t.cfi_adjust_cfa_offset 4\n\tcall *0xa0(%edx)\n\t"
        ".cfi_adjust_cfa_offset -8\n\tret $8");
}
// The original director cell is captured while wide X is live, before
// the scratch X store; this branch replaces the earlier held director.
__attribute__((naked,noipa)) void NFS_STDCALL PlaceConstructor(
    [[maybe_unused]] float*, [[maybe_unused]] const float*, [[maybe_unused]] float*,
    [[maybe_unused]] Construction*) {
    asm volatile("pushl %esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "pushl %edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-12\n\t"
        "movl 12(%esp),%eax\n\tmovl 16(%esp),%edx\n\tmovl 20(%esp),%ecx\n\t"
        "movl 24(%esp),%esi\n\tflds (%eax)\n\tfadds (%edx)\n\t"
        "movl 4(%esi),%edi\n\tmovl (%edi),%edi\n\tmovl %edi,16(%esi)\n\tfstps (%eax)\n\t"
        "flds 4(%eax)\n\tfadds 4(%edx)\n\tfsts 4(%eax)\n\t"
        "flds 8(%eax)\n\tfadds 8(%edx)\n\tflds (%eax)\n\tfchs\n\tfxch %st(1)\n\t"
        "fstps 0x30(%ecx)\n\tfstps 0x34(%ecx)\n\tfstps 0x38(%ecx)\n\t"
        "popl %edi\n\t.cfi_restore 7\n\t.cfi_adjust_cfa_offset -4\n\t"
        "popl %esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\tret $16");
}
__attribute__((naked,noipa)) void NFS_STDCALL PlaceUpdate(
    [[maybe_unused]] float*, [[maybe_unused]] const float*, [[maybe_unused]] float*) {
    asm volatile("movl 4(%esp),%eax\n\tmovl 8(%esp),%edx\n\tmovl 12(%esp),%ecx\n\t"
        "flds (%eax)\n\tfadds (%edx)\n\tfstps (%eax)\n\t"
        "flds 4(%eax)\n\tfadds 4(%edx)\n\tfsts 4(%eax)\n\t"
        "flds 8(%eax)\n\tfadds 8(%edx)\n\tfstps 0x30(%ecx)\n\t"
        "flds (%eax)\n\tfchs\n\tfstps 0x34(%ecx)\n\tfstps 0x38(%ecx)\n\tret $12");
}
// Null step is the constructor's literal zero. Update dereferences the
// borrowed original S4 after PUSH reference+38, before PUSH reference+34.
__attribute__((naked,noipa)) void NFS_STDCALL SubmitPlacement(
    [[maybe_unused]] TrackCameraAction*, [[maybe_unused]] const volatile unsigned*,
    [[maybe_unused]] float*) {
    asm volatile("pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "movl 8(%%esp),%%ecx\n\tmovl 12(%%esp),%%eax\n\tmovl 0x38(%%ecx),%%edx\n\t"
        "movl 0x34(%%ecx),%%esi\n\tpushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "testl %%eax,%%eax\n\tjz 1f\n\tmovl (%%eax),%%eax\n\t1:\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\tmovl 0x28(%%ecx),%%ecx\n\tmovl 24(%%esp),%%edx\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[submit]\n\t.cfi_adjust_cfa_offset -16\n\t"
        "popl %%esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\tret $12"
        : : [submit] "i"(&attrib::CameraAnchor::UpdateRange));
}

void PlaceBoundCar(TrackCameraAction* self, float* matrix, Construction* construction, void* held) {
    using Query = void* NFS_THISCALL(void*);
    if (held == nullptr) return;
    void* const found = Named<void* NFS_THISCALL(void*, unsigned)>(&stl::SortedFindValue8)(
        At<void*>(held, 4), CodeAddress(0x004039c0));
    if (found == nullptr) return;
    void* const fresh = Fields(self)->car;
    void* const carrier = Slot<Query>(fresh, 4)(fresh);
    void* const body = Slot<Query>(carrier, 0x54)(carrier);
    void* const position = Slot<Query>(found, 0x3c)(found);
    float point[3];
    for (unsigned i = 0; i != 3; ++i) At<unsigned>(point, i * 4) = At<unsigned>(position, i * 4);
    if (construction) Slot<void NFS_THISCALL(void*, float*, unsigned)>(body, 0xa0)(body, point, 0);
    else SeatForUpdate(body, point);
    const float* const offset = static_cast<const float*>(Slot<Query>(body, 0x20)(body));
    if (construction) PlaceConstructor(point, offset, matrix,construction);
    else PlaceUpdate(point, offset, matrix);
}

// Copy's second outgoing word remains pending until the fresh car read.
__attribute__((naked,noipa)) void* NFS_STDCALL CopyFrame(
    [[maybe_unused]] TrackCameraAction*, [[maybe_unused]] float*, [[maybe_unused]] void*) {
    asm volatile("pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "movl 8(%%esp),%%esi\n\tpushl 16(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 16(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\tcall %c[copy]\n\t"
        "movl 0x44(%%esi),%%eax\n\taddl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "popl %%esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\tret $12"
        : : [copy] "i"(&math::CopyMatrix4x4_444fe0));
}
// The clock returns ST0; the anchor is reloaded before its first DWORD store.
__attribute__((naked,noipa)) void NFS_STDCALL PublishTiming(
    [[maybe_unused]] TrackCameraAction*, [[maybe_unused]] void*) {
    asm volatile("pushl %esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "movl 8(%esp),%esi\n\tmovl 12(%esp),%ecx\n\tmovl (%ecx),%eax\n\tcall *0x1c(%eax)\n\t"
        "movl 0x28(%esi),%eax\n\tfstps 0x14(%eax)\n\t"
        "popl %esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\tret $8");
}
void DestroyRegistered(TrackCameraAction* self) {
    if (self==nullptr) return;
    Fields(self)->registeredTable=::nfs::camera::interface_tables::kActionMotion.Address();
    array::Unregister<array::List_47bdd0>(&self->mover);
}
void UnwindConstruction(void*);
void ReleaseConstructionCredit(void* payload) {
    auto& state=*static_cast<Construction*>(payload);
    const int credit=state.stage;
    state.stage=credit>=4 ? 3 : credit-1;
    using Plain=void NFS_THISCALL(void*);
    switch(credit) {
    case 0: CodeAt<Plain>(0x004706d0)(state.self); break;
    case 1: CodeAt<Plain>(0x00468400)(Holder(state.self)); break;
    case 2: DestroyRegistered(state.self); break;
    case 3: state.self->reference.Destroy(); break;
    case 4: CodeAt<void(void*,unsigned)>(0x00468480)(state.raw,0x14); break;
    case 5: ::nfs::memory::runtime::Release(state.raw); break;
    case 6: ::nfs::memory::runtime::Release(state.raw); break;
    }
}
void UnwindConstruction(void* payload) {
    auto& state=*static_cast<Construction*>(payload);
    while(state.stage>=0)
        platform::RunWithRuntimeCleanup(ReleaseConstructionCredit,UnwindConstruction,&state);
}
void CaptureTrackMode(Construction& state) {
    state.heldParameters=state.arguments->parameters;
    void* const source=At<void*>(state.heldParameters,0x20);
    state.enabled=1;
    if(source==nullptr) return;
    void* const mode=Slot<void* NFS_THISCALL(void*)>(source,0x14)(source);
    if(mode!=nullptr) state.enabled=Slot<unsigned char NFS_THISCALL(void*)>(mode,0x24)(mode);
}
void ConstructBody(void* payload) {
    auto& state=*static_cast<Construction*>(payload);
    auto* const self=state.self;
    auto* const fields=Fields(self);
    race::Construct_5d8660(self->comList,0);
    fields->table=NFS_AT(cameraDirectorActionDispatch);
    InitializeHolder(&state);
    fields->holderTable=NFS_AT(registeredInterfaceBaseDispatch);
    state.stage=1;
    array::Register<array::Reg_47b980>(&self->mover);
    fields->registeredTable=::nfs::camera::interface_tables::kActionMotion.Address();
    InitializeReference(&state);
    state.raw=AllocateAttachments(&state);
    state.stage=4;
    auto* const node=static_cast<volatile Attachments*>(state.raw);
    if(node!=nullptr) {
        node->table=NFS_AT(attachmentObserverBaseDispatch);
        node->head=containers::NodeList::CreateSentinel(sizeof(containers::RingValueNode));
        node->size=0;
        node->holder=Holder(self);
    }
    PublishAttachments(&state);
    CaptureTrackMode(state);
    state.raw=memory::runtime::Allocate(0x120);
    state.stage=5;
    void* anchor=nullptr;
    if(state.raw!=nullptr) anchor=attrib::Construct_4716a0(state.raw,0);
    state.stage=3;
    fields->anchor=anchor;
    self->AcquireCar();
    void* const frame=self->reference.record;
    if(frame!=nullptr) {
        alignas(16) float matrix[16];
        void* const car=CopyFrame(self,matrix,frame);
        PlaceBoundCar(self,matrix,&state,car);
        SubmitPlacement(self,nullptr,matrix);
    }
    state.raw=memory::runtime::Allocate(0x290);
    state.stage=6;
    void* mover=Opaque<void*>(nullptr);
    if(state.raw!=nullptr) {
        void* const anchor=fields->anchor;
        auto* const held=static_cast<volatile Parameters*>(state.heldParameters);
        void* const record=held->record;
        mover=ConstructTrackCameraMover(state.raw,reinterpret_cast<unsigned>(record),anchor,0);
    }
    fields->mover=static_cast<TrackCameraMover*>(mover);
    void* const table=At<void*>(mover);
    state.stage=3;
    using InitializeMover=void NFS_THISCALL(void*);
    At<InitializeMover*>(table,0x34)(mover);
    TrackCameraMover* const current=fields->mover;
    current->enabled=state.enabled;
    state.stage=-1;
}
void UnwindDestruction(void*);
void ReleaseDestructionCredit(void* payload) {
    auto& state=*static_cast<Destruction*>(payload);
    const int credit=state.stage--;
    using Plain=void NFS_THISCALL(void*);
    switch(credit) {
    case 0: CodeAt<Plain>(0x004706d0)(state.self); break;
    case 1: CodeAt<Plain>(0x00468400)(state.self ? Holder(state.self) : nullptr); break;
    case 2: DestroyRegistered(state.self); break;
    case 3: state.self->reference.Destroy(); break;
    }
}
void UnwindDestruction(void* payload) {
    auto& state=*static_cast<Destruction*>(payload);
    while(state.stage>=0)
        platform::RunWithRuntimeCleanup(ReleaseDestructionCredit,UnwindDestruction,&state);
}
void DestroyBody(void* payload) {
    auto& state=*static_cast<Destruction*>(payload);
    auto* const self=state.self;
    auto* const fields=Fields(self);
    fields->table=::nfs::camera::interface_tables::kTrack.Address();
    fields->holderTable=::nfs::camera::interface_tables::kTrackHolder.Address();
    fields->registeredTable=::nfs::camera::interface_tables::kTrackRegistered.Address();
    void* const target=fields->target;
    state.stage=3;
    if(target!=nullptr) sim::Detach_6fc060(fields->attachments,target);
    void* const car=fields->car;
    if(car!=nullptr) sim::Detach_6fc060(fields->attachments,car);
    using Flag=void NFS_THISCALL(void*,unsigned);
    void* const mover=fields->mover;
    if(mover!=nullptr) Slot<Flag>(mover,4)(mover,1);
    void* const anchor=fields->anchor;
    if(anchor!=nullptr) { reinterpret_cast<attrib::CameraAnchor*>(anchor)->Destroy(); memory::runtime::Release(anchor); }
    void* const attachments=fields->attachments;
    if(attachments!=nullptr) Slot<Flag>(attachments,0)(attachments,1);
    state.stage=2;
    self->reference.Destroy();
    DestroyRegistered(self);
    RemoveHolder(&state);
    state.stage=-1;
    fields->table=NFS_AT(cameraDirectorActionDispatch);
    ::nfs::stl::ReleaseFastEightByteVectorStorage(self->comList);
}
}  // namespace

TrackCameraAction* TrackCameraAction::ConstructArguments(TrackCameraAction* self,
    const volatile TrackActionArguments& arguments) {
    Construction state{self, &arguments, -1, nullptr, nullptr, 1};
    platform::RunWithRuntimeCleanup(ConstructBody, UnwindConstruction, &state);
    return self;
}
void TrackCameraAction::Destroy() {
    Destruction state{this, -1};
    platform::RunWithRuntimeCleanup(DestroyBody, UnwindDestruction, &state);
}
void TrackCameraAction::UpdateArgument(const volatile unsigned& stepCell) {
    auto* const fields = Fields(this);
    if (fields->target == nullptr) {
        void* const car = fields->car;
        if (car != nullptr) {
            Slot<void NFS_THISCALL(void*, void*)>(Holder(this), 8)(Holder(this), car);
            fields->car = nullptr;
        }
        return;
    }
    AcquireCar();
    void* const frame = reference.record;
    if (frame == nullptr) return;
    alignas(16) float matrix[16];
    void* const car=CopyFrame(this,matrix,frame);
    PlaceBoundCar(this,matrix,nullptr,car);
    SubmitPlacement(this, &stepCell, matrix);
}
void TrackCameraAction::AcquireCar() {
    auto* const fields = Fields(this);
    using Query = void* NFS_THISCALL(void*);
    using Hold = void NFS_THISCALL(void*, void*);
    void* const owner = fields->target;
    if (owner == nullptr) return;
    void* const held = fields->car;
    void* const offered = Slot<Query>(owner, 4)(owner);
    bool same = held == nullptr;
    if (offered != nullptr) {
        same = false;
        if (held != nullptr) {
            const unsigned offeredKey = At<unsigned>(offered, 4);
            const unsigned heldKey = At<unsigned>(held, 4);
            same = offeredKey == heldKey;
        }
    }
    if (!same) {
        void* const current = fields->car;
        if (current != nullptr) {
            Slot<Hold>(Holder(this), 8)(Holder(this), current);
            fields->car = nullptr;
        }
    }
    if (fields->car != nullptr) return;
    void* const again = fields->target;
    void* const car = Slot<Query>(again, 4)(again);
    if (car == nullptr) return;
    const unsigned key = Slot<unsigned NFS_THISCALL(void*)>(car, 0x70)(car);
    reference.Rebind(key);
    if (reference.record == nullptr) return;
    void* const found = Named<void* NFS_THISCALL(void*, unsigned)>(&stl::SortedFindValue8)(
        At<void*>(car, 4), CodeAddress(0x004040e0));
    fields->car = found;
    if (found == nullptr) return;
    void* const freshCar = fields->car;
    Slot<Hold>(Holder(this), 4)(Holder(this), freshCar);
    void* const currentCar = fields->car;
    void* const record = Slot<Query>(currentCar, 0x48)(currentCar);
    void* const block = At<void*>(record, 8);
    const char* name = At<const char*>(block, 0x1c);
    if (name == nullptr) name = reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel));
    PublishModel(this, name);
    void* timing;
    if(::nfs::sim::RegisteredInterface::FindNative<::nfs::sim::RegisteredInterface::Kind::Transmission>(fields->car,&timing)!=0) PublishTiming(this,timing);
}
void TrackCameraAction::DropBindings(void* candidate) {
    auto* const fields = Fields(this);
    void* const first = fields->target;
    bool firstMatches = first == nullptr;
    if (candidate != nullptr) {
        firstMatches = false;
        if (first != nullptr) {
            const unsigned wanted = At<unsigned>(candidate, 4);
            const unsigned held = At<unsigned>(first, 4);
            firstMatches = wanted == held;
        }
    }
    if (firstMatches) fields->target = nullptr;
    void* const second = fields->car;
    bool secondMatches = second == nullptr;
    if (candidate != nullptr) {
        secondMatches = false;
        if (second != nullptr) {
            const unsigned held = At<unsigned>(second, 4);
            const unsigned wanted = At<unsigned>(candidate, 4);
            secondMatches = wanted == held;
        }
    }
    if (!secondMatches) return;
    if (reference.record != nullptr) reference.Rebind(0);
    void* const anchor = fields->anchor;
    if (anchor != nullptr) static_cast<volatile AnchorPrefix*>(anchor)->key = 0;
    fields->car = nullptr;
}
TrackCameraAction* TrackCameraAction::DeleteArgument(TrackCameraAction* self,
    const volatile unsigned& flags) {
    self->Destroy();
    if((*reinterpret_cast<const volatile unsigned char*>(&flags)&1u)!=0 && self!=nullptr) memory::FastMemFree(memory::kFastMem,self,0x4c,nullptr);
    return self;
}
namespace {
struct FactoryConstruction { void* raw; void* parameters; void* target; TrackCameraAction* result; };
void ReleaseFactory(void*) {
    // Native 4678A0 is empty: factory unwind deliberately leaves the block allocated.
}
void BuildFactory(void* payload) {
    auto& state=*static_cast<FactoryConstruction*>(payload);
    state.result=static_cast<TrackCameraAction*>(ConstructTrackCameraAction(state.raw,state.parameters,state.target));
}
template<class T> volatile T& Global(unsigned address) { return *reinterpret_cast<volatile T*>(address); }
}
__attribute__((noipa)) TrackCameraAction* TrackCameraAction::MakeForRegistered(void* parameters) {
    const unsigned firstAddress=static_cast<int>(::nfs::sim::RegisteredInterfaceIndices::Address())+0x34;
    const unsigned countAddress=static_cast<int>(::nfs::sim::RegisteredInterfaceIndices::Address())+0x3c;
    const unsigned count=Global<unsigned>(countAddress);
    unsigned entry=Global<unsigned>(firstAddress);
    if(entry==entry+count*4u) return nullptr;
    for(;;) {
        void* const object=Global<void*>(entry);
        using Query=unsigned NFS_THISCALL(void*);
        // Keep the key across the callback, as native EBX does. The table is
        // held before the current parameter word is sampled.
        auto* const query=Slot<Query>(object,0x2c);
        unsigned wanted=At<unsigned>(parameters,8);
        asm volatile("" : "+r"(wanted) : : "memory");
        if(query(object)==wanted) {
            if(Slot<Query>(object,0x14)(object)==0) return nullptr;
            void* const owner=Slot<void* NFS_THISCALL(void*)>(object,4)(object);
            if(owner==nullptr || Slot<Query>(owner,0x70)(owner)==0) return nullptr;
            void* const raw=memory::FastMemAlloc(memory::kFastMem,0x4c,nullptr);
            if(raw==nullptr) return nullptr;
            FactoryConstruction state{raw,parameters,object,nullptr};
            platform::RunWithRuntimeCleanup(BuildFactory,ReleaseFactory,&state);
            return state.result;
        }
        const unsigned first=Global<unsigned>(firstAddress);
        const unsigned again=Global<unsigned>(countAddress);
        entry+=4;
        if(entry==first+again*4u) return nullptr;
    }
}

unsigned NFS_THISCALL TrackCameraActionAttachmentListEntry(const void* holder) {
    static_assert(offsetof(TrackCameraAction, attachments) -
        offsetof(TrackCameraAction, holderTable) == 0x28);
    static_assert(offsetof(Attachments, unk_04) == 4);
    const auto* action = reinterpret_cast<const TrackCameraAction*>(
        static_cast<const unsigned char*>(holder) - offsetof(TrackCameraAction, holderTable));
    return reinterpret_cast<unsigned>(action->attachments) + offsetof(Attachments, unk_04);
}

unsigned NFS_THISCALL TrackCameraMoverEntry(const TrackCameraAction* self) {
    static_assert(offsetof(TrackCameraAction, mover) == 0x24);
    return reinterpret_cast<unsigned>(self->mover);
}
} // namespace nfs::camera

NFS_BIND_CODE(0x00481650, nfs::camera::TrackCameraActionAttachmentListEntry);
NFS_DIAGNOSTIC_CODE(0x00481650, nfs::camera::TrackCameraActionAttachmentListEntry);

NFS_BIND_CODE(0x00481610, nfs::camera::TrackCameraMoverEntry);
NFS_DIAGNOSTIC_CODE(0x00481610, nfs::camera::TrackCameraMoverEntry);
