#include "core/original_data/shared/camera_support_tables.h"
#include "game/sim/object_index_storage.h"
#include "game/camera/original_data/interface_tables.h"
#include "game/camera/actions/camera_action_deletion_entries.h"
#include "game/memory/legacy/memory.h"
#include "game/attrib/legacy/cameraanchor.h"
#include "game/stl/vectors/releasevectorstorage.h"
#include "game/memory/runtime_memory.h"
#include "game/camera/actions/cd_action_debug_watch_car.h"
#include "game/camera/actions/camera_action_motion.h"
#include "game/camera/controllers/cubiccameramover.h"
#include "core/hook.h"
#include "platform/runtime_cleanup.h"
#include "game/camera/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl { void* FindPairByKey_5d51f0(const void*, const void*, unsigned); }
namespace nfs::str { unsigned Hash(const char*); }
namespace nfs::sweep06 { void NFS_THISCALL CameraAnchor_SetModel(void*, unsigned); }

namespace nfs::camera {
struct __attribute__((may_alias)) DebugWatchAnchor {
    unsigned char unk_00[0x94];
    unsigned volatile referenceId;
};
static_assert(offsetof(DebugWatchAnchor, referenceId) == 0x94);
namespace {
template<class T> volatile T& At(void* object, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(object) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
template<class Fn> Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(At<void*>(object), offset);
}
void* Part(CDActionDebugWatchCar* self, unsigned offset) {
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(self) + offset);
}
using Plain = void NFS_THISCALL(void*);
using Query = void* NFS_THISCALL(void*);
using Flag = void NFS_THISCALL(void*, unsigned);
struct __attribute__((may_alias)) Parameters {
    unsigned char unk_00[8];
    unsigned record;
    unsigned char unk_0c[0x14];
    void* source;
};
static_assert(offsetof(Parameters, source) == 0x20);
struct Construction {
    CDActionDebugWatchCar* self;
    volatile unsigned* argument;
    volatile int stage;
    Parameters* parameters;
};
struct Destruction { CDActionDebugWatchCar* self; volatile int stage; };
static_assert(offsetof(Construction, argument) == 4);
static_assert(offsetof(Construction, stage) == 8);
static_assert(offsetof(Destruction, stage) == 4);

// Native outgoing list word precedes arm0 and the holder constructor call.
__attribute__((naked,noipa)) void NFS_STDCALL InitializeHolder([[maybe_unused]] Construction*) {
    asm volatile("movl 4(%esp),%eax\n\tmovl (%eax),%edx\n\tleal 4(%edx),%ecx\n\t"
        "pushl %ecx\n\t.cfi_adjust_cfa_offset 4\n\tleal 0x18(%edx),%ecx\n\t"
        "movl $0,8(%eax)\n\tcall " NFS_ASM_CODE(4721760) "\n\t.cfi_adjust_cfa_offset -4\n\tret $4");
}
// Arm2 and derived tables are published with the zero already outgoing.
__attribute__((naked,noipa)) void NFS_STDCALL InitializeReference([[maybe_unused]] Construction*) {
    asm volatile("movl 4(%esp),%eax\n\tmovl (%eax),%ecx\n\t"
        "pushl $0\n\t.cfi_adjust_cfa_offset 4\n\tmovl $2,8(%eax)\n\t"
        "movl $" NFS_ASM_AT(rdata_00895238, +0x0, 0x00895238) "+0x10,(%ecx)\n\t"
        "movl $" NFS_ASM_AT(rdata_00895238, +0x0, 0x00895238) "+8,0x18(%ecx)\n\t"
        "movl $" NFS_ASM_AT(rdata_00895238, +0x0, 0x00895238) ",0x24(%ecx)\n\taddl $0x30,%ecx\n\t"
        "call " NFS_ASM_CODE(7891264) "\n\t.cfi_adjust_cfa_offset -4\n\tret $4");
}
// The allocation word precedes publication of the last copied setting.
__attribute__((naked,noipa)) void* NFS_STDCALL AllocateAnchor(
    [[maybe_unused]] CDActionDebugWatchCar*, [[maybe_unused]] unsigned) {
    asm volatile("movl 4(%esp),%edx\n\tmovl 8(%esp),%eax\n\t"
        "pushl $0x120\n\t.cfi_adjust_cfa_offset 4\n\tmovl %eax,0x48(%edx)\n\t"
        "call " NFS_ASM_CODE(6630096) "\n\taddl $4,%esp\n\t.cfi_adjust_cfa_offset -4\n\tret $8");
}
__attribute__((naked,noipa)) void* NFS_STDCALL PublishAnchorAndAllocateDirector(
    [[maybe_unused]] Construction*, [[maybe_unused]] void*) {
    asm volatile("movl 4(%esp),%edx\n\tmovl (%edx),%ecx\n\tmovl 8(%esp),%eax\n\t"
        "pushl $0xf0\n\t.cfi_adjust_cfa_offset 4\n\tmovl $3,8(%edx)\n\tmovl %eax,0x2c(%ecx)\n\t"
        "call " NFS_ASM_CODE(6630096) "\n\taddl $4,%esp\n\t.cfi_adjust_cfa_offset -4\n\tret $8");
}
// Preserve raw time bits and native field-read order without x87 conversion.
__attribute__((naked,noipa)) void NFS_STDCALL SubmitUpdate(
    [[maybe_unused]] CDActionDebugWatchCar*, [[maybe_unused]] const volatile unsigned*) {
    asm volatile("movl 4(%%esp),%%ecx\n\tmovl 0x3c(%%ecx),%%edx\n\t"
        "movl 0x38(%%ecx),%%eax\n\tmovl 0x34(%%ecx),%%ecx\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\tmovl 12(%%esp),%%edx\n\tmovl (%%edx),%%edx\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl 16(%%esp),%%ecx\n\tmovl 0x2c(%%ecx),%%ecx\n\tpushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[updateRange]\n\t.cfi_adjust_cfa_offset -16\n\tret $8" : : [updateRange] "i"(&attrib::CameraAnchor::UpdateRange));
}
// Destructor and invalid-key paths queue zero before clearing the watched key.
__attribute__((naked,noipa)) void NFS_STDCALL ClearHeldTarget([[maybe_unused]] CDActionDebugWatchCar*) {
    asm volatile("movl 4(%esp),%ecx\n\tpushl $0\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl $0,0x50(%ecx)\n\taddl $0x30,%ecx\n\t"
        "call " NFS_ASM_CODE(7891392) "\n\t.cfi_adjust_cfa_offset -4\n\tret $4");
}
// Hash's argument is still pending when the current anchor is sampled.
__attribute__((naked,noipa)) void NFS_STDCALL PublishModel(
    [[maybe_unused]] CDActionDebugWatchCar*, [[maybe_unused]] const char*) {
    asm volatile("pushl %esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "movl 8(%esp),%esi\n\tpushl 12(%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call " NFS_ASM_CODE(4590576) "\n\tmovl 0x2c(%esi),%ecx\n\t"
        "addl $4,%esp\n\t.cfi_adjust_cfa_offset -4\n\tpushl %eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call " NFS_ASM_CODE(4658032) "\n\t.cfi_adjust_cfa_offset -4\n\t"
        "popl %esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\tret $8");
}
void UnwindConstruction(void*);
void ReleaseConstructionCredit(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    const int credit = state.stage;
    state.stage = credit >= 4 ? 3 : credit - 1;
    switch (credit) {
    case 0: CodeAt<Plain>(0x004706d0)(state.self); break;
    case 1: CodeAt<Plain>(0x00480c30)(Part(state.self, 0x18)); break;
    case 2:
        CameraActionMotionState::Destroy(reinterpret_cast<CameraActionMotionState*>(
            Part(state.self, 0x24)));
        break;
    case 3: state.self->reference.Destroy(); break;
    case 4: ::nfs::memory::runtime::Release(reinterpret_cast<void*>(*state.argument)); break;
    case 5: ::nfs::memory::runtime::Release(reinterpret_cast<void*>(*state.argument)); break;
    }
}
void UnwindConstruction(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    while (state.stage >= 0)
        platform::RunWithRuntimeCleanup(ReleaseConstructionCredit, UnwindConstruction, &state);
}
void ConstructBody(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    CDActionDebugWatchCar* const self = state.self;
    CodeAt<void* NFS_THISCALL(void*, unsigned)>(0x005d8660)(self->comList, 0);
    self->table = NFS_AT(cameraDirectorActionDispatch);
    InitializeHolder(&state);
    state.stage = 1;
    CodeAt<Plain>(0x0047b980)(Part(self, 0x28));
    self->pairTable = ::nfs::camera::interface_tables::kActionMotion.Address();
    InitializeReference(&state);
    // Native samples parameters only after base/reference construction, then
    // retains that pointer while its actual incoming cell becomes raw storage.
    state.parameters = reinterpret_cast<Parameters*>(*state.argument);
    self->settings[0] = 0;
    self->settings[1] = 0;
    self->settings[2] = 0;
    self->settings[3] = NFS_AT(sharedZeroSentinel);
    self->watchedKey = 0;
    void* const source = static_cast<volatile Parameters*>(state.parameters)->source;
    auto* const readSettings = Slot<const unsigned* NFS_THISCALL(void*)>(source, 0xc);
    state.stage = 3;
    auto* const words = static_cast<const volatile unsigned*>(readSettings(source));
    self->settings[3] = words[3];
    self->settings[0] = words[0];
    self->settings[1] = words[1];
    const unsigned finalSetting = words[2];
    void* const first = AllocateAnchor(self, finalSetting);
    *state.argument = reinterpret_cast<unsigned>(first);
    state.stage = 4;
    void* anchor = nullptr;
    if (first != nullptr)
        anchor = CodeAt<void* NFS_THISCALL(void*, unsigned)>(0x004716a0)(first, 0);
    void* const second = PublishAnchorAndAllocateDirector(&state, anchor);
    *state.argument = reinterpret_cast<unsigned>(second);
    state.stage = 5;
    void* director = nullptr;
    if (second != nullptr) {
        DebugWatchAnchor* const currentAnchor = self->anchor;
        const unsigned record = static_cast<volatile Parameters*>(state.parameters)->record;
        director = ConstructCubicCameraMover(
            static_cast<CubicCameraMover*>(second), record, currentAnchor, 3, 0, 0, 0, 1);
    }
    self->director = director;
    state.stage = -1;
}
void UnwindDestruction(void*);
void ReleaseDestructionCredit(void* payload) {
    auto& state = *static_cast<Destruction*>(payload);
    const int credit = state.stage--;
    switch (credit) {
    case 3: state.self->reference.Destroy(); break;
    case 2:
        CameraActionMotionState::Destroy(reinterpret_cast<CameraActionMotionState*>(
            state.self != nullptr ? Part(state.self, 0x24) : nullptr));
        break;
    case 1: CodeAt<Plain>(0x00480c30)(state.self != nullptr ? Part(state.self, 0x18) : nullptr); break;
    case 0: CodeAt<Plain>(0x004706d0)(state.self); break;
    }
}
void UnwindDestruction(void* payload) {
    auto& state = *static_cast<Destruction*>(payload);
    while (state.stage >= 0)
        platform::RunWithRuntimeCleanup(ReleaseDestructionCredit, UnwindDestruction, &state);
}
void DestroyBody(void* payload) {
    auto& state = *static_cast<Destruction*>(payload);
    CDActionDebugWatchCar* const self = state.self;
    self->table = NFS_AT(rdata_00895238, 0x10);
    self->holderTable = NFS_AT(rdata_00895238, 8);
    self->pairTable = NFS_AT(rdata_00895238);
    void* const held = self->reference.record;
    state.stage = 3;
    if (held != nullptr) ClearHeldTarget(self);
    void* const director = self->director;
    if (director != nullptr) Slot<Flag>(director, 4)(director, 1);
    DebugWatchAnchor* const anchor = self->anchor;
    if (anchor != nullptr) {
        reinterpret_cast<attrib::CameraAnchor*>(anchor)->Destroy();
        ::nfs::memory::runtime::Release(anchor);
    }
    state.stage = 2;
    self->reference.Destroy();
    self->pairTable = ::nfs::camera::interface_tables::kActionMotion.Address();
    CodeAt<Plain>(0x0047bdd0)(Part(self, 0x28));
    state.stage = 0;
    self->holderTable = ::nfs::camera::interface_tables::kDebugWatchCarHolder.Address();
    CodeAt<Plain>(0x0047bd50)(Part(self, 0x20));
    self->holderTable = NFS_AT(sharedUnitAndBaseInterface, 4);
    CodeAt<void NFS_THISCALL(void*, void*)>(0x005d5a50)(self->holderList, Part(self, 0x18));
    state.stage = -1;
    self->table = NFS_AT(cameraDirectorActionDispatch);
    ::nfs::stl::ReleaseFastEightByteVectorStorage(self->comList);
}
void* WatchFace(void* candidate) { return Slot<Query>(candidate, 4)(candidate); }
}  // namespace

CDActionDebugWatchCar* CDActionDebugWatchCar::ConstructArgument(
    CDActionDebugWatchCar* self, volatile unsigned& actualParameterCell) {
    Construction state{self, &actualParameterCell, -1, nullptr};
    platform::RunWithRuntimeCleanup(ConstructBody, UnwindConstruction, &state);
    return self;
}
namespace {
struct Factory {
    volatile unsigned* argument;
    Parameters* parameters;
    CDActionDebugWatchCar* result;
    bool allocated;
};
void UnwindFactory(void* payload) {
    auto& state = *static_cast<Factory*>(payload);
    if (state.allocated) {
        state.allocated = false;
        CodeAt<void(void*, unsigned)>(0x00467860)(reinterpret_cast<void*>(*state.argument), 0x58);
    }
}
void CreateBody(void* payload) {
    auto& state = *static_cast<Factory*>(payload);
    if (static_cast<volatile Parameters*>(state.parameters)->source == nullptr) return;
    void* const block = ::nfs::memory::FastMemAlloc(
        ::nfs::memory::kFastMem, 0x58, nullptr);
    *state.argument = reinterpret_cast<unsigned>(block);
    state.allocated = true;
    if (block == nullptr) return;
    state.result = ConstructDebugWatchCar(static_cast<CDActionDebugWatchCar*>(block),
        reinterpret_cast<unsigned>(state.parameters));
    state.allocated = false;
}
}  // namespace
CDActionDebugWatchCar* CDActionDebugWatchCar::CreateArgument(volatile unsigned& actualParameterCell) {
    Factory state{&actualParameterCell, reinterpret_cast<Parameters*>(actualParameterCell), nullptr, false};
    platform::RunWithRuntimeCleanup(CreateBody, UnwindFactory, &state);
    return state.result;
}
void CDActionDebugWatchCar::Destroy() {
    Destruction state{this, -1};
    platform::RunWithRuntimeCleanup(DestroyBody, UnwindDestruction, &state);
}
CDActionDebugWatchCar* CDActionDebugWatchCar::DeleteArgument(
    CDActionDebugWatchCar* self, const volatile unsigned& actualFlags) {
    self->Destroy();
    if ((actualFlags & 1) != 0 && self != nullptr)
        ::nfs::memory::FastMemFree(
            ::nfs::memory::kFastMem, self, 0x58, nullptr);
    return self;
}
void CDActionDebugWatchCar::ReleaseTarget() {
    if (reference.record == nullptr) return;
    watchedKey = 0;
    reference.Rebind(0);
}
void CDActionDebugWatchCar::AcquireTarget() {
    const unsigned key = watchedKey;
    void* found = nullptr;
    if (key != 0) {
        const unsigned count = Global<unsigned>(NFS_AT(bss_0092FEB0, 0xc));
        const unsigned begin = Global<unsigned>(NFS_AT(bss_0092FEB0, 4));
        found = stl::FindPairByKey_5d51f0(reinterpret_cast<void*>(begin),
            reinterpret_cast<void*>(begin + count * 8), key);
    }
    if ((found == nullptr || At<void*>(found, 4) == nullptr) && reference.record != nullptr) {
        ClearHeldTarget(this);
    }
    const int entry = Global<int>(NFS_AT(bss_00911058));
    if (entry < 0) return;
    const int list = Global<int>(NFS_AT(bss_0091105C));
    if (list >= 10 || list < 0) return;
    const unsigned listAddress = ::nfs::sim::ObjectIndexStorage::Address() + static_cast<unsigned>(list) * 0x60;
    const int count = Global<int>(listAddress + 0xc);
    if (count == 0) return;
    const unsigned begin = Global<unsigned>(listAddress + 4);
    void* const candidate = Global<void*>(begin + static_cast<unsigned>(entry % count) * 4);
    if (candidate == nullptr) return;
    void* const firstFace = WatchFace(candidate);
    const unsigned oldKey = watchedKey;
    asm volatile("" : : "r"(oldKey) : "memory");
    if (At<unsigned>(firstFace, 8) == oldKey) return;
    void* const face = WatchFace(candidate);
    void* const simulable = Slot<Query>(face, 0x70)(face);
    if (simulable == nullptr) return;
    ReleaseTarget();
    void* const info = Slot<Query>(candidate, 0x48)(candidate);
    void* const model = At<void*>(info, 8);
    const char* name = At<const char*>(model, 0x1c);
    if (name == nullptr) name = reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel));
    PublishModel(this, name);
    reference.Rebind(reinterpret_cast<unsigned>(simulable));
    watchedKey = At<unsigned>(WatchFace(candidate), 8);
}
void CDActionDebugWatchCar::UpdateArgument(const volatile unsigned& actualStep) {
    AcquireTarget();
    if (reference.record == nullptr) return;
    DebugWatchAnchor* const currentAnchor = anchor;
    currentAnchor->referenceId = reference.id;
    SubmitUpdate(this, &actualStep);
}
void* CDActionDebugWatchCar::GetMover() const { return director; }
void CDActionDebugWatchCar::Reset() {}

CDActionDebugWatchCar* __attribute__((noipa)) NFS_THISCALL ConstructDebugWatchCar(
    CDActionDebugWatchCar* self, unsigned parameters) {
    volatile unsigned* incoming;
    asm volatile("leal %1,%0" : "=r"(incoming) : "m"(parameters) : "memory");
    return CDActionDebugWatchCar::ConstructArgument(self, *incoming);
}
void NFS_THISCALL DestroyDebugWatchCar(CDActionDebugWatchCar* self) { self->Destroy(); }
void NFS_THISCALL UpdateDebugWatchCar(CDActionDebugWatchCar* self, unsigned step) {
    const volatile unsigned* incoming;
    asm volatile("leal %1,%0" : "=r"(incoming) : "m"(step) : "memory");
    self->UpdateArgument(*incoming);
}
void NFS_THISCALL AcquireDebugWatchTarget(CDActionDebugWatchCar* self) { self->AcquireTarget(); }
void NFS_THISCALL ReleaseDebugWatchTarget(CDActionDebugWatchCar* self) { self->ReleaseTarget(); }
CDActionDebugWatchCar* CreateDebugWatchCar(unsigned parameters) {
    volatile unsigned* incoming;
    asm volatile("leal %1,%0" : "=r"(incoming) : "m"(parameters) : "memory");
    return CDActionDebugWatchCar::CreateArgument(*incoming);
}
CDActionDebugWatchCar* NFS_THISCALL DeleteDebugWatchCar(
    CDActionDebugWatchCar* self, unsigned flags) {
    const volatile unsigned* incoming;
    asm volatile("leal %1,%0" : "=r"(incoming) : "m"(flags) : "memory");
    return CDActionDebugWatchCar::DeleteArgument(self, *incoming);
}
}  // namespace nfs::camera

NFS_BIND_CODE(0x00484550, nfs::camera::ConstructDebugWatchCar);
NFS_DIAGNOSTIC_CODE(0x00484550, nfs::camera::ConstructDebugWatchCar);
NFS_BIND_CODE(0x004819D0, nfs::camera::DestroyDebugWatchCar);
NFS_DIAGNOSTIC_CODE(0x004819D0, nfs::camera::DestroyDebugWatchCar);
NFS_BIND_CODE(0x00484690, nfs::camera::DeleteDebugWatchCar);
NFS_DIAGNOSTIC_CODE(0x00484690, nfs::camera::DeleteDebugWatchCar);
NFS_BIND_CODE(0x00485990, nfs::camera::CreateDebugWatchCar);
NFS_DIAGNOSTIC_CODE(0x00485990, nfs::camera::CreateDebugWatchCar);
NFS_BIND_CODE(0x0047A8B0, nfs::camera::AcquireDebugWatchTarget);
NFS_DIAGNOSTIC_CODE(0x0047A8B0, nfs::camera::AcquireDebugWatchTarget);
NFS_BIND_CODE(0x0047A9C0, nfs::camera::UpdateDebugWatchCar);
NFS_DIAGNOSTIC_CODE(0x0047A9C0, nfs::camera::UpdateDebugWatchCar);
NFS_BIND_CODE(0x0046AAA0, nfs::camera::ReleaseDebugWatchTarget);
NFS_DIAGNOSTIC_CODE(0x0046AAA0, nfs::camera::ReleaseDebugWatchTarget);

NFS_BIND_CODE(0x00481bb0, nfs::camera::DeleteCameraActionWithBorrowedFlags<0x18u, &nfs::camera::DeleteDebugWatchCar>);
NFS_DIAGNOSTIC_CODE(0x00481bb0, nfs::camera::DeleteCameraActionWithBorrowedFlags<0x18u, &nfs::camera::DeleteDebugWatchCar>);
NFS_BIND_CODE(0x00481bc0, nfs::camera::DeleteCameraActionWithBorrowedFlags<0x24u, &nfs::camera::DeleteDebugWatchCar>);
NFS_DIAGNOSTIC_CODE(0x00481bc0, nfs::camera::DeleteCameraActionWithBorrowedFlags<0x24u, &nfs::camera::DeleteDebugWatchCar>);
