#include "core/hook.h"
#include "game/frontend/widgets/leader_board.h"
#include "game/sim/interface_registry.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str {
int FormatIgnoringSize(char*, int, const char*, ...);
unsigned HashUpperUnsigned(const char*);
char* Copy(char*, const char*);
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
void* NamedArt(char* name, const char* screen, unsigned format, unsigned number) {
    str::FormatIgnoringSize(name, 0x20, Text(format), number);
    const unsigned hash = str::HashUpperUnsigned(name);
    return SelectByName(screen, Key(hash));
}
}

struct LeaderBoard::Construction {
    LeaderBoard* self;
    volatile unsigned* actualRegistry;
    volatile unsigned* actualScreen;
    const char* screen;
    volatile int stage;
    char name[0x20];
};
void LeaderBoard::InitializePrefix(Construction& work) {
    // Native EBX snapshots S8 before any object stores and holds this package
    // for every lookup, even when a callback changes the object's field_10.
    work.screen = Text(*work.actualScreen);
    At<Word>(this, 0) = NFS_AT(rdata_008A1E80);
    void* const head = Offset(this, 8);
    At<Pointer>(head, 0) = head;
    At<Pointer>(head, 4) = head;
    At<Pointer>(this, 0x10) = const_cast<char*>(work.screen);
    At<Word>(this, 0x18) = 0x18;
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
    static_cast<sim::InterfaceRegistry*>(registry)->Insert(CodeAddress(0x00565740u), observer);
    observerFields->table = NFS_AT(rdata_008A02A0, 0x130);
    work.stage = 1;
    At<Word>(this, 0) = NFS_AT(rdata_008A234C, 0x30);
    observerFields->table = NFS_AT(rdata_008A234C);
    At<Word>(this, 0x38) = 0xffffffffu;
    At<Word>(this, 0x40) = 0xffffffffu;
    At<unsigned char>(this, 0x44) = 0;
    At<Word>(this, 0x228) = 0x5a;
    At<unsigned char>(this, 0x22c) = 0;
    const unsigned hash = str::HashUpperUnsigned(Text(NFS_AT(rdata_008A2384)));
    At<Pointer>(this, 0x230) = sweep22::ExpandRecord_58bbd0(this, hash);
}
void LeaderBoard::BindRacerArt(Construction& work) {
    unsigned number = 1;
    unsigned offset = 0x244;
    *work.actualScreen = 4;
    unsigned remaining;
    do {
        void* found = NamedArt(work.name, work.screen, NFS_AT(rdata_008A2340), number);
        At<Pointer>(this, offset - 0x10) = found;
        found = NamedArt(work.name, work.screen, NFS_AT(rdata_008A2330), number);
        At<Pointer>(this, offset) = found;
        const unsigned next = number + 1u;
        // S4 becomes the next-number scratch before the icon formatter runs.
        *work.actualRegistry = next;
        found = NamedArt(work.name, work.screen, NFS_AT(rdata_008A2324), next);
        At<Pointer>(this, offset + 0x10) = found;
        found = NamedArt(work.name, work.screen, NFS_AT(rdata_008A2314), number);
        number = *work.actualRegistry;
        At<Pointer>(this, offset + 0x20) = found;
        remaining = *work.actualScreen;
        offset += 4;
        *work.actualScreen = --remaining;
    } while (remaining != 0);
}
void LeaderBoard::InitializeRacerRows() {
    for (unsigned offset = 0x48; offset != 0x228; offset += 0x78) {
        auto* const row = reinterpret_cast<volatile RacerRow*>(Offset(this, offset));
        row->hasHeadset = 0;
        row->isBusted = 0;
        row->isKoed = 0;
        row->lapsCompleted = 0;
        At<Word>(const_cast<RacerRow*>(row), 0x10) = 0;
        row->numberBits = 0;
        row->lapTimeBits = 0;
        At<Word>(const_cast<RacerRow*>(row), 0x6c) = 0;
        str::Copy(const_cast<char*>(row->name), Text(NFS_AT(sharedZeroSentinel)));
        // Individual volatile stores retain the native order without memset.
        for (unsigned field = 0x14; field != 0x64; field += 4) At<Word>(const_cast<RacerRow*>(row), field) = 0;
    }
}
void LeaderBoard::ReleaseConstructionStage(void* payload) {
    auto& work = *static_cast<Construction*>(payload);
    const int stage = work.stage;
    work.stage = stage - 1;
    if (stage == 1) {
        // The native observer-base destructor remains an existing provider.
        CodeAt<void NFS_THISCALL(void*)>(0x00565750u)(&work.self->observer);
    } else {
        DrainPooledList_59c930(work.self);
    }
}
void LeaderBoard::UnwindConstruction(void* payload) {
    auto& work = *static_cast<Construction*>(payload);
    while (work.stage >= 0) {
        platform::RunWithRuntimeCleanup(ReleaseConstructionStage, UnwindConstruction, payload);
    }
}
void LeaderBoard::ConstructArt(void* payload) {
    auto& work = *static_cast<Construction*>(payload);
    work.self->InitializePrefix(work);
    work.self->BindRacerArt(work);
    work.self->InitializeRacerRows();
    work.stage = -1;
}
LeaderBoard* LeaderBoard::Initialize(volatile unsigned& registry, volatile unsigned& screen) {
    Construction work;
    work.self = this;
    work.actualRegistry = &registry;
    work.actualScreen = &screen;
    work.stage = -1;
    platform::RunWithRuntimeCleanup(ConstructArt, UnwindConstruction, &work);
    return this;
}
LeaderBoard* LeaderBoard::InitializeAt(void* storage, void* registry, const char* screen) {
    volatile unsigned outgoingRegistry = reinterpret_cast<unsigned>(registry);
    volatile unsigned outgoingScreen = reinterpret_cast<unsigned>(screen);
    return static_cast<LeaderBoard*>(storage)->Initialize(outgoingRegistry, outgoingScreen);
}
}

namespace nfs::frontend {
namespace {
LeaderBoard* __attribute__((noipa, force_align_arg_pointer))
InitializeFromCells(LeaderBoard* self, volatile unsigned* registry, volatile unsigned* screen) {
    return self->Initialize(*registry, *screen);
}
}
// S4 and S8 are the original registry/screen cells, later reused as native
// loop scratch. S12 is unread and is consumed only by RET12.
LeaderBoard* NFS_THISCALL __attribute__((naked, noipa))
LeaderBoard::InitializeStorage(LeaderBoard*, void*, const char*, void*) {
    asm volatile("leal 8(%%esp), %%eax\n\tleal 4(%%esp), %%edx\n\t"
                 "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %c0\n\taddl $12, %%esp\n\t"
                 ".cfi_adjust_cfa_offset -12\n\tret $12"
                 : : "i"(&InitializeFromCells) : "eax", "edx", "memory");
}
}
NFS_BIND_CODE(0x0059f0e0, nfs::frontend::LeaderBoard::InitializeStorage);
NFS_DIAGNOSTIC_CODE(0x0059f0e0, nfs::frontend::LeaderBoard::InitializeStorage);
