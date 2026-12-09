#include "game/audio/state/vehicle_sound_registries.h"
#include "game/containers/policy_array.h"
#include "game/audio/state/audio_feature_gates.h"
#include "game/memory/legacy/memory.h"
#include "core/hook.h"
#include "game/memory/runtime_memory.h"
#include "game/audio/connections/heli_sound_connection_detail.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::audio {

void NFS_THISCALL __attribute__((force_align_arg_pointer))
UnregisterHeliSoundState(void* state) {
    auto* const entries = &HelicopterSoundRegistry();
    entries->RemoveValues(reinterpret_cast<unsigned>(state));
}

using namespace heliconnectiondetail;
namespace {
struct Construction {
    HeliSoundConn* self;
    volatile unsigned* incoming;
    void* parameters;
    attrib::CollectionHandle attributes;
    volatile int credit;
};

// 4CB0CE..E4: zero precedes credit1, table and state publications.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void InitializeReference(Construction& construction) {
    auto* self = construction.self;
    auto* credit = &construction.credit;
    auto* construct = CodeAt<ReferenceCtorFn>(0x00786940);
    const unsigned table = OwnTable();
    asm volatile("push $0\n\tmov %[credit],%%eax\n\tmovl $1,(%%eax)\n\t"
                 "mov %[table],%%eax\n\tmov %%eax,(%%esi)\n\tmovl $0,20(%%esi)\n\t"
                 "lea 24(%%esi),%%ecx\n\tcall *%[construct]"
      : "+S"(self)
      : [credit] "m"(credit), [table] "m"(table), [construct] "m"(construct)
      : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
void InitializeAttributes(Construction& construction, void* collection) {
    auto* credit = &construction.credit;
    auto* attributes = &construction.attributes;
    asm volatile("push $0\n\tpush $0\n\tpush %[collection]\n\t"
                 "mov %[credit],%%eax\n\tmovl $2,(%%eax)\n\t"
                 "mov %[attributes],%%ecx\n\tcall %P[initialize]"
      : : [collection] "m"(collection), [credit] "m"(credit), [attributes] "m"(attributes),
          [initialize] "i"(&attrib::HandleInit)
      : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
void BindReference(Construction& construction, unsigned owner) {
    auto* reference = &construction.self->reference;
    auto* credit = &construction.credit;
    auto* bind = CodeAt<ReferenceSetFn>(0x007869c0);
    asm volatile("push %[owner]\n\tmov %[credit],%%eax\n\tmovl $3,(%%eax)\n\t"
                 "mov %[reference],%%ecx\n\tcall *%[bind]"
      : : [owner] "m"(owner), [credit] "m"(credit), [reference] "m"(reference), [bind] "m"(bind)
      : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}


// Heli's two constructor words: world is held before the handle collection read.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void* ConstructState(void* block, void* description, attrib::CollectionHandle& attributes) {
    auto* handle = &attributes;
    void* result;
    asm volatile("mov %[description],%%eax\n\tmov 8(%%eax),%%edx\n\t"
                 "mov %[handle],%%ecx\n\tmov 4(%%ecx),%%ecx\n\t"
                 "push %%edx\n\tpush %%ecx\n\tmov %[block],%%ecx\n\tcall %P[construct]"
      : "=a"(result)
      : [block] "m"(block), [description] "m"(description), [handle] "m"(handle),
        [construct] "i"(&ConstructHeliState_4ca090)
      : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return result;
}

// Hash's cdecl name word remains under the allocation's size word.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void* AllocateState(const char* name) {
    auto* allocate = CodeAt<NewFn>(0x00652ad0);
    void* result;
    asm volatile("push %[name]\n\tcall %P[hash]\n\tpush $160\n\t"
                 "call *%[allocate]\n\tadd $8,%%esp"
      : "=a"(result)
      : [name] "m"(name), [hash] "i"(&str::Hash), [allocate] "m"(allocate)
      : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return result;
}

// Manager targets are loaded only with the held state already pending.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void AttachState(void* manager, void* state) {
    auto* held = state;
    asm volatile("mov %[manager],%%ecx\n\tmov (%%ecx),%%edx\n\tpush %%esi\n\t"
                 "call *12(%%edx)\n\ttest %%eax,%%eax\n\tjz 1f\n\t"
                 "mov (%%eax),%%edx\n\tpush %%esi\n\tmov %%eax,%%ecx\n\tcall *12(%%edx)\n\t1:"
      : "+S"(held) : [manager] "m"(manager)
      : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

void ConstructBody(void* payload) {
    auto& construction = *static_cast<Construction*>(payload);
    auto* const self = construction.self;
    sim::SimConnection::Initialize(self, construction.parameters);
    construction.credit = 0;
    CodeAt<MemberFn>(0x004c0c70)(Interior(self, 0x11));
    InitializeReference(construction);
    void* const description = reinterpret_cast<void*>(Word(construction.parameters, 4));
    InitializeAttributes(construction, reinterpret_cast<void*>(Word(description, 4)));
    BindReference(construction, Word(description, 8));
    void* value = construction.attributes.ValuePointer(0x9047c9e0, 0);
    if (value == nullptr) value = attrib::DefaultValuePtr(16);
    const char* name = reinterpret_cast<const char*>(Word(value, 12));
    if (name == nullptr) name = reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel));
    void* const block = AllocateState(name);
    // 4CB14F: allocation replaces the physical incoming parameter cell.
    *construction.incoming = reinterpret_cast<unsigned>(block);
    construction.credit = 4;
    void* const state = block == nullptr ? nullptr : ConstructState(block, description, construction.attributes);
    self->state = state;
    const unsigned mixer = Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().masterMask));
    construction.credit = 3;
    if (mixer != 0)
        AttachState(reinterpret_cast<void*>(NFS_OBJ(bss_00911F8C)), state);
    At<unsigned char>(self->state, 0x94) = 0;
    construction.credit = 2;
    construction.attributes.Release();
    construction.credit = -1;
}
// 86C1E6: read the physical allocation cell with name and zero pending.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void ReleaseFailedState(volatile unsigned* incoming) {
    const char* name = reinterpret_cast<const char*>(NFS_AT(rdata_00897750));
    auto* release = &::nfs::memory::runtime::Release;
    asm volatile("push $0\n\tpush %[name]\n\tmov %[incoming],%%eax\n\t"
                 "push (%%eax)\n\tcall *%[release]\n\tadd $12,%%esp"
      : : [incoming] "m"(incoming), [name] "m"(name), [release] "m"(release)
      : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

void UnwindConstruction(void* payload) {
    auto& c = *static_cast<Construction*>(payload);
    if (c.credit == 4) {
        c.credit = 3;
        ReleaseFailedState(c.incoming);
    }
    if (c.credit >= 3) { c.credit = 2; c.attributes.Release(); }
    if (c.credit >= 2) { c.credit = 1; ReleaseReference(&c.self->reference); }
    if (c.credit >= 1) { c.credit = 0; UnregisterMember(Interior(c.self, 0x11)); }
    if (c.credit >= 0) { c.credit = -1; c.self->base.Destroy(); }
}

struct Destruction { HeliSoundConn* self; void* heldState; volatile int credit; };
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void ClearReference(Destruction& destruction) {
    auto* reference = &destruction.self->reference;
    auto* credit = &destruction.credit;
    auto* bind = CodeAt<ReferenceSetFn>(0x007869c0);
    asm volatile("push $0\n\tmov %[credit],%%eax\n\tmovl $2,(%%eax)\n\t"
                 "mov %[reference],%%ecx\n\tcall *%[bind]"
      : : [credit] "m"(credit), [reference] "m"(reference), [bind] "m"(bind)
      : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

void DestroyBody(void* payload) {
    auto& d = *static_cast<Destruction*>(payload);
    auto* const self = d.self;
    self->base.vtable = OwnTable();
    ClearReference(d);
    if (NFS_OBJ(bss_00911FA8, .field_00) != nullptr) {
        const unsigned mixer = Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().masterMask));
        void* const state = self->state;
        if (mixer != 0) {
            void* const found = FindNodeByKey_4d96b0(
                reinterpret_cast<void*>(NFS_OBJ(bss_00911F8C)), state);
            if (found != nullptr) {
                void* const table = reinterpret_cast<void*>(Word(found));
                reinterpret_cast<MemberFn*>(Word(table, 0x1c))(found);
            }
        }
    }
    void* const state = self->state;
    if (state != nullptr) {
        d.heldState = state;
        d.credit = 3;
        static_cast<attrib::CollectionHandle*>(Interior(state, 0x7c))->Release();
        UnregisterHeliSoundState(state);
        ::nfs::memory::runtime::Release(state);
        self->state = nullptr;
    }
    d.credit = 1;
    ReleaseReference(&self->reference);
    CodeAt<MemberFn>(0x004c7020)(Interior(self, 0x11));
    d.credit = -1;
    self->base.Destroy();
}
void UnwindDestruction(void* payload) {
    auto& d = *static_cast<Destruction*>(payload);
    if (d.credit >= 3) { d.credit = 2; UnregisterHeliSoundState(d.heldState); }
    if (d.credit >= 2) { d.credit = 1; ReleaseReference(&d.self->reference); }
    if (d.credit >= 1) {
        d.credit = 0;
        UnregisterMember(d.self == nullptr ? nullptr : Interior(d.self, 0x11));
    }
    if (d.credit >= 0) { d.credit = -1; d.self->base.Destroy(); }
}
struct Factory { const volatile unsigned* incoming; void* block; HeliSoundConn* result; volatile int credit; };
void FactoryBody(void* payload) {
    auto& f = *static_cast<Factory*>(payload);
    f.block = ::nfs::memory::FastMemAlloc(::nfs::memory::kFastMem, 0x28, nullptr);
    f.credit = 0;
    f.result = f.block == nullptr ? nullptr : static_cast<HeliSoundConn*>(
        ConstructHeliSoundConn_4cb090(f.block, reinterpret_cast<void*>(*f.incoming)));
    f.credit = -1;
}
void UnwindFactory(void* payload) {
    auto& f = *static_cast<Factory*>(payload);
    if (f.credit == 0) CodeAt<FailedFastFn>(0x004ae3b0)(f.block, 0x28);
}
}

HeliSoundConn* HeliSoundConn::Construct(volatile unsigned& parameterWord) {
    void* const parameters = reinterpret_cast<void*>(parameterWord);
    Construction construction{this, &parameterWord, parameters, {}, -1};
    platform::RunWithRuntimeCleanup(ConstructBody, UnwindConstruction, &construction);
    return this;
}
void HeliSoundConn::Destroy() {
    Destruction destruction{this, nullptr, -1};
    platform::RunWithRuntimeCleanup(DestroyBody, UnwindDestruction, &destruction);
}
HeliSoundConn* HeliSoundConn::Delete(const volatile unsigned& flags) {
    Destroy();
    if ((reinterpret_cast<const volatile unsigned char&>(flags) & 1) != 0 && this != nullptr)
        ::nfs::memory::FastMemFree(::nfs::memory::kFastMem, this, 0x28, nullptr);
    return this;
}
HeliSoundConn* HeliSoundConn::Create(const volatile unsigned& parameterWord) {
    Factory factory{&parameterWord, nullptr, nullptr, -1};
    platform::RunWithRuntimeCleanup(FactoryBody, UnwindFactory, &factory);
    return factory.result;
}
unsigned HeliSoundConn::IsReady() const { return 1; }
// This leaf owns its pending word and CFA explicitly: an optimizer may omit
// EBP for a register-only inline CALL even with no-omit-frame-pointer.
__attribute__((naked, noipa))
unsigned HeliSoundConn::Release() {
    asm volatile(
#if !defined(_WIN32)
      "mov 4(%%esp),%%ecx\n\t"
#endif
      "mov (%%ecx),%%eax\n\tpush $1\n\t.cfi_adjust_cfa_offset 4\n\t"
      "call *(%%eax)\n\t.cfi_adjust_cfa_offset -4\n\tret"
      : : : "memory");
}
}

NFS_BIND_CODE(0x004c6f10, nfs::audio::UnregisterHeliSoundState);
NFS_DIAGNOSTIC_CODE(0x004c6f10, nfs::audio::UnregisterHeliSoundState);
NFS_BIND_CODE(0x004c9680, nfs::audio::UnregisterHeliSoundState);
NFS_DIAGNOSTIC_CODE(0x004c9680, nfs::audio::UnregisterHeliSoundState);
