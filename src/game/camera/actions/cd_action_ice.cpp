#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "core/original_data/shared/camera_support_tables.h"
#include "game/memory/pools/fast_memory.h"
#include "core/hook.h"
#include "game/camera/original_data/interface_tables.h"
#include "game/sim/registered_interface.h"
#include "game/stl/vectors/releasevectorstorage.h"
#include "game/memory/runtime_memory.h"
#include "game/camera/actions/cd_action_ice.h"
#include "game/camera/controllers/ice_manager.h"
#include "game/containers/linked_list.h"
#include "platform/runtime_cleanup.h"
#include "game/camera/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/camera/controllers/ice_manager_storage.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::math {
void CopyMatrix4x4_444fe0(void*, const void*);
}
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void*, unsigned);
}
namespace nfs::straight {
void* NFS_THISCALL ResetIdentity_46d500(void*);
}
namespace nfs::camera {
namespace {
template<class T> volatile T& At(void* object, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
template<class Fn> Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(At<void*>(object), offset);
}
volatile CDActionIce* Fields(CDActionIce* self) { return self; }
void* Holder(CDActionIce* self) { return reinterpret_cast<unsigned char*>(self) + 0x18; }

struct __attribute__((may_alias)) IceParameters {
    unsigned char unk_00[8];
    void* record;
    unsigned char unk_0C[0x14];
    void* keySource;
};
struct __attribute__((may_alias)) IceAttachments {
    unsigned table;
    unsigned unk_04;
    void* head;
    unsigned size;
    void* holder;
};
struct __attribute__((may_alias)) IceCameraOutputs {
    unsigned char unk_00[0x74];
    float timing;
    float first;
    unsigned char active;
    unsigned char unk_7D[3];
    unsigned sumBits;
    float range;
    unsigned char unk_88;
    unsigned char mode;
    unsigned char unk_8A[2];
    float last;
};
static_assert(offsetof(IceParameters, record) == 8);
static_assert(offsetof(IceParameters, keySource) == 0x20);
static_assert(sizeof(IceAttachments) == 0x14);
static_assert(offsetof(IceAttachments, head) == 8);
static_assert(offsetof(IceCameraOutputs, first) == 0x78);
static_assert(offsetof(IceCameraOutputs, sumBits) == 0x80);
static_assert(offsetof(IceCameraOutputs, mode) == 0x89);
static_assert(sizeof(IceCameraOutputs) == 0x90);
volatile IceCameraOutputs* Camera(CDActionIce* self) {
    return static_cast<volatile IceCameraOutputs*>(Fields(self)->camera);
}
struct Construction {
    CDActionIce* self;
    const volatile IceConstructionArguments* arguments;
    volatile int stage;
    void* volatile raw;
};
struct Destruction { CDActionIce* self; volatile int stage; };
static_assert(offsetof(Construction, stage) == 8);
static_assert(offsetof(Construction, raw) == 12);
static_assert(offsetof(Destruction, stage) == 4);

// Pending Add2 exists before arm0 and the base-interface stores.
__attribute__((naked,noipa)) void NFS_STDCALL InitializeHolder([[maybe_unused]] Construction*) {
    asm volatile("movl 4(%esp),%eax\n\tmovl (%eax),%ecx\n\tleal 0x18(%ecx),%edx\n\t"
        "pushl %edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl $" NFS_ASM_CODE(4204576) "\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl $0,8(%eax)\n\tmovl $" NFS_ASM_AT(sharedUnitAndBaseInterface, +0x4, 0x00890970) ",(%edx)\n\t"
        "addl $4,%ecx\n\tmovl %ecx,4(%edx)\n\t"
        "call " NFS_ASM_CODE(6125872) "\n\t.cfi_adjust_cfa_offset -8\n\tret $4");
}
// Queue4 precedes arm1 and both derived tables, as at 485742..5762.
__attribute__((naked,noipa)) void NFS_STDCALL InitializeQueue([[maybe_unused]] Construction*) {
    asm volatile("movl 4(%esp),%eax\n\tmovl (%eax),%ecx\n\t"
        "pushl $0\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl $" NFS_ASM_AT(rdata_00894CBC, +0x0, 0x00894cbc) "\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl $0x98c7a2f5\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl $0\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl $1,8(%eax)\n\tmovl $" NFS_ASM_AT(rdata_00894C84, +0x1c, 0x00894ca0) ",(%ecx)\n\t"
        "movl $" NFS_ASM_AT(rdata_00894C84, +0x0, 0x00894c84) ",0x18(%ecx)\n\taddl $0x20,%ecx\n\t"
        "call " NFS_ASM_CODE(6589872) "\n\t.cfi_adjust_cfa_offset -16\n\tret $4");
}
__attribute__((naked,noipa)) void NFS_STDCALL InitializeReference([[maybe_unused]] Construction*) {
    asm volatile("movl 4(%esp),%eax\n\tmovl (%eax),%ecx\n\t"
        "pushl $0\n\t.cfi_adjust_cfa_offset 4\n\tmovl $2,8(%eax)\n\t"
        "movl $0,0x2b0(%ecx)\n\tmovl $0,0x2b4(%ecx)\n\tmovl $0,0x2b8(%ecx)\n\t"
        "movl $" NFS_ASM_AT(sharedZeroSentinel, +0x0, 0x00890978) ",0x2bc(%ecx)\n\taddl $0x2c8,%ecx\n\t"
        "call " NFS_ASM_CODE(7891264) "\n\t.cfi_adjust_cfa_offset -4\n\tret $4");
}
// Sample actual S8 after reference construction; the two allocator words
// remain pending while arm3 and the initial target/car fields are published.
__attribute__((naked,noipa)) void* NFS_STDCALL AllocateAttachments([[maybe_unused]] Construction*) {
    asm volatile("movl 4(%esp),%eax\n\tmovl (%eax),%edx\n\tmovl 4(%eax),%ecx\n\t"
        "movl 4(%ecx),%ecx\n\tpushl $0\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl $0x14\n\t.cfi_adjust_cfa_offset 4\n\tmovl $3,8(%eax)\n\t"
        "movl %ecx,0x2d8(%edx)\n\tmovl $0,0x2e0(%edx)\n\tmovl $0,0x2e4(%edx)\n\t"
        "movb $0,0x2e8(%edx)\n\tmovl $" NFS_ASM_AT(fastMemoryPool, +0x0, 0x00925b30) ",%ecx\n\t"
        "call " NFS_ASM_CODE(6105552) "\n\t.cfi_adjust_cfa_offset -8\n\tret $4");
}
__attribute__((naked,noipa)) void NFS_STDCALL PublishAttachments([[maybe_unused]] Construction*) {
    asm volatile("movl 4(%esp),%eax\n\tmovl (%eax),%edx\n\tmovl 12(%eax),%ecx\n\t"
        "pushl 0x2d8(%edx)\n\t.cfi_adjust_cfa_offset 4\n\tmovl $3,8(%eax)\n\t"
        "movl %ecx,0x2dc(%edx)\n\tcall " NFS_ASM_CODE(7323520) "\n\t"
        ".cfi_adjust_cfa_offset -4\n\tret $4");
}
// Four name/copy words are cleaned only after both global byte stores and
// the fresh target read. Only the native Hash call arms destructor stage3.
__attribute__((naked,noipa)) void* NFS_STDCALL ResetShownName([[maybe_unused]] Destruction*) {
    asm volatile("pushl %esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "movl 8(%esp),%esi\n\tpushl $" NFS_ASM_AT(sharedZeroSentinel, +0x0, 0x00890978) "\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl $3,4(%esi)\n\tcall " NFS_ASM_CODE(4590576) "\n\t"
        "pushl $13\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl $" NFS_ASM_AT(sharedZeroSentinel, +0x0, 0x00890978) "\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl $" NFS_ASM_AT(iceManagerStorage, +0x0, 0x008ee320) "+0x64\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl %eax," NFS_ASM_AT(iceManagerStorage, +0x0, 0x008ee320) "+0x60\n\tcall " NFS_ASM_CODE(4590752) "\n\t"
        "movb $0," NFS_ASM_AT(iceManagerStorage, +0x0, 0x008ee320) "+0x71\n\tmovb $1," NFS_ASM_AT(data_008F9B28, +0x0, 0x008f9b28) "\n\t"
        "movl (%esi),%eax\n\tmovl 0x2d8(%eax),%eax\n\t"
        "addl $16,%esp\n\t.cfi_adjust_cfa_offset -16\n\t"
        "popl %esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\tret $4");
}
__attribute__((naked,noipa)) void NFS_STDCALL RemoveHolder([[maybe_unused]] Destruction*) {
    asm volatile("movl 4(%esp),%eax\n\tmovl (%eax),%ecx\n\tleal 0x18(%ecx),%edx\n\t"
        "movl $" NFS_ASM_AT(sharedUnitAndBaseInterface, +0x4, 0x00890970) ",(%edx)\n\tmovl 4(%edx),%ecx\n\t"
        "pushl %edx\n\t.cfi_adjust_cfa_offset 4\n\tmovl $0,4(%eax)\n\t"
        "call " NFS_ASM_CODE(6117968) "\n\t.cfi_adjust_cfa_offset -4\n\tret $4");
}

// The caller keeps X rounded, Y wide despite its FST32 side store, and Z
// wide until the matrix store. Constructor and update have different order.
__attribute__((naked,noipa)) void NFS_STDCALL PlaceConstructor(
    [[maybe_unused]] float*, [[maybe_unused]] const float*, [[maybe_unused]] float*) {
    asm volatile("movl 4(%esp),%eax\n\tmovl 8(%esp),%edx\n\tmovl 12(%esp),%ecx\n\t"
        "flds (%eax)\n\tfadds (%edx)\n\tfstps (%eax)\n\t"
        "flds 4(%eax)\n\tfadds 4(%edx)\n\tfsts 4(%eax)\n\t"
        "flds 8(%eax)\n\tfadds 8(%edx)\n\tflds (%eax)\n\tfchs\n\tfxch %st(1)\n\t"
        "fstps 0x30(%ecx)\n\tfstps 0x34(%ecx)\n\tfstps 0x38(%ecx)\n\tret $12");
}
__attribute__((naked,noipa)) void NFS_STDCALL PlaceUpdate(
    [[maybe_unused]] float*, [[maybe_unused]] const float*, [[maybe_unused]] float*) {
    asm volatile("movl 4(%esp),%eax\n\tmovl 8(%esp),%edx\n\tmovl 12(%esp),%ecx\n\t"
        "flds (%eax)\n\tfadds (%edx)\n\tfstps (%eax)\n\t"
        "flds 4(%eax)\n\tfadds 4(%edx)\n\tfsts 4(%eax)\n\t"
        "flds 8(%eax)\n\tfadds 8(%edx)\n\tfstps 0x30(%ecx)\n\t"
        "flds (%eax)\n\tfchs\n\tfstps 0x34(%ecx)\n\tfstps 0x38(%ecx)\n\tret $12");
}
// ST0 is popped only after reloading the current camera following the call.
__attribute__((naked,noipa)) void NFS_STDCALL PublishFloat(
    [[maybe_unused]] CDActionIce*, [[maybe_unused]] void*, [[maybe_unused]] unsigned,
    [[maybe_unused]] unsigned) {
    asm volatile("pushl %esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "pushl %edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-12\n\t"
        "movl 12(%esp),%esi\n\tmovl 16(%esp),%ecx\n\tmovl 20(%esp),%eax\n\t"
        "movl 24(%esp),%edi\n\tmovl (%ecx),%edx\n\tcall *(%edx,%eax)\n\t"
        "movl 0x2c0(%esi),%eax\n\tfstps (%eax,%edi)\n\t"
        "popl %edi\n\t.cfi_restore 7\n\t.cfi_adjust_cfa_offset -4\n\t"
        "popl %esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\tret $16");
}
__attribute__((naked,noipa)) bool NFS_STDCALL PositiveItem(
    [[maybe_unused]] void*, [[maybe_unused]] unsigned) {
    asm volatile("movl 4(%esp),%ecx\n\tmovl 8(%esp),%eax\n\tmovl (%ecx),%edx\n\t"
        "pushl %eax\n\t.cfi_adjust_cfa_offset 4\n\tcall *0x30(%edx)\n\t.cfi_adjust_cfa_offset -4\n\t"
        "fcomps " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\tfnstsw %ax\n\ttestb $0x41,%ah\n\t"
        "sete %al\n\tmovzbl %al,%eax\n\tret $8");
}
__attribute__((naked,noipa)) void NFS_STDCALL AddItem(
    [[maybe_unused]] void*, [[maybe_unused]] unsigned, [[maybe_unused]] float*) {
    asm volatile("pushl %esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "movl 8(%esp),%ecx\n\tmovl 12(%esp),%eax\n\tmovl 16(%esp),%esi\n\tmovl (%ecx),%edx\n\t"
        "pushl %eax\n\t.cfi_adjust_cfa_offset 4\n\tcall *0x30(%edx)\n\t.cfi_adjust_cfa_offset -4\n\t"
        "fadds (%esi)\n\tfstps (%esi)\n\t"
        "popl %esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\tret $12");
}
// A null step pointer is the constructor's literal zero. Update samples its
// original S4 only after the first outgoing word, before the second one.
__attribute__((naked,noipa)) void NFS_STDCALL RunCamera(
    [[maybe_unused]] CDActionIce*, [[maybe_unused]] const volatile unsigned*,
    [[maybe_unused]] float*) {
    asm volatile("pushl %esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "movl 8(%esp),%ecx\n\tmovl 12(%esp),%eax\n\tmovl 0x2d4(%ecx),%edx\n\t"
        "movl 0x2d0(%ecx),%esi\n\tpushl %edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "testl %eax,%eax\n\tjz 1f\n\tmovl (%eax),%eax\n\t1:\n\t"
        "pushl %esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl 0x2c0(%ecx),%ecx\n\tmovl 24(%esp),%edx\n\t"
        "pushl %edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %eax\n\t.cfi_adjust_cfa_offset 4\n\tcall " NFS_ASM_CODE(4641776) "\n\t"
        ".cfi_adjust_cfa_offset -16\n\tpopl %esi\n\t.cfi_restore 6\n\t"
        ".cfi_adjust_cfa_offset -4\n\tret $12");
}

void PlaceBoundCar(CDActionIce* self, float* matrix, bool construction) {
    using Query = void* NFS_THISCALL(void*);
    using Seat = void NFS_THISCALL(void*, float*, unsigned);
    void* const held = Fields(self)->car;
    if (held == nullptr) return;
    void* const found = Named<void* NFS_THISCALL(void*, unsigned)>(&stl::SortedFindValue8)(
        At<void*>(held, 4), CodeAddress(0x004039c0));
    if (found == nullptr) return;
    void* const fresh = Fields(self)->car;
    void* const carrier = Slot<Query>(fresh, 4)(fresh);
    void* const body = Slot<Query>(carrier, 0x54)(carrier);
    const void* const position = Slot<Query>(found, 0x3c)(found);
    float point[3];
    // The native position copy consists of raw DWORD loads/stores.
    for (unsigned i = 0; i != 3; ++i) At<unsigned>(point, i * 4) = At<unsigned>(const_cast<void*>(position), i * 4);
    Slot<Seat>(body, 0xa0)(body, point, 0);
    const float* const offset = static_cast<const float*>(Slot<Query>(body, 0x20)(body));
    if (construction) PlaceConstructor(point, offset, matrix);
    else PlaceUpdate(point, offset, matrix);
}

void UnwindConstruction(void*);
void ReleaseConstructionCredit(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    const int credit = state.stage;
    state.stage = credit >= 4 ? 3 : credit - 1;
    using Plain = void NFS_THISCALL(void*);
    switch (credit) {
    case 0: CodeAt<Plain>(0x004706d0)(state.self); break;
    case 1: CodeAt<Plain>(0x00468400)(Holder(state.self)); break;
    case 2: state.self->queue.Destroy(); break;
    case 3: state.self->reference.Destroy(); break;
    case 4: CodeAt<void(void*, unsigned)>(0x00468480)(state.raw, 0x14); break;
    case 5: ::nfs::memory::runtime::Release(state.raw); break;
    }
}
void UnwindConstruction(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    while (state.stage >= 0)
        platform::RunWithRuntimeCleanup(ReleaseConstructionCredit, UnwindConstruction, &state);
}
void ConstructBody(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    CDActionIce* const self = state.self;
    auto* const fields = Fields(self);
    CodeAt<void NFS_THISCALL(void*, void*)>(0x005d8660)(self->comList, nullptr);
    fields->table = NFS_AT(cameraDirectorActionDispatch);
    InitializeHolder(&state);
    fields->holderTable = NFS_AT(registeredInterfaceBaseDispatch);
    InitializeQueue(&state);
    InitializeReference(&state);
    state.raw = AllocateAttachments(&state);
    state.stage = 4;
    auto* const node = static_cast<volatile IceAttachments*>(state.raw);
    if (node != nullptr) {
        node->table = NFS_AT(attachmentObserverBaseDispatch);
        node->head = containers::NodeList::CreateSentinel(sizeof(containers::RingValueNode));
        node->size = 0;
        node->holder = Holder(self);
    }
    PublishAttachments(&state);

    auto* const parameters = static_cast<volatile IceParameters*>(state.arguments->parameters);
    void* const source = parameters->keySource;
    if (source != nullptr) {
        const void* const words = Slot<void* NFS_THISCALL(void*)>(source, 0xc)(source);
        fields->keyText = At<const char*>(const_cast<void*>(words), 0xc);
        fields->keyLow = At<unsigned>(const_cast<void*>(words));
        fields->keyHigh = At<unsigned>(const_cast<void*>(words), 4);
        fields->key = At<unsigned>(const_cast<void*>(words), 8);
    }

    void* camera = ::nfs::memory::runtime::Allocate(0x90);
    if (camera != nullptr) camera = Named<void* NFS_THISCALL(void*)>(&straight::ResetIdentity_46d500)(camera);
    fields->camera = camera;
    self->AcquireCar();
    void* const frame = self->reference.record;
    if (frame != nullptr) {
        alignas(16) float matrix[16];
        Named<void(void*, const void*)>(&math::CopyMatrix4x4_444fe0)(matrix, frame);
        PlaceBoundCar(self, matrix, true);
        RunCamera(self, nullptr, matrix);
    }

    state.raw = ::nfs::memory::runtime::Allocate(0x130);
    state.stage = 5;
    void* director = nullptr;
    if (state.raw != nullptr) {
        auto* const actual = static_cast<volatile IceParameters*>(state.arguments->parameters);
        void* const record = actual->record;
        void* const currentCamera = fields->camera;
        director = CodeAt<void* NFS_THISCALL(void*, void*, void*)>(0x004846c0)(
            state.raw, record, currentCamera);
    }
    fields->director = director;
    state.stage = -1;
}

void UnwindDestruction(void*);
void ReleaseDestructionCredit(void* payload) {
    auto& state = *static_cast<Destruction*>(payload);
    const int credit = state.stage--;
    using Plain = void NFS_THISCALL(void*);
    switch (credit) {
    case 0: CodeAt<Plain>(0x004706d0)(state.self); break;
    case 1: CodeAt<Plain>(0x00468400)(state.self != nullptr ? Holder(state.self) : nullptr); break;
    case 2: state.self->queue.Destroy(); break;
    case 3: state.self->reference.Destroy(); break;
    }
}
void UnwindDestruction(void* payload) {
    auto& state = *static_cast<Destruction*>(payload);
    while (state.stage >= 0)
        platform::RunWithRuntimeCleanup(ReleaseDestructionCredit, UnwindDestruction, &state);
}
void DestroyBody(void* payload) {
    auto& state = *static_cast<Destruction*>(payload);
    CDActionIce* const self = state.self;
    auto* const fields = Fields(self);
    using One = void NFS_THISCALL(void*, void*);
    using Flag = void NFS_THISCALL(void*, unsigned);
    fields->table = ::nfs::camera::interface_tables::kIce.Address();
    fields->holderTable = ::nfs::camera::interface_tables::kIceHolder.Address();
    void* const target = ResetShownName(&state);
    if (target != nullptr) CodeAt<One>(0x006fc060)(fields->attachments, target);
    void* const car = fields->car;
    if (car != nullptr) {
        Slot<One>(Holder(self), 8)(Holder(self), car);
        fields->car = nullptr;
    }
    self->reference.Rebind(0);
    void* const director = fields->director;
    if (director != nullptr) Slot<Flag>(director, 4)(director, 1);
    ::nfs::memory::runtime::Release(fields->camera);
    void* const attachments = fields->attachments;
    if (attachments != nullptr) Slot<Flag>(attachments, 0)(attachments, 1);
    state.stage = 2;
    self->reference.Destroy();
    state.stage = 1;
    self->queue.Destroy();
    RemoveHolder(&state);
    state.stage = -1;
    fields->table = NFS_AT(cameraDirectorActionDispatch);
    ::nfs::stl::ReleaseFastEightByteVectorStorage(self->comList);
}

void DrainActions(CDActionIce* self) {
    while (!self->queue.IsEmpty()) {
        const auto* const action = self->queue.GetAction();
        if (action != nullptr && At<unsigned>(const_cast<message::ActionQueue::Slot*>(action)) == 0x15 &&
            NFS_OBJ(bss_00911039) != 0) {
            NFS_OBJ(bss_00911039) = 0;
            Fields(self)->keyEnabled = 1;
        }
        self->queue.Advance();
    }
}
void PublishCarOutputs(CDActionIce* self) {
    At<unsigned>(Fields(self)->camera, 0x84) = 0;
    void* car = Fields(self)->car;
    if (car != nullptr) PublishFloat(self, car, 0xb0, 0x84);
    At<unsigned>(Fields(self)->camera, 0x78) = 0;
    Camera(self)->mode = 0;
    At<unsigned>(Fields(self)->camera, 0x8c) = 0;
    car = Fields(self)->car;
    if (car != nullptr) {
        void* const outer = Named<void* NFS_THISCALL(void*, unsigned)>(&stl::SortedFindValue8)(
            At<void*>(car, 4), CodeAddress(0x00402830));
        if (outer != nullptr) {
            void* const inner = Named<void* NFS_THISCALL(void*, unsigned)>(&stl::SortedFindValue8)(
                At<void*>(outer, 4), CodeAddress(0x00404020));
            if (inner != nullptr) {
                PublishFloat(self, inner, 4, 0x78);
                const unsigned char mode = Slot<unsigned char NFS_THISCALL(void*)>(inner, 0x20)(inner);
                Camera(self)->mode = mode;
                PublishFloat(self, inner, 0x1c, 0x8c);
            }
        }
    }

    float sum = 0.0f;
    car = Fields(self)->car;
    if (car != nullptr) {
        void* const list = Named<void* NFS_THISCALL(void*, unsigned)>(&stl::SortedFindValue8)(
            At<void*>(car, 4), CodeAddress(0x00404040));
        using Count = unsigned NFS_THISCALL(void*);
        if (list != nullptr && Slot<Count>(list, 8)(list) != 0) {
            unsigned index = 0;
            do {
                if (PositiveItem(list, index)) AddItem(list, index, &sum);
                ++index;
            } while (index < Slot<Count>(list, 8)(list));
        }
    }
    unsigned bits;
    __builtin_memcpy(&bits, &sum, sizeof(bits));
    Camera(self)->sumBits = bits;
}
}  // namespace

CDActionIce* CDActionIce::ConstructArguments(CDActionIce* self,
    const volatile IceConstructionArguments& arguments) {
    Construction state{self, &arguments, -1, nullptr};
    platform::RunWithRuntimeCleanup(ConstructBody, UnwindConstruction, &state);
    return self;
}
void CDActionIce::Destroy() {
    Destruction state{this, -1};
    platform::RunWithRuntimeCleanup(DestroyBody, UnwindDestruction, &state);
}
void CDActionIce::UpdateArgument(const volatile unsigned& stepCell) {
    DrainActions(this);
    auto* const fields = Fields(this);
    if (fields->target == nullptr) {
        void* const car = fields->car;
        if (car != nullptr) {
            using Release = void NFS_THISCALL(void*, void*);
            Slot<Release>(Holder(this), 8)(Holder(this), car);
            fields->car = nullptr;
        }
        reference.Rebind(0);
        return;
    }
    AcquireCar();
    void* const frame = reference.record;
    if (frame == nullptr) return;
    alignas(16) float matrix[16];
    Named<void(void*, const void*)>(&math::CopyMatrix4x4_444fe0)(matrix, frame);
    PlaceBoundCar(this, matrix, false);
    PublishCarOutputs(this);
    RunCamera(this, &stepCell, matrix);
    if (NFS_OBJ(iceManagerStorage, .field_28) <= 0 && Global<unsigned char>(NFS_AT(bss_0091103A)) != 0)
        reinterpret_cast<ICEManager*>(NFS_AT(iceManagerStorage))->RenewHeldTrack();
}
void CDActionIce::AcquireCar() {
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
        reference.Rebind(0);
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
    void* result;
    if (Named<unsigned char NFS_THISCALL(void*, void**)>(&::nfs::sim::RegisteredInterface::FindNative<::nfs::sim::RegisteredInterface::Kind::Transmission>)(fields->car, &result) != 0)
        PublishFloat(this, result, 0x1c, 0x74);
    if (Named<unsigned char NFS_THISCALL(void*, void**)>(&::nfs::sim::RegisteredInterface::FindNative<::nfs::sim::RegisteredInterface::Kind::Suspension>)(fields->car, &result) != 0) {
        const int value = Slot<int NFS_THISCALL(void*)>(result, 8)(result);
        Camera(this)->active = value != 0;
    }
}
world::WorldConnectionReference* CDActionIce::DropBindings(void* candidate) {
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
    if (!secondMatches) return nullptr;
    if (fields->car != nullptr) fields->car = nullptr;
    return &reference;
}
void* CDActionIce::GetMover() const { return static_cast<const volatile CDActionIce*>(this)->director; }

extern "C" CDActionIce* NFS_THISCALL IceConstructArguments(CDActionIce* self,
    const volatile IceConstructionArguments& arguments) {
    return CDActionIce::ConstructArguments(self, arguments);
}
extern "C" void NFS_THISCALL IceUpdateArgument(CDActionIce* self, const volatile unsigned& step) {
    self->UpdateArgument(step);
}
extern "C" world::WorldConnectionReference* NFS_THISCALL IceDropBindings(CDActionIce* self, void* candidate) {
    return self->DropBindings(candidate);
}

unsigned NFS_THISCALL CDActionIceAttachmentListEntry(const void* holder) {
    static_assert(offsetof(CDActionIce, attachments) -
        offsetof(CDActionIce, holderTable) == 0x2c4);
    static_assert(offsetof(IceAttachments, unk_04) == 4);
    const auto* action = reinterpret_cast<const CDActionIce*>(
        static_cast<const unsigned char*>(holder) - offsetof(CDActionIce, holderTable));
    return reinterpret_cast<unsigned>(action->attachments) + offsetof(IceAttachments, unk_04);
}
}  // namespace nfs::camera

NFS_BIND_CODE(0x00473f30, nfs::camera::CDActionIceAttachmentListEntry);
NFS_DIAGNOSTIC_CODE(0x00473f30, nfs::camera::CDActionIceAttachmentListEntry);
