#include "game/car/original_data/car_resource_slots.h"
#include "game/message/events/event_record_storage.h"
#include "game/memory/legacy/memory.h"
#include "game/memory/runtime_memory.h"
#include "game/car/render/car_render_record_catalog.h"
#include "game/audio/connections/car_sound_connection_detail.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/lua/original_data/objects.h"

namespace nfs::attrib {
void* NFS_THISCALL EAX_CarState_EAX_CarState(void*, void*, int, void*, void*);
void* DefaultValuePtr(unsigned);
}
namespace nfs::str { unsigned Hash(const char*); }
namespace nfs::audio { void NFS_STDCALL DestroyCar_4af110(void*); }

namespace nfs::audio {
using namespace carconnectiondetail;
namespace {
struct Construction {
    CarSoundConn* self;
    volatile unsigned* incoming;
    void* parameters;
    attrib::CollectionHandle attributes;
    volatile int credit;
};

// 4CAF32..44: the reference's zero word precedes credit1 and both stores.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void InitializeReference(Construction& construction) {
    auto* self = construction.self;
    auto* credit = &construction.credit;
    auto* construct = CodeAt<ReferenceCtorFn>(0x00786940);
    const unsigned table = OwnTable();
    asm volatile("mov %[credit],%%edx\n\tpush $0\n\tmovl $1,(%%edx)\n\t"
                 "mov %[table],%%eax\n\tmov %%eax,(%%esi)\n\tmovb $0,17(%%esi)\n\t"
                 "lea 24(%%esi),%%ecx\n\tcall *%[construct]"
      : "+S"(self)
      : [credit] "m"(credit), [table] "r"(table), [construct] "r"(construct)
      : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
void InitializeAttributes(Construction& construction, void* collection) {
    auto* credit = &construction.credit;
    auto* attributes = &construction.attributes;
    asm volatile("push $0\n\tpush $0\n\tpush %[collection]\n\t"
                 "mov %[credit],%%eax\n\tmovl $2,(%%eax)\n\t"
                 "mov %[attributes],%%ecx\n\tcall %P[initialize]"
      : : [collection] "r"(collection), [credit] "r"(credit), [attributes] "r"(attributes),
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
      : : [owner] "m"(owner), [credit] "r"(credit), [reference] "r"(reference), [bind] "r"(bind)
      : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

// The collection is read from the local handle with the context already pending.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
VehicleSoundState* ConstructState(void* block, void* description, unsigned kind,
                                  attrib::CollectionHandle& attributes) {
    void* handle = &attributes;
    VehicleSoundState* result;
    asm volatile("mov %[description],%%ecx\n\tmov 20(%%ecx),%%edx\n\t"
                 "mov 8(%%ecx),%%ecx\n\tpush %%edx\n\tmov %[handle],%%edx\n\t"
                 "mov 4(%%edx),%%edx\n\tpush %%ecx\n\tpush %[kind]\n\tpush %%edx\n\t"
                 "mov %[block],%%ecx\n\tcall %P[construct]"
      : "=a"(result)
      : [description] "m"(description), [handle] "r"(handle), [kind] "r"(kind), [block] "r"(block),
        [construct] "i"(&attrib::EAX_CarState_EAX_CarState)
      : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return result;
}

void ConstructBody(void* payload) {
    auto& construction = *static_cast<Construction*>(payload);
    auto* const self = construction.self;
    sim::SimConnection::Initialize(self, construction.parameters);
    construction.credit = 0;
    CodeAt<MemberFn>(0x004c0b30)(reinterpret_cast<unsigned char*>(self) + 0x11);
    self->state = nullptr;
    InitializeReference(construction);
    void* const description = reinterpret_cast<void*>(Word(construction.parameters, 4));
    void* const collection = reinterpret_cast<void*>(Word(description, 4));
    InitializeAttributes(construction, collection);
    BindReference(construction, Word(description, 8));

    void* value = construction.attributes.ValuePointer(0x9047c9e0, 0);
    if (value == nullptr) value = attrib::DefaultValuePtr(16);
    const char* name = reinterpret_cast<const char*>(Word(value, 12));
    if (name == nullptr) name = reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel));
    const unsigned hash = str::Hash(name);
    car::CarRenderRecordCatalog::FindIndex(reinterpret_cast<void*>(NFS_AT(carPartTableCatalog)), hash);

    const unsigned kind = Word(description, 12);
    void* const block = ::nfs::memory::runtime::Allocate(0x260);
    // Native 4CAFC1 reuses the real incoming parameter cell for both allocations.
    *construction.incoming = reinterpret_cast<unsigned>(block);
    construction.credit = 4;
    self->state = block == nullptr ? nullptr : ConstructState(block, description, kind, construction.attributes);
    const unsigned char suppressEvent = Byte(description, 16);
    construction.credit = 3;
    if (suppressEvent == 0) {
        void* const event = CodeAt<NewFn>(0x00627400)(8);
        *construction.incoming = reinterpret_cast<unsigned>(event);
        construction.credit = 5;
        if (event != nullptr) ::nfs::message::EventRecordStorage::InitializeHeader<
            ::nfs::message::QueuedEventHeader::CommitAudioAssets>(event);
    }
    construction.credit = 2;
    construction.attributes.Release();
    construction.credit = -1;
}

void UnwindConstruction(void* payload) {
    auto& construction = *static_cast<Construction*>(payload);
    // Map8CE040: 4->3 and 5->3, then instance->reference->member->base.
    if (construction.credit == 4) {
        construction.credit = 3;
        ::nfs::memory::runtime::Release(reinterpret_cast<void*>(*construction.incoming));
    } else if (construction.credit == 5) {
        construction.credit = 3;
        CodeAt<FailedEventFn>(0x00627420)(reinterpret_cast<void*>(*construction.incoming), 8);
    }
    if (construction.credit >= 3) {
        construction.credit = 2;
        construction.attributes.Release();
    }
    if (construction.credit >= 2) {
        construction.credit = 1;
        ReleaseReference(&construction.self->reference);
    }
    if (construction.credit >= 1) {
        construction.credit = 0;
        UnregisterMember(reinterpret_cast<unsigned char*>(construction.self) + 0x11);
    }
    if (construction.credit >= 0) {
        construction.credit = -1;
        construction.self->base.Destroy();
    }
}

struct Destruction { CarSoundConn* self; volatile int credit; };
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void ClearReference(Destruction& destruction) {
    auto* reference = &destruction.self->reference;
    auto* credit = &destruction.credit;
    auto* bind = CodeAt<ReferenceSetFn>(0x007869c0);
    asm volatile("push $0\n\tmov %[credit],%%eax\n\tmovl $2,(%%eax)\n\t"
                 "mov %[reference],%%ecx\n\tcall *%[bind]"
      : : [credit] "r"(credit), [reference] "r"(reference), [bind] "r"(bind)
      : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
void DestroyBody(void* payload) {
    auto& destruction = *static_cast<Destruction*>(payload);
    auto* const self = destruction.self;
    self->base.vtable = OwnTable();
    ClearReference(destruction);
    if (NFS_OBJ(bss_00911FA8, .field_00) != nullptr) DestroyCar_4af110(self->state);
    auto* const state = self->state;
    if (state != nullptr) {
        state->Destroy();
        ::nfs::memory::runtime::Release(state);
        self->state = nullptr;
    }
    destruction.credit = 1;
    ReleaseReference(&self->reference);
    CodeAt<MemberFn>(0x004c6fa0)(reinterpret_cast<unsigned char*>(self) + 0x11);
    destruction.credit = -1;
    self->base.Destroy();
}
void UnwindDestruction(void* payload) {
    auto& destruction = *static_cast<Destruction*>(payload);
    if (destruction.credit >= 2) {
        destruction.credit = 1;
        ReleaseReference(&destruction.self->reference);
    }
    if (destruction.credit >= 1) {
        destruction.credit = 0;
        void* member = destruction.self == nullptr ? nullptr : reinterpret_cast<unsigned char*>(destruction.self) + 0x11;
        UnregisterMember(member);
    }
    if (destruction.credit >= 0) {
        destruction.credit = -1;
        destruction.self->base.Destroy();
    }
}
struct Factory { const volatile unsigned* incoming; void* block; CarSoundConn* result; volatile int credit; };
void FactoryBody(void* payload) {
    auto& factory = *static_cast<Factory*>(payload);
    factory.block = ::nfs::memory::FastMemAlloc(::nfs::memory::kFastMem, 0x28, nullptr);
    factory.credit = 0;
    factory.result = factory.block == nullptr ? nullptr
        : static_cast<CarSoundConn*>(CarSoundConnConstruct_4caef0(factory.block, reinterpret_cast<void*>(*factory.incoming)));
    factory.credit = -1;
}
void UnwindFactory(void* payload) {
    auto& factory = *static_cast<Factory*>(payload);
    if (factory.credit == 0) CodeAt<FailedFastFn>(0x004ae3b0)(factory.block, 0x28);
}
}

CarSoundConn* CarSoundConn::Construct(volatile unsigned& parameterWord) {
    void* const parameters = reinterpret_cast<void*>(parameterWord);
    Construction construction{this, &parameterWord, parameters, {}, -1};
    platform::RunWithRuntimeCleanup(ConstructBody, UnwindConstruction, &construction);
    return this;
}
void CarSoundConn::Destroy() {
    Destruction destruction{this, -1};
    platform::RunWithRuntimeCleanup(DestroyBody, UnwindDestruction, &destruction);
}
CarSoundConn* CarSoundConn::Delete(const volatile unsigned& flags) {
    Destroy();
    const auto& low = reinterpret_cast<const volatile unsigned char&>(flags);
    if ((low & 1u) != 0 && this != nullptr)
        ::nfs::memory::FastMemFree(::nfs::memory::kFastMem, this, 0x28, nullptr);
    return this;
}
CarSoundConn* CarSoundConn::Create(const volatile unsigned& parameterWord) {
    Factory factory{&parameterWord, nullptr, nullptr, -1};
    platform::RunWithRuntimeCleanup(FactoryBody, UnwindFactory, &factory);
    return factory.result;
}
unsigned CarSoundConn::IsReady() const {
    if (registered == 0) return 0;
    auto* const current = state;
    return current != nullptr && Byte(current, 0x22d) != 0 ? 1 : 0;
}
void CarSoundConn::AssetsLoaded() {
    if (registered == 0) return;
    auto* const current = state;
    if (current != nullptr) At<unsigned char>(current, 0x22d) = 1;
}
// Native Release holds the table before PUSH1, but reads its target afterward.
// This leaf owns its pending word and CFA explicitly: an optimizer may omit
// EBP for a register-only inline CALL even with no-omit-frame-pointer.
__attribute__((naked, noipa))
unsigned CarSoundConn::Release() {
    asm volatile(
#if !defined(_WIN32)
      "mov 4(%%esp),%%ecx\n\t"
#endif
      "mov (%%ecx),%%eax\n\tpush $1\n\t.cfi_adjust_cfa_offset 4\n\t"
      "call *(%%eax)\n\t.cfi_adjust_cfa_offset -4\n\tret"
      : : : "memory");
}
}
