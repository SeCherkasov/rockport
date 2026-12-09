#include "core/hook.h"
#include "game/frontend/widgets/race_information.h"
#include "game/sim/interface_registry.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str {
unsigned HashUpperUnsigned(const char*);
}
namespace nfs::sweep22 { void* NFS_THISCALL ExpandRecord_58bbd0(void*, unsigned); }
namespace nfs::frontend {
void* SelectByName(const char*, const void*);
void NFS_THISCALL DrainPooledList_59c930(void*);
namespace {
typedef unsigned Word __attribute__((may_alias));
typedef void* Pointer __attribute__((may_alias));
template<class T> volatile T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(const_cast<unsigned char*>(
        static_cast<const unsigned char*>(base)) + offset);
}
void* Offset(void* base, unsigned offset) { return static_cast<unsigned char*>(base) + offset; }
const char* Text(unsigned address) { return reinterpret_cast<const char*>(address); }
const void* Key(unsigned value) { return reinterpret_cast<const void*>(value); }
}

struct RaceInformation::Construction {
    RaceInformation* self;
    volatile unsigned* actualRegistry;
    volatile unsigned* actualScreen;
    const char* screen;
    volatile int stage;
};
void RaceInformation::InitializePrefix(Construction& work) {
    // Native EDI snapshots S8 before any object stores and holds this package
    // for every lookup, even when a callback changes the object's field_10.
    work.screen = Text(*work.actualScreen);
    At<Word>(this, 0) = NFS_AT(rdata_008A1E80);
    void* const head = Offset(this, 8);
    At<Pointer>(head, 0) = head;
    At<Pointer>(head, 4) = head;
    At<Pointer>(this, 0x10) = const_cast<char*>(work.screen);
    At<Word>(this, 0x18) = 0x04000000;
    At<Word>(this, 0x1c) = 0;
    At<Word>(this, 0x20) = 0;
    At<Word>(this, 0x24) = 0;
    At<unsigned char>(this, 0x28) = 0;
    void* const registry = reinterpret_cast<void*>(*work.actualRegistry);
    ObserverPrefix* const observer = &this->observer;
    auto* const observerFields = static_cast<volatile ObserverPrefix*>(observer);
    work.stage = 0;
    observerFields->table = NFS_AT(sharedUnitAndBaseInterface, 4);
    observerFields->registry = registry;
    static_cast<sim::InterfaceRegistry*>(registry)->Insert(CodeAddress(0x005656d0u), observer);
    observerFields->table = NFS_AT(rdata_008A02A0, 0x108);
    work.stage = 1;
    At<Word>(this, 0) = NFS_AT(rdata_008A22CC, 0x28);
    observerFields->table = NFS_AT(rdata_008A22CC);
    At<Word>(this, 0x38) = 0xffffffffu;
    At<Word>(this, 0x3c) = 0xffffffffu;
    At<Word>(this, 0x40) = 0xffffffffu;
    At<Word>(this, 0x44) = 0xffffffffu;
    At<Word>(this, 0x48) = 0;
    At<unsigned char>(this, 0x4c) = 0;
    At<Word>(this, 0x50) = 0;
    At<Word>(this, 0x54) = 0;
    At<Word>(this, 0x58) = 0;
    const unsigned hash = str::HashUpperUnsigned(Text(NFS_AT(rdata_008A22FC)));
    sweep22::ExpandRecord_58bbd0(this, hash);
}
void RaceInformation::BindArt(Construction& work) {
    // Each store precedes the next hash or lookup; the screen stays held.
    unsigned hash = str::HashUpperUnsigned(Text(NFS_AT(rdata_008A22BC)));
    At<Pointer>(this, 0x5c) = SelectByName(work.screen, Key(hash));
    hash = str::HashUpperUnsigned(Text(NFS_AT(rdata_008A22AC)));
    At<Pointer>(this, 0x60) = SelectByName(work.screen, Key(hash));
    hash = str::HashUpperUnsigned(Text(NFS_AT(rdata_008A229C)));
    At<Pointer>(this, 0x64) = SelectByName(work.screen, Key(hash));
    hash = str::HashUpperUnsigned(Text(NFS_AT(rdata_008A2288)));
    At<Pointer>(this, 0x68) = SelectByName(work.screen, Key(hash));
    At<Pointer>(this, 0x6c) = SelectByName(work.screen, Key(0x1cddd8d0u));
    At<Pointer>(this, 0x70) = SelectByName(work.screen, Key(0x18a7acd2u));
    At<Pointer>(this, 0x74) = SelectByName(work.screen, Key(0x9c183bf8u));
    At<Pointer>(this, 0x78) = SelectByName(work.screen, Key(0x3bbd6268u));
    At<Pointer>(this, 0x7c) = SelectByName(work.screen, Key(0x9cb5c95du));
}
void RaceInformation::ReleaseConstructionStage(void* payload) {
    auto& work = *static_cast<Construction*>(payload);
    const int stage = work.stage;
    work.stage = stage - 1;
    if (stage == 1) {
        // The native observer-base destructor remains an existing provider.
        CodeAt<void NFS_THISCALL(void*)>(0x005656e0u)(&work.self->observer);
    } else {
        DrainPooledList_59c930(work.self);
    }
}
void RaceInformation::UnwindConstruction(void* payload) {
    auto& work = *static_cast<Construction*>(payload);
    while (work.stage >= 0) {
        platform::RunWithRuntimeCleanup(ReleaseConstructionStage, UnwindConstruction, payload);
    }
}
void RaceInformation::ConstructArt(void* payload) {
    auto& work = *static_cast<Construction*>(payload);
    work.self->InitializePrefix(work);
    work.self->BindArt(work);
    work.stage = -1;
}
RaceInformation* RaceInformation::Initialize(volatile unsigned& registry, volatile unsigned& screen) {
    Construction work;
    work.self = this;
    work.actualRegistry = &registry;
    work.actualScreen = &screen;
    work.stage = -1;
    platform::RunWithRuntimeCleanup(ConstructArt, UnwindConstruction, &work);
    return this;
}
RaceInformation* RaceInformation::InitializeAt(void* storage, void* registry, const char* screen) {
    volatile unsigned outgoingRegistry = reinterpret_cast<unsigned>(registry);
    volatile unsigned outgoingScreen = reinterpret_cast<unsigned>(screen);
    return static_cast<RaceInformation*>(storage)->Initialize(outgoingRegistry, outgoingScreen);
}
}

namespace nfs::frontend {
namespace {
RaceInformation* __attribute__((noipa, force_align_arg_pointer))
InitializeFromCells(RaceInformation* self, volatile unsigned* registry, volatile unsigned* screen) {
    return self->Initialize(*registry, *screen);
}
}
// S4 and S8 are the original registry/screen cells. Neither is written;
// S12 is unread and is consumed only by RET12.
RaceInformation* NFS_THISCALL __attribute__((naked, noipa))
RaceInformation::InitializeStorage(RaceInformation*, void*, const char*, void*) {
    asm volatile("leal 8(%%esp), %%eax\n\tleal 4(%%esp), %%edx\n\t"
                 "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %c0\n\taddl $12, %%esp\n\t"
                 ".cfi_adjust_cfa_offset -12\n\tret $12"
                 : : "i"(&InitializeFromCells) : "eax", "edx", "memory");
}

}

NFS_BIND_CODE(0x0059ee10, nfs::frontend::RaceInformation::InitializeStorage);
NFS_DIAGNOSTIC_CODE(0x0059ee10, nfs::frontend::RaceInformation::InitializeStorage);
