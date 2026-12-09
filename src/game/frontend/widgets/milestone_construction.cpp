#include "core/hook.h"
#include "game/frontend/widgets/milestone_board.h"
#include "game/sim/interface_registry.h"
#include "game/sim/registered_interface.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str {
int Format(char*, const char*, ...);
unsigned HashUpperUnsigned(const char*);
}
namespace nfs::sweep22 { void* NFS_THISCALL ExpandRecord_58bbd0(void*, unsigned); }

namespace nfs::frontend {
// Existing art-list and package providers retain their own algorithms.
void NFS_THISCALL DrainPooledList_59c930(void*);
void* SelectByName(const char*, const void*);
void* SelectNodeOfKind2_5251e0(const char*, const void*);
namespace {
typedef unsigned Word __attribute__((may_alias));
typedef void* Pointer __attribute__((may_alias));
template<class T> volatile T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(const_cast<unsigned char*>(
        static_cast<const unsigned char*>(base)) + offset);
}
void* Offset(void* base, unsigned offset) { return static_cast<unsigned char*>(base) + offset; }
const char* Text(unsigned address) { return reinterpret_cast<const char*>(address); }
const void* Key(unsigned hash) { return reinterpret_cast<const void*>(hash); }
const char* Package(const void* self) { return static_cast<const char*>(At<Pointer>(self, 0x10)); }
void ClearRow(volatile MilestoneBoard::MilestoneRow* row) {
    row->iconHash = 0;
    row->type = 0;
    At<Word>(const_cast<MilestoneBoard::MilestoneRow*>(row), 8) = 0;
    At<Word>(const_cast<MilestoneBoard::MilestoneRow*>(row), 0xc) = 0;
    row->headerHash = 0;
    row->complete = 0;
}
}

struct MilestoneBoard::Construction {
    MilestoneBoard* self;
    void* volatile* actualRegistry;
    volatile unsigned* actualScreen;
    volatile int stage;
    char name[0x20];
};

void MilestoneBoard::InitializePrefix(Construction& work) {
    At<Word>(this, 0) = NFS_AT(rdata_008A1E80);
    void* const head = Offset(this, 8);
    At<Pointer>(head, 0) = head;
    At<Pointer>(head, 4) = head;
    // The screen read precedes the stores that may alias the incoming cells.
    At<Word>(this, 0x10) = *work.actualScreen;
    At<Word>(this, 0x18) = 0;
    At<Word>(this, 0x1c) = 4;
    At<Word>(this, 0x20) = 0;
    At<Word>(this, 0x24) = 0;
    At<unsigned char>(this, 0x28) = 0;
    void* const registry = *work.actualRegistry;
    ObserverPrefix* const observer = &ObserverAt();
    auto* const observerFields = static_cast<volatile ObserverPrefix*>(observer);
    work.stage = 0;
    observerFields->table = NFS_AT(sharedUnitAndBaseInterface, 4);
    observerFields->registry = registry;
    static_cast<sim::InterfaceRegistry*>(registry)->Insert(CodeAddress(0x00565580u), observer);
    observerFields->table = NFS_AT(rdata_008A02A0, 0xc0);
    At<Word>(this, 0) = NFS_AT(rdata_008A23F8, 0x28);
    observerFields->table = NFS_AT(rdata_008A23F8);
    At<unsigned char>(this, 0x38) = 0;
    At<unsigned char>(this, 0x39) = 0;
    void* const world = *reinterpret_cast<volatile Pointer*>(NFS_AT(bss_0091CF90));
    void* const career = At<Pointer>(world, 0x10);
    At<Word>(this, 0x3c) = At<unsigned char>(career, 0xb0);
    At<Word>(this, 0x40) = 0;
    At<Word>(this, 0x44) = 0;
    At<Word>(this, 0x48) = 0;
}

void MilestoneBoard::InitializeRows(Construction& work) {
    ClearRow(&MilestoneAt(0));
    ClearRow(&MilestoneAt(1));
    ClearRow(&MilestoneAt(2));
    // Own native state becomes 1 before clearing the last inline record.
    work.stage = 1;
    ClearRow(&MilestoneAt(3));
}

void MilestoneBoard::BindGroups() {
    unsigned hash = str::HashUpperUnsigned(Text(NFS_AT(rdata_008A23E0)));
    void* found = sweep22::ExpandRecord_58bbd0(this, hash);
    At<Pointer>(this, 0xac) = found;
    hash = str::HashUpperUnsigned(Text(NFS_AT(rdata_008A23C8)));
    found = sweep22::ExpandRecord_58bbd0(this, hash);
    At<Pointer>(this, 0xb0) = found;
    found = SelectNodeOfKind2_5251e0(Package(this), Key(0x894662c5u));
    At<Pointer>(this, 0xb4) = found;
}

void MilestoneBoard::BindIcons(Construction& work) {
    *work.actualScreen = 4;
    unsigned index = 1;
    unsigned backingOffset = 0xc8;
    unsigned remaining;
    do {
        str::Format(work.name, Text(NFS_AT(rdata_008A23B4)), index);
        const char* package = Package(this);
        unsigned hash = str::HashUpperUnsigned(work.name);
        void* found = SelectByName(package, Key(hash));
        At<Pointer>(this, backingOffset - 0x10) = found;
        str::Format(work.name, Text(NFS_AT(rdata_008A2398)), index);
        package = Package(this);
        hash = str::HashUpperUnsigned(work.name);
        found = SelectByName(package, Key(hash));
        At<Pointer>(this, backingOffset) = found;
        remaining = *work.actualScreen;
        backingOffset += 4;
        ++index;
        *work.actualScreen = --remaining;
    } while (remaining != 0);
}

void MilestoneBoard::BindStatusArt() {
    void* found = SelectByName(Package(this), Key(0x5c697702u));
    At<Pointer>(this, 0xd8) = found;
    found = SelectByName(Package(this), Key(0xf4405ec0u));
    At<Pointer>(this, 0xdc) = found;
    found = SelectNodeOfKind2_5251e0(Package(this), Key(0xc3e48fbfu));
    At<Pointer>(this, 0xe0) = found;
}

void MilestoneBoard::ReleaseConstructionStage(void* payload) {
    auto& work = *static_cast<Construction*>(payload);
    const int stage = work.stage;
    work.stage = stage - 1;
    if (stage == 1) {
        reinterpret_cast<sim::RegisteredInterface*>(&work.self->ObserverAt())->Release();
    } else {
        DrainPooledList_59c930(work.self);
    }
}
void MilestoneBoard::UnwindConstruction(void* payload) {
    auto& work = *static_cast<Construction*>(payload);
    while (work.stage >= 0) {
        platform::RunWithRuntimeCleanup(ReleaseConstructionStage, UnwindConstruction, payload);
    }
}
void MilestoneBoard::ConstructArt(void* payload) {
    auto& work = *static_cast<Construction*>(payload);
    work.self->InitializePrefix(work);
    work.self->InitializeRows(work);
    work.self->BindGroups();
    work.self->BindIcons(work);
    work.self->BindStatusArt();
    work.stage = -1;
}
MilestoneBoard* MilestoneBoard::Initialize(void* volatile& registry, volatile unsigned& screen) {
    Construction work;
    work.self = this;
    work.actualRegistry = &registry;
    work.actualScreen = &screen;
    work.stage = -1;
    platform::RunWithRuntimeCleanup(ConstructArt, UnwindConstruction, &work);
    return this;
}
MilestoneBoard* MilestoneBoard::InitializeAt(void* storage, void* registry, const char* screen) {
    void* volatile outgoingRegistry = registry;
    volatile unsigned outgoingScreen = reinterpret_cast<unsigned>(screen);
    return static_cast<MilestoneBoard*>(storage)->Initialize(outgoingRegistry, outgoingScreen);
}
}

namespace nfs::frontend {
namespace {
MilestoneBoard* __attribute__((noipa, force_align_arg_pointer))
InitializeFromCells(MilestoneBoard* self, void* volatile* registry, volatile unsigned* screen) {
    return self->Initialize(*registry, *screen);
}
}
// Preserve the two original incoming cells through the C++ body. S8 is also
// the native countdown scratch; the unread S12 is consumed only by RET12.
MilestoneBoard* NFS_THISCALL __attribute__((naked, noipa))
MilestoneBoard::InitializeStorage(MilestoneBoard*, void*, const char*, void*) {
    asm volatile("leal 8(%%esp), %%eax\n\tleal 4(%%esp), %%edx\n\t"
                 "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %c0\n\taddl $12, %%esp\n\t"
                 ".cfi_adjust_cfa_offset -12\n\tret $12"
                 : : "i"(&InitializeFromCells) : "eax", "edx", "memory");
}
}
NFS_BIND_CODE(0x0059f440, nfs::frontend::MilestoneBoard::InitializeStorage);
NFS_DIAGNOSTIC_CODE(0x0059f440, nfs::frontend::MilestoneBoard::InitializeStorage);
