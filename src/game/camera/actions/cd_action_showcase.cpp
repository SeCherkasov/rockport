#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "core/original_data/shared/camera_support_tables.h"
#include "game/memory/pools/fast_memory.h"
#include "game/attrib/legacy/cameraanchor.h"
#include "game/camera/original_data/interface_tables.h"
#include "game/stl/vectors/releasevectorstorage.h"
#include "game/memory/runtime_memory.h"
#include "game/camera/actions/cd_action_showcase.h"
#include "game/containers/linked_list.h"
#include "core/hook.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::math {
void CopyMatrix4x4_444fe0(void*, const void*);
}
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void*, unsigned);
}
namespace nfs::camera {
namespace {
template<class T> volatile T& At(void* object, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset);
}
template<class Fn> Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(At<void*>(object), offset);
}
volatile CDActionShowcase* Fields(CDActionShowcase* self) { return self; }
void* Holder(CDActionShowcase* self) { return reinterpret_cast<unsigned char*>(self) + 0x18; }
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
    CDActionShowcase* self;
    const volatile ShowcaseConstructionArguments* arguments;
    volatile int stage;
    void* volatile raw;
};
struct Destruction { CDActionShowcase* self; volatile int stage; };
static_assert(offsetof(Construction, stage) == 8);
static_assert(offsetof(Construction, raw) == 12);
static_assert(offsetof(Destruction, stage) == 4);

// Add's two outgoing words precede arm0 and interface/list publication.
__attribute__((naked,noipa)) void NFS_STDCALL InitializeHolder([[maybe_unused]] Construction*) {
    asm volatile("movl 4(%esp),%eax\n\tmovl (%eax),%ecx\n\tleal 0x18(%ecx),%edx\n\t"
        "pushl %edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl $" NFS_ASM_CODE(4204576) "\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl $0,8(%eax)\n\tmovl $" NFS_ASM_AT(sharedUnitAndBaseInterface, +0x4, 0x00890970) ",(%edx)\n\t"
        "addl $4,%ecx\n\tmovl %ecx,4(%edx)\n\t"
        "call " NFS_ASM_CODE(6125872) "\n\t.cfi_adjust_cfa_offset -8\n\tret $4");
}
__attribute__((naked,noipa)) void NFS_STDCALL InitializeReference([[maybe_unused]] Construction*) {
    asm volatile("movl 4(%esp),%eax\n\tmovl (%eax),%ecx\n\t"
        "pushl $0\n\t.cfi_adjust_cfa_offset 4\n\tmovl $1,8(%eax)\n\t"
        "movl $" NFS_ASM_AT(rdata_00894C34, +0x0, 0x00894c34) "+0x20,(%ecx)\n\t"
        "movl $" NFS_ASM_AT(rdata_00894C34, +0x0, 0x00894c34) "+4,0x18(%ecx)\n\taddl $0x28,%ecx\n\t"
        "call " NFS_ASM_CODE(7891264) "\n\t.cfi_adjust_cfa_offset -4\n\tret $4");
}
// Actual S8/S4 are sampled after reference construction. Both allocation
// words are pending before arm2 and the saved record store.
__attribute__((naked,noipa)) void* NFS_STDCALL AllocateAttachments([[maybe_unused]] Construction*) {
    asm volatile("pushl %esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "movl 8(%esp),%eax\n\tmovl (%eax),%edx\n\tmovl 4(%eax),%ecx\n\t"
        "movl 4(%ecx),%esi\n\tmovl (%ecx),%ecx\n\tmovl %esi,0x38(%edx)\n\t"
        "movl $0,0x40(%edx)\n\tmovl 8(%ecx),%ecx\n\t"
        "pushl $0\n\t.cfi_adjust_cfa_offset 4\n\tpushl $0x14\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl $2,8(%eax)\n\tmovl %ecx,0x44(%edx)\n\tmovl $" NFS_ASM_AT(fastMemoryPool, +0x0, 0x00925b30) ",%ecx\n\t"
        "call " NFS_ASM_CODE(6105552) "\n\t.cfi_adjust_cfa_offset -8\n\t"
        "popl %esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\tret $4");
}
__attribute__((naked,noipa)) void NFS_STDCALL PublishAttachments([[maybe_unused]] Construction*) {
    asm volatile("movl 4(%esp),%eax\n\tmovl (%eax),%edx\n\tmovl 12(%eax),%ecx\n\t"
        "pushl 0x38(%edx)\n\t.cfi_adjust_cfa_offset 4\n\tmovl $2,8(%eax)\n\t"
        "movl %ecx,0x3c(%edx)\n\tcall " NFS_ASM_CODE(7323520) "\n\t"
        ".cfi_adjust_cfa_offset -4\n\tret $4");
}
// Retain full EAX from the side callback; the native packet does not
// truncate its answer to the older provider declaration's bool type.
__attribute__((naked,noipa)) void* NFS_STDCALL MakeDirector(
    [[maybe_unused]] Construction*, [[maybe_unused]] void* record) {
    asm volatile("pushl %esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "pushl %edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-12\n\t"
        "movl 12(%esp),%esi\n\tmovl 16(%esp),%edi\n\tcall " NFS_ASM_CODE(4695440) "\n\t"
        "movl (%esi),%edx\n\tmovl 0x24(%edx),%edx\n\tmovl 12(%esi),%ecx\n\t"
        "pushl %eax\n\t.cfi_adjust_cfa_offset 4\n\tpushl %edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %edi\n\t.cfi_adjust_cfa_offset 4\n\tcall " NFS_ASM_CODE(4697888) "\n\t"
        ".cfi_adjust_cfa_offset -12\n\tpopl %edi\n\t.cfi_restore 7\n\t.cfi_adjust_cfa_offset -4\n\t"
        "popl %esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\tret $8");
}
__attribute__((naked,noipa)) void NFS_STDCALL RemoveHolder([[maybe_unused]] Destruction*) {
    asm volatile("movl 4(%esp),%eax\n\tmovl (%eax),%ecx\n\tleal 0x18(%ecx),%edx\n\t"
        "movl $" NFS_ASM_AT(sharedUnitAndBaseInterface, +0x4, 0x00890970) ",(%edx)\n\tmovl 4(%edx),%ecx\n\t"
        "pushl %edx\n\t.cfi_adjust_cfa_offset 4\n\tmovl $0,4(%eax)\n\t"
        "call " NFS_ASM_CODE(6117968) "\n\t.cfi_adjust_cfa_offset -4\n\tret $4");
}
// Hash's word remains pending until the current anchor has been loaded.
__attribute__((naked,noipa)) void NFS_STDCALL PublishModel(
    [[maybe_unused]] CDActionShowcase*, [[maybe_unused]] const char*) {
    asm volatile("pushl %esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "movl 8(%esp),%esi\n\tpushl 12(%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call " NFS_ASM_CODE(4590576) "\n\tmovl 0x24(%esi),%ecx\n\t"
        "addl $4,%esp\n\t.cfi_adjust_cfa_offset -4\n\tpushl %eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call " NFS_ASM_CODE(4658032) "\n\t.cfi_adjust_cfa_offset -4\n\t"
        "movl 0x24(%esi),%eax\n\tmovl 0x28(%esi),%edx\n\tmovl %edx,0x94(%eax)\n\t"
        "popl %esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\tret $8");
}
// Update clears X only after the flag word has become outgoing.
__attribute__((naked,noipa)) void NFS_STDCALL SeatForUpdate(
    [[maybe_unused]] void*, [[maybe_unused]] float*) {
    asm volatile("movl 4(%esp),%ecx\n\tmovl 8(%esp),%eax\n\t"
        "pushl $0\n\t.cfi_adjust_cfa_offset 4\n\tmovl $0,(%eax)\n\tmovl (%ecx),%edx\n\t"
        "pushl %eax\n\t.cfi_adjust_cfa_offset 4\n\tcall *0xa0(%edx)\n\t"
        ".cfi_adjust_cfa_offset -8\n\tret $8");
}
// X is rounded before reload; Y's side store leaves wide ST0 live.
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
// Null step is the constructor's literal zero. Update dereferences the
// borrowed original S4 after PUSH reference+34, before PUSH reference+30.
__attribute__((naked,noipa)) void NFS_STDCALL SubmitPlacement(
    [[maybe_unused]] CDActionShowcase*, [[maybe_unused]] const volatile unsigned*,
    [[maybe_unused]] float*) {
    asm volatile("pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "movl 8(%%esp),%%ecx\n\tmovl 12(%%esp),%%eax\n\tmovl 0x34(%%ecx),%%edx\n\t"
        "movl 0x30(%%ecx),%%esi\n\tpushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "testl %%eax,%%eax\n\tjz 1f\n\tmovl (%%eax),%%eax\n\t1:\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\tmovl 0x24(%%ecx),%%ecx\n\tmovl 24(%%esp),%%edx\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[updateRange]\n\t.cfi_adjust_cfa_offset -16\n\t"
        "popl %%esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\tret $12" : : [updateRange] "i"(&attrib::CameraAnchor::UpdateRange));
}

void PlaceBoundCar(CDActionShowcase* self, float* matrix, bool construction) {
    using Query = void* NFS_THISCALL(void*);
    void* const held = Fields(self)->car;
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
    if (construction) PlaceConstructor(point, offset, matrix);
    else PlaceUpdate(point, offset, matrix);
}

void UnwindConstruction(void*);
void ReleaseConstructionCredit(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    const int credit = state.stage;
    state.stage = credit >= 3 ? 2 : credit - 1;
    using Plain = void NFS_THISCALL(void*);
    switch (credit) {
    case 0: CodeAt<Plain>(0x004706d0)(state.self); break;
    case 1: CodeAt<Plain>(0x00468400)(Holder(state.self)); break;
    case 2: state.self->reference.Destroy(); break;
    case 3: CodeAt<void(void*, unsigned)>(0x00468480)(state.raw, 0x14); break;
    case 4: ::nfs::memory::runtime::Release(state.raw); break;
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
    CDActionShowcase* const self = state.self;
    auto* const fields = Fields(self);
    CodeAt<void NFS_THISCALL(void*, void*)>(0x005d8660)(self->comList, nullptr);
    fields->table = NFS_AT(cameraDirectorActionDispatch);
    InitializeHolder(&state);
    fields->holderTable = NFS_AT(registeredInterfaceBaseDispatch);
    InitializeReference(&state);
    state.raw = AllocateAttachments(&state);
    state.stage = 3;
    auto* const node = static_cast<volatile Attachments*>(state.raw);
    if (node != nullptr) {
        node->table = NFS_AT(attachmentObserverBaseDispatch);
        node->head = containers::NodeList::CreateSentinel(sizeof(containers::RingValueNode));
        node->size = 0;
        node->holder = Holder(self);
    }
    PublishAttachments(&state);
    state.raw = ::nfs::memory::runtime::Allocate(0x120);
    state.stage = 4;
    void* anchor = nullptr;
    if (state.raw != nullptr) anchor = CodeAt<void* NFS_THISCALL(void*, unsigned)>(0x004716a0)(state.raw, 0);
    state.stage = 2;
    fields->anchor = anchor;
    self->AcquireCar();
    void* const frame = self->reference.record;
    if (frame != nullptr) {
        alignas(16) float matrix[16];
        Named<void(void*, const void*)>(&math::CopyMatrix4x4_444fe0)(matrix, frame);
        PlaceBoundCar(self, matrix, true);
        SubmitPlacement(self, nullptr, matrix);
    }
    state.raw = ::nfs::memory::runtime::Allocate(0xf0);
    state.stage = 5;
    void* director = nullptr;
    if (state.raw != nullptr) {
        auto* const actual = static_cast<volatile Parameters*>(state.arguments->parameters);
        void* const record = actual->record;
        director = MakeDirector(&state, record);
    }
    fields->director = director;
    void* const directorTable = At<void*>(director);
    state.stage = 2;
    using DirectorFn = void NFS_THISCALL(void*);
    At<DirectorFn*>(directorTable, 0x34)(director);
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
    case 2: state.self->reference.Destroy(); break;
    }
}
void UnwindDestruction(void* payload) {
    auto& state = *static_cast<Destruction*>(payload);
    while (state.stage >= 0)
        platform::RunWithRuntimeCleanup(ReleaseDestructionCredit, UnwindDestruction, &state);
}
void DestroyBody(void* payload) {
    auto& state = *static_cast<Destruction*>(payload);
    CDActionShowcase* const self = state.self;
    auto* const fields = Fields(self);
    using One = void NFS_THISCALL(void*, void*);
    using Flag = void NFS_THISCALL(void*, unsigned);
    fields->table = ::nfs::camera::interface_tables::kShowcase.Address();
    fields->holderTable = ::nfs::camera::interface_tables::kShowcaseHolder.Address();
    void* const target = fields->target;
    state.stage = 2;
    if (target != nullptr) CodeAt<One>(0x006fc060)(fields->attachments, target);
    void* const car = fields->car;
    if (car != nullptr) CodeAt<One>(0x006fc060)(fields->attachments, car);
    void* const director = fields->director;
    if (director != nullptr) Slot<Flag>(director, 4)(director, 1);
    void* const anchor = fields->anchor;
    if (anchor != nullptr) {
        static_cast<attrib::CameraAnchor*>(anchor)->Destroy();
        ::nfs::memory::runtime::Release(anchor);
    }
    void* const attachments = fields->attachments;
    if (attachments != nullptr) Slot<Flag>(attachments, 0)(attachments, 1);
    state.stage = 1;
    self->reference.Destroy();
    RemoveHolder(&state);
    state.stage = -1;
    fields->table = NFS_AT(cameraDirectorActionDispatch);
    ::nfs::stl::ReleaseFastEightByteVectorStorage(self->comList);
}
}  // namespace

CDActionShowcase* CDActionShowcase::ConstructArguments(CDActionShowcase* self,
    const volatile ShowcaseConstructionArguments& arguments) {
    Construction state{self, &arguments, -1, nullptr};
    platform::RunWithRuntimeCleanup(ConstructBody, UnwindConstruction, &state);
    return self;
}
void CDActionShowcase::Destroy() {
    Destruction state{this, -1};
    platform::RunWithRuntimeCleanup(DestroyBody, UnwindDestruction, &state);
}
void CDActionShowcase::UpdateArgument(const volatile unsigned& stepCell) {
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
    Named<void(void*, const void*)>(&math::CopyMatrix4x4_444fe0)(matrix, frame);
    PlaceBoundCar(this, matrix, false);
    SubmitPlacement(this, &stepCell, matrix);
}
void CDActionShowcase::AcquireCar() {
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
}
void CDActionShowcase::DropBindings(void* candidate) {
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
void* CDActionShowcase::GetMover() const {
    return static_cast<const volatile CDActionShowcase*>(this)->director;
}
extern "C" CDActionShowcase* NFS_THISCALL ShowcaseConstructArguments(CDActionShowcase* self,
    const volatile ShowcaseConstructionArguments& arguments) {
    return CDActionShowcase::ConstructArguments(self, arguments);
}
extern "C" void NFS_THISCALL ShowcaseUpdateArgument(CDActionShowcase* self, const volatile unsigned& step) {
    self->UpdateArgument(step);
}
extern "C" void NFS_THISCALL ShowcaseDropBindings(CDActionShowcase* self, void* candidate) {
    self->DropBindings(candidate);
}
// Outward ABI fronts borrow original stack cells instead of private copies.
__attribute__((naked,noipa)) void NFS_THISCALL ShowcaseUpdate_473bb0(
    [[maybe_unused]] void*, [[maybe_unused]] unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\t.cfi_adjust_cfa_offset -4\n\tret $4"
        : : [body] "i"(&ShowcaseUpdateArgument));
}
__attribute__((naked,noipa)) void NFS_THISCALL ShowcaseDrop_473a40(
    [[maybe_unused]] void*, [[maybe_unused]] void*) {
    asm volatile("pushl 4(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\tsubl $0x18,%%ecx\n\t"
        "call %c[body]\n\t.cfi_adjust_cfa_offset -4\n\tret $4"
        : : [body] "i"(&ShowcaseDropBindings));
}

unsigned NFS_THISCALL CDActionShowcaseAttachmentListEntry(const void* holder) {
    static_assert(offsetof(CDActionShowcase, attachments) -
        offsetof(CDActionShowcase, holderTable) == 0x24);
    static_assert(offsetof(Attachments, unk_04) == 4);
    const auto* action = reinterpret_cast<const CDActionShowcase*>(
        static_cast<const unsigned char*>(holder) - offsetof(CDActionShowcase, holderTable));
    return reinterpret_cast<unsigned>(action->attachments) + offsetof(Attachments, unk_04);
}
}  // namespace nfs::camera

NFS_BIND_CODE(0x00473a20, nfs::camera::CDActionShowcaseAttachmentListEntry);
NFS_DIAGNOSTIC_CODE(0x00473a20, nfs::camera::CDActionShowcaseAttachmentListEntry);
NFS_BIND_CODE(0x00473bb0, nfs::camera::ShowcaseUpdate_473bb0);
NFS_DIAGNOSTIC_CODE(0x00473bb0, nfs::camera::ShowcaseUpdate_473bb0);
NFS_BIND_CODE(0x00473a40, nfs::camera::ShowcaseDrop_473a40);
NFS_DIAGNOSTIC_CODE(0x00473a40, nfs::camera::ShowcaseDrop_473a40);
