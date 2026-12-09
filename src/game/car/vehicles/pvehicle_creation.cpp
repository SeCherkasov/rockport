#include "game/car/vehicles/pvehicle.h"
#include "game/frontend/flow/content_mode.h"
#include "platform/debug_break.h"
#include "game/car/vehicles/vehicle_budget_policy.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/attrib/vehicle/junkman_slot_operations.h"
#include "game/attrib/vehicle/junkman_tuning_application.h"
#include "game/frontend/garage/fecustomizationrecord.h"
#include "game/sim/rigid_body_budget.h"
#include "game/containers/linked_list.h"
#include "game/memory/pools/fast_memory.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "game/attrib/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {
void SweepFlagBit_678530(void*, unsigned);
void* NFS_THISCALL Get_9a5537fe(void*);
bool Physics_Upgrades_SetLevel(CollectionHandle*, unsigned, int);
}
namespace nfs::car {
bool ResolveHandleWords_679580(void*, unsigned*);
void Reapply_67c220(void*, unsigned);
void* NFS_THISCALL Init_669080(void*, void*, bool, int);
}
namespace nfs::frontend {
bool NFS_THISCALL Test_56f210(void*, void*);
void NFS_THISCALL Init_56f1b0(void*);
void* NFS_THISCALL Reset_581c20(void*);
}
namespace nfs::message { unsigned* VehicleParams_TypeName(unsigned*); }
namespace nfs::stl {
void NFS_THISCALL ElementFree_680810(void*);
void NFS_THISCALL ListClear_674280(void*);
}
namespace nfs::str { unsigned HashUpper(const char*); }
namespace nfs::sweep01 { void* NFS_THISCALL LookupInLists_681340(void*, unsigned); }
namespace nfs::world { void* FindPresetCar_748130(unsigned); }

namespace nfs::car {
namespace {
template<class T> T Read(const volatile void* storage, unsigned offset = 0) {
    typedef T Alias __attribute__((may_alias, aligned(1)));
    return *reinterpret_cast<const volatile Alias*>(
        static_cast<const volatile unsigned char*>(storage) + offset);
}
template<class T> void Store(volatile void* storage, unsigned offset, T value) {
    typedef T Alias __attribute__((may_alias, aligned(1)));
    *reinterpret_cast<volatile Alias*>(static_cast<volatile unsigned char*>(storage) + offset) = value;
}
void* Part(void* storage, unsigned offset) {
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(storage) + offset);
}
// BYTE-written native scratch retains the other three bytes, without a C++
// indeterminate-value conversion or a synthesized zero extension.
unsigned RawWord(const volatile void* storage) {
    unsigned word;
    asm volatile("movl (%1),%0" : "=r"(word) : "r"(storage) : "memory");
    return word;
}
void CreditByte(volatile int& credit, unsigned char state) {
    *reinterpret_cast<volatile unsigned char*>(&credit) = state;
}
using BindReference = attrib::CollectionHandle* NFS_THISCALL(
    attrib::CollectionHandle*, void*, unsigned, void*);

struct CapturedVehicleSource {
    const void* parameters;
    unsigned key;
    unsigned geometry;
    unsigned overrideWords;
    unsigned flags;
    unsigned scope;
    unsigned position;
};
static_assert(sizeof(CapturedVehicleSource) == 28);

// Two zero words are pending before the position store and owner read. The
// key is pushed before the remaining four source stores, as in689893..8BC.
__attribute__((naked, noipa)) void BindPrimary(void*, const CapturedVehicleSource*) {
    asm volatile(
        "push %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tpush %%ebx\n\t.cfi_offset 3,-12\n\t"
        "and $-16,%%esp\n\tsub $4,%%esp\n\tmov 8(%%ebp),%%ebx\n\tmov 12(%%ebp),%%edx\n\t"
        "push $0\n\tpush $0\n\tmov 24(%%edx),%%eax\n\tmov %%eax,96(%%ebx)\n\t"
        "mov (%%edx),%%eax\n\tmov 36(%%eax),%%eax\n\tpush 4(%%edx)\n\t"
        "mov 8(%%edx),%%ecx\n\tmov %%ecx,84(%%ebx)\n\tmov %%eax,104(%%ebx)\n\t"
        "mov 12(%%edx),%%eax\n\tmov %%eax,108(%%ebx)\n\tmov 16(%%edx),%%eax\n\t"
        "mov %%eax,112(%%ebx)\n\tlea 4(%%ebx),%%ecx\n\tcall %P[bind]\n\t"
        "mov -4(%%ebp),%%ebx\n\t.cfi_restore 3\n\tmov %%ebp,%%esp\n\tpop %%ebp\n\t"
        ".cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [bind] "i"(&attrib::CollectionHandle::BindPhysicsVehicle) : "memory");
}
// Init_669080's accepted boolean API must receive the physical full gate
// word here: both native callers push a BYTE-written scratch DWORD unchanged.
__attribute__((naked, noipa)) void* BuildDemandRecord(void*, void*, unsigned, unsigned) {
    asm volatile(
        "push %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\tsub $4,%%esp\n\t"
        "push 20(%%ebp)\n\tpush 16(%%ebp)\n\tpush 12(%%ebp)\n\tmov 8(%%ebp),%%ecx\n\t"
        "call %P[build]\n\tmov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [build] "i"(&Init_669080) : "memory");
}
__attribute__((naked, noipa)) void PushFirstDemand(void*, const void*, volatile int*) {
    asm volatile(
        "push %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\tsub $12,%%esp\n\t"
        "push 12(%%ebp)\n\tmov 16(%%ebp),%%edx\n\tmovb $2,(%%edx)\n\tmov 8(%%ebp),%%ecx\n\t"
        "call " NFS_ASM_CODE(6829648) "\n\tmov %%ebp,%%esp\n\tpop %%ebp\n\t"
        ".cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret" : : : "memory");
}
__attribute__((naked, noipa)) void* BuildSecondDemand(
    void*, void*, unsigned, volatile int*) {
    asm volatile(
        "push %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\tsub $4,%%esp\n\t"
        "push $0\n\tpush 16(%%ebp)\n\tpush 12(%%ebp)\n\tmov 20(%%ebp),%%edx\n\t"
        "movb $4,(%%edx)\n\tmov 8(%%ebp),%%ecx\n\tcall %P[build]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [build] "i"(&Init_669080) : "memory");
}
// Preserve the nine-word packet's fresh frame reads between its PUSHes.
__attribute__((naked, noipa)) void* ConstructVehicle(
    void*, void*, void*, void*, void*, unsigned) {
    asm volatile(
        "push %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tpush %%ebx\n\t.cfi_offset 3,-12\n\t"
        "and $-16,%%esp\n\tsub $12,%%esp\n\tmov 12(%%ebp),%%ebx\n\t"
        "mov 16(%%ebp),%%eax\n\tmov 4(%%eax),%%ecx\n\txor %%edx,%%edx\n\tcmp $1,%%ecx\n\t"
        "push 28(%%ebp)\n\tsetl %%dl\n\tpush 24(%%ebp)\n\tlea 116(%%ebx),%%ecx\n\tpush %%ecx\n\t"
        "mov (%%ebx),%%ecx\n\tpush %%ecx\n\tmov 92(%%ebx),%%ecx\n\tdec %%edx\n\t"
        "and 20(%%ebp),%%edx\n\tpush %%edx\n\tmov 96(%%ebx),%%edx\n\tpush %%edx\n\tpush %%ecx\n\t"
        "mov 84(%%ebx),%%ecx\n\tlea 4(%%ebx),%%edx\n\tpush %%edx\n\tpush %%ecx\n\t"
        "mov 8(%%ebp),%%ecx\n\tcall %P[construct]\n\tmov -4(%%ebp),%%ebx\n\t.cfi_restore 3\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [construct] "i"(&PVehicle::Initialize) : "memory");
}
__attribute__((naked, noipa)) void NotifyCreatedVehicle(void*, void*) {
    asm volatile(
        "push %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\tsub $8,%%esp\n\t"
        "mov 8(%%ebp),%%ecx\n\tmov 92(%%ecx),%%eax\n\tmov 12(%%ebp),%%edx\n\t"
        "mov 172(%%edx),%%edx\n\tpush %%eax\n\tmov 96(%%ecx),%%eax\n\t"
        "mov 12(%%ebp),%%ecx\n\tadd $172,%%ecx\n\tpush %%eax\n\tcall *104(%%edx)\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : : "memory");
}
}

struct PVehicle::CreationFrame {
    volatile unsigned scopeOrName;         // E-AC
    attrib::CollectionHandle primary;       // E-A8
    volatile unsigned gateOrAllocation;    // E-94
    attrib::CollectionRef reference;        // E-90
    containers::NodeList list;              // E-84
    volatile unsigned emptyWord;           // E-78
    volatile unsigned resolved[3];         // E-74
    unsigned unk_44[4];
    volatile unsigned geometry;            // E-58
    unsigned unk_58;
    volatile unsigned source;              // E-50
    volatile unsigned position;            // E-4C
    unsigned unk_64;
    volatile unsigned owner;               // E-44
    volatile unsigned overrideWords;       // E-40
    volatile unsigned flags;               // E-3C
    unsigned record[3];                    // E-38
    attrib::CollectionHandle secondary;     // E-2C
    unsigned secondRecord[3];              // E-18
    unsigned unk_a0;
    unsigned unk_a4;
    volatile int credit;                   // E-4
};
struct PVehicle::Creation {
    CreationFrame* frame;
    volatile unsigned* incoming;
    CapturedVehicleSource captured;
    unsigned gate;
    void* listed;
    void* rows;
    void* reply;
    bool demandReady;
    volatile bool completed;
};

void PVehicle::CaptureCreationSource(Creation& work) {
    auto& frame = *work.frame;
    message::VehicleParams_TypeName(const_cast<unsigned*>(&frame.scopeOrName));
    unsigned base = 0;
    if (work.incoming[1] == 0xa6b47facu) {
        if (work.incoming[0] == frame.scopeOrName)
            base = reinterpret_cast<unsigned>(work.incoming);
        else ::nfs::platform::BreakIntoDebugger();
    }
    asm volatile("" : "+r"(base) : : "memory");
    auto& source = work.captured;
    source.parameters = Read<void*>(reinterpret_cast<void*>(base), 8);
    const void* const parameters = source.parameters;
    const unsigned third = Read<unsigned>(parameters, 0x18);
    source.key = Read<unsigned>(parameters, 0x14);
    source.geometry = Read<unsigned>(parameters, 0x10);
    source.overrideWords = Read<unsigned>(parameters, 0x28);
    source.flags = Read<unsigned>(parameters, 0x2c);
    source.scope = Read<unsigned>(parameters, 0x20);
    frame.source = third;
    source.position = Read<unsigned>(parameters, 0x1c);
    BindPrimary(&frame, &source);
}
bool PVehicle::PrepareCreationCustomization(Creation& work) {
    auto& frame = *work.frame;
    const bool primaryPresent = Read<void*>(&frame.primary, 4) != nullptr;
    frame.credit = 0;
    if (!primaryPresent) return false;
    frame.scopeOrName = work.captured.scope;
    bool testScope = work.captured.scope != 0;
    if (!testScope) {
        const unsigned base = Read<unsigned>(&frame.primary, 8);
        const char* const name = Read<const char*>(reinterpret_cast<void*>(base), 0x20);
        if (name != nullptr) {
            const unsigned hash = str::HashUpper(name);
            void* const group = world::FindPresetCar_748130(hash);
            if (group != nullptr) {
                void* const global = reinterpret_cast<void*>(NFS_AT(bss_0092C8F0));
                if ((Read<unsigned char>(global) & 1u) == 0) {
                    Store(global, 0, Read<unsigned>(global) | 1u);
                    CreditByte(frame.credit, 1);
                    frontend::Reset_581c20(reinterpret_cast<void*>(NFS_AT(bss_0092C758)));
                    CreditByte(frame.credit, 0);
                }
                auto* const preset = reinterpret_cast<frontend::FECustomizationRecord*>(NFS_AT(bss_0092C758));
                frontend::Init_56f1b0(preset);
                frontend::FECustomizationRecord::ResolveIdTable(preset, group);
                frame.scopeOrName = reinterpret_cast<unsigned>(preset);
                testScope = true;
            }
        }
    }
    if (testScope && !frontend::Test_56f210(
            reinterpret_cast<void*>(frame.scopeOrName), &frame.primary)) return false;
    if (work.captured.overrideWords != 0 &&
        !attrib::JunkmanTuningApplication::Apply(&frame.primary,
            reinterpret_cast<void*>(work.captured.overrideWords))) return false;
    if ((work.captured.flags & 4u) != 0) {
        Reapply_67c220(&frame.primary, 6);
        attrib::SweepFlagBit_678530(&frame.primary, 6);
    }
    if (::nfs::frontend::ContentMode::Current() != 0) {
        const int level = attrib::JunkmanSlotOperations::ReadMaxLevel(&frame.primary, 6);
        attrib::Physics_Upgrades_SetLevel(&frame.primary, 6, level);
    }
    if ((work.captured.flags & 0x10u) != 0 &&
        attrib::JunkmanSlotOperations::ReadLevel(&frame.primary, 6) == 0 &&
        attrib::JunkmanSlotOperations::ReadMaxLevel(&frame.primary, 6) > 0)
        attrib::Physics_Upgrades_SetLevel(&frame.primary, 6, 1);
    return true;
}
bool PVehicle::PrepareCreationDemand(Creation& work) {
    auto& frame = *work.frame;
    const unsigned base = Read<unsigned>(&frame.primary, 8);
    const unsigned key = Read<unsigned>(reinterpret_cast<void*>(base), 0x18);
    work.listed = sweep01::LookupInLists_681340(
        reinterpret_cast<void*>(NFS_AT(bss_0092C5B8)), key);
    if (work.listed == nullptr || Read<int>(work.listed, 4) < 1) return false;
    work.rows = Part(work.listed, 0x10);
    if (work.rows == nullptr) return false;
    const unsigned char gate = Read<unsigned char>(&frame.flags) & 1u;
    Store(&frame.emptyWord, 0, static_cast<unsigned char>(work.captured.geometry == 0));
    const unsigned emptyWord = RawWord(&frame.emptyWord);
    Store(&frame.gateOrAllocation, 0, gate);
    work.gate = RawWord(&frame.gateOrAllocation);
    BuildDemandRecord(frame.record, &frame.primary, work.gate, emptyWord);
    if ((Read<unsigned char>(frame.record, 8) & 1u) == 0) return false;
    frame.list.Initialize(0x14);
    PushFirstDemand(&frame.list, frame.record, &frame.credit);
    const auto* const reference = static_cast<const attrib::CollectionRef*>(
        attrib::Get_9a5537fe(&frame.primary));
    frame.reference.CopyFrom(reference);
    const unsigned referenceKey = Read<unsigned>(&frame.reference, 4);
    CreditByte(frame.credit, 3);
    if (referenceKey != 0) {
        attrib::CollectionHandle* const bound = CodeAt<BindReference>(0x00564d80u)(
            &frame.secondary, &frame.reference, 0, nullptr);
        void* const record = BuildSecondDemand(frame.secondRecord, bound, work.gate, &frame.credit);
        using PushBack = void NFS_THISCALL(void*, const void*);
        CodeAt<PushBack>(0x00683650u)(&frame.list, record);
        CreditByte(frame.credit, 3);
        attrib::HandleReleaseWithReply(&frame.secondary);
    }
    return true;
}
void PVehicle::ConstructAdmittedVehicle(Creation& work) {
    auto& frame = *work.frame;
    void* const owner = reinterpret_cast<void*>(frame.owner);
    if (!VehicleBudgetPolicy::MakeRoom(owner, &frame.list)) return;
    stl::ListClear_674280(&frame.list);
    const unsigned explicitWords = frame.overrideWords;
    void* words = nullptr;
    frame.resolved[0] = 0;
    frame.resolved[1] = 0;
    frame.resolved[2] = 0;
    if (explicitWords != 0) words = reinterpret_cast<void*>(explicitWords);
    else if ((Read<unsigned char>(&frame.flags) & 8u) != 0 &&
        ResolveHandleWords_679580(&frame.primary, const_cast<unsigned*>(frame.resolved)))
        words = const_cast<unsigned*>(frame.resolved);
    const unsigned where = frame.position;
    if (sim::RigidBodyBudget::CanSpawn(reinterpret_cast<const float*>(where), 1) == 0) return;
    void* const requester = reinterpret_cast<void*>(frame.owner);
    unsigned ownerReply = 0;
    if (requester != nullptr) {
        using QueryOwner = unsigned NFS_THISCALL(void*);
        const void* const table = Read<void*>(requester);
        ownerReply = Read<QueryOwner*>(table, 4)(requester);
    }
    void* const allocation = reinterpret_cast<memory::FastMem*>(NFS_AT(fastMemoryPool))->Allocate(0x1ac, nullptr);
    frame.gateOrAllocation = reinterpret_cast<unsigned>(allocation);
    CreditByte(frame.credit, 5);
    void* built = nullptr;
    if (allocation != nullptr)
        built = ConstructVehicle(allocation, &frame, work.listed, work.rows, words, ownerReply);
    const bool notify = (Read<unsigned char>(&frame.flags) & 2u) != 0;
    CreditByte(frame.credit, 3);
    if (notify) NotifyCreatedVehicle(&frame, built);
    work.reply = built != nullptr ? Part(built, 0x2c) : nullptr;
}

void PVehicle::FinishCreation(Creation& work) {
    auto& frame = *work.frame;
    if (work.demandReady) {
        const bool held = Read<void*>(&frame.reference, 8) != nullptr;
        CreditByte(frame.credit, 2);
        if (held) frame.reference.Release();
        CreditByte(frame.credit, 0);
        stl::ElementFree_680810(&frame.list);
    }
    frame.credit = -1;
    attrib::HandleReleaseWithReply(&frame.primary);
}
void PVehicle::RunCreation(void* payload) {
    auto& work = *static_cast<Creation*>(payload);
    CaptureCreationSource(work);
    if (PrepareCreationCustomization(work) && PrepareCreationDemand(work)) {
        work.demandReady = true;
        ConstructAdmittedVehicle(work);
    }
    FinishCreation(work);
    work.completed = true;
}
void PVehicle::ReleaseCreationPrimary(void* payload) {
    auto& work = *static_cast<Creation*>(payload);
    attrib::HandleRelease(&work.frame->primary);
}
void PVehicle::RollbackCreationOnceFlag(void*) {
    void* const global = reinterpret_cast<void*>(NFS_AT(bss_0092C8F0));
    Store(global, 0, Read<unsigned>(global) & ~1u);
}
void PVehicle::ReleaseCreationList(void* payload) {
    auto& work = *static_cast<Creation*>(payload);
    stl::ElementFree_680810(&work.frame->list);
}
void PVehicle::ReleaseCreationReference(void* payload) {
    auto& work = *static_cast<Creation*>(payload);
    if (Read<void*>(&work.frame->reference, 8) != nullptr)
        work.frame->reference.Release();
}
void PVehicle::ReleaseCreationSecondary(void* payload) {
    auto& work = *static_cast<Creation*>(payload);
    attrib::HandleRelease(&work.frame->secondary);
}
void PVehicle::ReleaseCreationAllocation(void* payload) {
    auto& work = *static_cast<Creation*>(payload);
    memory::FastMem::ReleaseBlock(reinterpret_cast<void*>(work.frame->gateOrAllocation), 0x1ac);
}
void PVehicle::UnwindCreation(void* payload) {
    auto& work = *static_cast<Creation*>(payload);
    if (work.completed) return;
    void (*release)(void*) = nullptr;
    switch (work.frame->credit) {
    case 5: CreditByte(work.frame->credit, 3); release = ReleaseCreationAllocation; break;
    case 4: CreditByte(work.frame->credit, 3); release = ReleaseCreationSecondary; break;
    case 3: CreditByte(work.frame->credit, 2); release = ReleaseCreationReference; break;
    case 2: CreditByte(work.frame->credit, 0); release = ReleaseCreationList; break;
    case 1: CreditByte(work.frame->credit, 0); release = RollbackCreationOnceFlag; break;
    case 0:
        work.frame->credit = -1;
        ReleaseCreationPrimary(payload);
        return;
    default: return;
    }
    platform::RunWithRuntimeCleanup(release, UnwindCreation, payload);
}
void* PVehicle::CreateIncoming(CreationFrame* frame, volatile unsigned* incoming) {
    static_assert(sizeof(CreationFrame) == 0xac);
    static_assert(offsetof(CreationFrame, primary) == 4);
    static_assert(offsetof(CreationFrame, gateOrAllocation) == 0x18);
    static_assert(offsetof(CreationFrame, reference) == 0x1c);
    static_assert(offsetof(CreationFrame, list) == 0x28);
    static_assert(offsetof(CreationFrame, emptyWord) == 0x34);
    static_assert(offsetof(CreationFrame, geometry) == 0x54);
    static_assert(offsetof(CreationFrame, source) == 0x5c);
    static_assert(offsetof(CreationFrame, position) == 0x60);
    static_assert(offsetof(CreationFrame, owner) == 0x68);
    static_assert(offsetof(CreationFrame, overrideWords) == 0x6c);
    static_assert(offsetof(CreationFrame, flags) == 0x70);
    static_assert(offsetof(CreationFrame, record) == 0x74);
    static_assert(offsetof(CreationFrame, secondary) == 0x80);
    static_assert(offsetof(CreationFrame, secondRecord) == 0x94);
    static_assert(offsetof(CreationFrame, credit) == 0xa8);
    Creation work{frame, incoming, {}, 0, nullptr, nullptr, nullptr, false, false};
    platform::RunWithRuntimeCleanup(RunCreation, UnwindCreation, &work);
    return work.reply;
}
void* PVehicle::Create(const VehicleCreationSource& source) {
    CreationFrame frame;
    frame.credit = -1;
    volatile unsigned incoming[3] = {
        source.typeName, source.kind, reinterpret_cast<unsigned>(source.parameters)};
    return CreateIncoming(&frame, incoming);
}
void* PVehicle::CreateEntry(unsigned, unsigned, const void*) {
    asm volatile(
        "sub $172,%%esp\n\t.cfi_def_cfa_offset 176\n\tmovl $-1,168(%%esp)\n\t"
        "push %%ebx\n\t.cfi_def_cfa_offset 180\n\t.cfi_offset 3,-180\n\t"
        "push %%ebp\n\t.cfi_def_cfa_offset 184\n\t.cfi_offset 5,-184\n\t"
        "push %%esi\n\t.cfi_def_cfa_offset 188\n\t.cfi_offset 6,-188\n\t"
        "push %%edi\n\t.cfi_def_cfa_offset 192\n\t.cfi_offset 7,-192\n\t"
        "push %%ebp\n\t.cfi_def_cfa_offset 196\n\t.cfi_offset 5,-196\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\tsub $8,%%esp\n\t"
        "lea 196(%%ebp),%%eax\n\tpush %%eax\n\tlea 20(%%ebp),%%eax\n\tpush %%eax\n\t"
        "call %P[body]\n\tmov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,192\n\t"
        "pop %%edi\n\t.cfi_restore 7\n\t.cfi_def_cfa_offset 188\n\tpop %%esi\n\t.cfi_restore 6\n\t"
        ".cfi_def_cfa_offset 184\n\tpop %%ebp\n\t.cfi_def_cfa_offset 180\n\tpop %%ebx\n\t.cfi_restore 3\n\t"
        ".cfi_def_cfa_offset 176\n\tadd $172,%%esp\n\t.cfi_def_cfa_offset 4\n\tret"
        : : [body] "i"(&PVehicle::CreateIncoming) : "memory");
}
} // namespace nfs::car
NFS_BIND_CODE(0x00689820, nfs::car::PVehicle::CreateEntry);
NFS_DIAGNOSTIC_CODE(0x00689820, nfs::car::PVehicle::CreateEntry);
