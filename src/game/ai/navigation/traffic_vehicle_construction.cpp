#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/ai/navigation/aivehicletraffic.h"
#include "core/hook.h"
#include "game/sim/registered_interface.h"
#include "game/stl/algorithms/sortedmap.h"
#include "platform/runtime_cleanup.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs {
unsigned HashString(const char* text);
}
namespace nfs::attrib {
void NFS_THISCALL AIVehicle_SetGoal(void*, const unsigned*);
}

namespace nfs::ai {

// F = native E-18h. The two retired FS/handler cells are reserved, not a
// second exception registration: RuntimeCleanup owns exception dispatch.
struct __attribute__((may_alias)) AIVehicleTraffic::ConstructionFrame {
    volatile unsigned savedEdi, savedEsi, savedSelf;
    volatile unsigned previousRegistration, retiredHandler, credit;
    volatile unsigned returnAddress, paramsOrGoal;
};
struct AIVehicleTraffic::Construction {
    AIVehicleTraffic* self;
    ConstructionFrame* frame;
    unsigned phase;
    void* params;
    volatile bool completed;
};

namespace {
using Word = unsigned __attribute__((may_alias));
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
unsigned ReadWord(unsigned address) {
    return *reinterpret_cast<const volatile Word*>(address);
}
void Store(void* object, unsigned offset, unsigned value) {
    *reinterpret_cast<volatile Word*>(reinterpret_cast<unsigned>(object) + offset) = value;
}

// Save the complete owner in the original E-10h cell only after the four
// outgoing base words are present. The base consumes those raw words.
__attribute__((naked, noipa))
void InitializeTrafficBase(AIVehicleTraffic*, void*, unsigned, volatile unsigned*) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "and $-16,%%esp\n\t"
        "mov 16(%%ebp),%%eax\n\tpush $1\n\tpush %%eax\n\t"
        "push $0x3dcccccd\n\tpushl 12(%%ebp)\n\t"
        "mov 8(%%ebp),%%ecx\n\tmov 20(%%ebp),%%edx\n\t"
        "mov %%ecx,(%%edx)\n\tcall %P[base]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t"
        ".cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret\n\t"
        : : [base] "i"(&Construct_43a9a0) : "memory");
}

// The pending node/key precedes both publications to the borrowed link.
__attribute__((naked, noipa))
void RegisterTrafficInterface(sim::RegisteredInterface*, void*) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "and $-16,%%esp\n\tsub $8,%%esp\n\t"
        "mov 8(%%ebp),%%eax\n\tpush %%eax\n\t"
        "push $" NFS_ASM_CODE(4208976) "\n\t"
        "movl $" NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "+4,(%%eax)\n\t"
        "mov 12(%%ebp),%%ecx\n\tmov %%ecx,4(%%eax)\n\t"
        "call %P[insert]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t"
        ".cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret\n\t"
        : : [insert] "i"(&stl::SortedInsert8) : "memory");
}

// Native keeps the hash argument pending through credit1 and five table
// stores. Its hash result replaces true S4 after pushing that cell's address.
__attribute__((naked, noipa))
void PublishTrafficGoal(AIVehicleTraffic*, volatile unsigned*, volatile unsigned*) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "and $-16,%%esp\n\tsub $12,%%esp\n\t"
        "push $" NFS_ASM_AT(rdata_00892BC4, +0x0, 0x00892bc4) "\n\t"
        "mov 12(%%ebp),%%edx\n\tmovb $1,(%%edx)\n\t"
        "mov 8(%%ebp),%%ecx\n\t"
        "movl $" NFS_ASM_AT(rdata_00891990, +0x0, 0x00891990) "+0x368,(%%ecx)\n\t"
        "movl $" NFS_ASM_AT(rdata_00891990, +0x0, 0x00891990) "+0x360,8(%%ecx)\n\t"
        "movl $" NFS_ASM_AT(rdata_00891990, +0x0, 0x00891990) "+0x288,0x4c(%%ecx)\n\t"
        "movl $" NFS_ASM_AT(rdata_00891990, +0x0, 0x00891990) "+0x280,0x54(%%ecx)\n\t"
        "movl $" NFS_ASM_AT(rdata_00891990, +0x0, 0x00891990) "+0x278,0x73c(%%ecx)\n\t"
        "call %P[hash]\n\tadd $4,%%esp\n\t"
        "mov 16(%%ebp),%%edx\n\tpush %%edx\n\t"
        "mov 8(%%ebp),%%ecx\n\tmov %%eax,(%%edx)\n\t"
        "call %P[goal]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t"
        ".cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret\n\t"
        : : [hash] "i"(&::nfs::HashString),
            [goal] "i"(&::nfs::attrib::AIVehicle_SetGoal) : "memory");
}

// Publish F32 first, compare the retained wide sum with ordered FCOMP32.
// C0 preserves lower and unordered values; all other cases clear raw bits.
void AdvanceTrafficPhase() {
    asm volatile(
        "flds %[counter]\n\tfadds %[tenth]\n\tfsts %[counter]\n\t"
        "fcomps %[one]\n\tfnstsw %%ax\n\ttestb $1,%%ah\n\t"
        "jne 1f\n\tmovl $0,%[counter]\n\t1:"
        : [counter] "+m"(Global<volatile float>(NFS_AT(data_0090D614)))
        : [tenth] "m"(Global<const volatile float>(NFS_AT(earlySharedFloat0p1))),
          [one] "m"(Global<const volatile float>(NFS_AT(sharedUnitAndBaseInterface)))
        : "eax", "st", "cc", "memory");
}
}  // namespace

void AIVehicleTraffic::BuildConstruction(void* payload) {
    auto& operation = *static_cast<Construction*>(payload);
    auto* const self = operation.self;
    auto& frame = *operation.frame;
    void* const params = operation.params;
    InitializeTrafficBase(self, params, operation.phase, &frame.savedSelf);
    // The holder read precedes arming base cleanup, including the null case.
    const unsigned holder = ReadWord(reinterpret_cast<unsigned>(params) + 4u);
    frame.credit = 0;
    const unsigned registry = holder == 0 ? 0 : holder + 0x10u;
    auto* const link = reinterpret_cast<sim::RegisteredInterface*>(
        reinterpret_cast<unsigned>(self) + 0x73cu);
    RegisterTrafficInterface(link, reinterpret_cast<void*>(registry));
    Store(self, 0x73c, NFS_AT(rdata_0089098C, 0x204));
    PublishTrafficGoal(self, &frame.credit, &frame.paramsOrGoal);
    AdvanceTrafficPhase();
    // Native unregisters its EH frame without rewriting credit1. Keep the
    // actual cell intact and suppress RuntimeCleanup's normal cleanup call.
    operation.completed = true;
}

void AIVehicleTraffic::ReleaseConstructionInterface(void* payload) {
    auto& operation = *static_cast<Construction*>(payload);
    const unsigned self = operation.frame->savedSelf;
    reinterpret_cast<sim::RegisteredInterface*>(self + 0x73cu)->Release();
}
void AIVehicleTraffic::UnwindConstruction(void* payload) {
    auto& operation = *static_cast<Construction*>(payload);
    if (operation.completed) return;
    if (operation.frame->credit == 1) {
        operation.frame->credit = 0;
        platform::RunWithRuntimeCleanup(ReleaseConstructionInterface,
                                         UnwindConstruction, payload);
        return;
    }
    if (operation.frame->credit == 0) {
        operation.frame->credit = ~0u;
        const unsigned self = operation.frame->savedSelf;
        reinterpret_cast<AIVehicle*>(self)->Destroy();
    }
}

__attribute__((noipa, force_align_arg_pointer))
AIVehicleTraffic* AIVehicleTraffic::ConstructIncoming(
    AIVehicleTraffic* self, ConstructionFrame* frame, unsigned phase, void* params) {
    static_assert(offsetof(ConstructionFrame, savedSelf) == 8);
    static_assert(offsetof(ConstructionFrame, credit) == 0x14);
    static_assert(offsetof(ConstructionFrame, paramsOrGoal) == 0x1c);
    static_assert(sizeof(ConstructionFrame) == 0x20);
    Construction operation{self, frame, phase, params, false};
    platform::RunWithRuntimeCleanup(BuildConstruction, UnwindConstruction, &operation);
    return self;
}
AIVehicleTraffic* AIVehicleTraffic::Construct(AIVehicleTraffic* self, void* params) {
    ConstructionFrame frame;
    frame.savedSelf = reinterpret_cast<unsigned>(self);
    frame.credit = ~0u;
    const unsigned phase = ReadWord(NFS_AT(data_0090D614));
    frame.paramsOrGoal = reinterpret_cast<unsigned>(params);
    return ConstructIncoming(self, &frame, phase, params);
}

__attribute__((naked, noipa)) AIVehicleTraffic* NFS_THISCALL
AIVehicleTraffic::ConstructEntry(AIVehicleTraffic*, void*) {
    asm volatile(
        "push $-1\n\t.cfi_adjust_cfa_offset 4\n\t"
        "sub $8,%%esp\n\t.cfi_adjust_cfa_offset 8\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "mov " NFS_ASM_AT(data_0090D614, +0x0, 0x0090d614) ",%%eax\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-24\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-28\n\t"
        "mov 28(%%esp),%%edx\n\t"
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-32\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa 5,32\n\t"
        "and $-16,%%esp\n\t"
        "push %%edx\n\tpush %%eax\n\tlea 4(%%ebp),%%eax\n\t"
        "push %%eax\n\tpush %%ecx\n\tcall %P[run]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t"
        ".cfi_restore 5\n\t.cfi_def_cfa 4,28\n\t"
        "pop %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 7\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\t"
        "lea 16(%%esp),%%esp\n\t.cfi_def_cfa_offset 4\n\tret $4\n\t"
        : : [run] "i"(&AIVehicleTraffic::ConstructIncoming) : "memory");
}
}  // namespace nfs::ai

NFS_BIND_CODE(0x0043b0d0, nfs::ai::AIVehicleTraffic::ConstructEntry);
NFS_DIAGNOSTIC_CODE(0x0043b0d0, nfs::ai::AIVehicleTraffic::ConstructEntry);

namespace nfs::ai {

template <unsigned Offset>
void* NFS_THISCALL DeleteAIVehicleTrafficFromInterface(void* face, unsigned flags) {
    void* const owner = static_cast<char*>(face) - Offset;
    return AIVehicleTraffic::Delete(static_cast<AIVehicleTraffic*>(owner), flags);
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x00432200, nfs::ai::DeleteAIVehicleTrafficFromInterface<0x08u>);
NFS_DIAGNOSTIC_CODE(0x00432200, nfs::ai::DeleteAIVehicleTrafficFromInterface<0x08u>);
NFS_BIND_CODE(0x00432210, nfs::ai::DeleteAIVehicleTrafficFromInterface<0x4cu>);
NFS_DIAGNOSTIC_CODE(0x00432210, nfs::ai::DeleteAIVehicleTrafficFromInterface<0x4cu>);
NFS_BIND_CODE(0x00432220, nfs::ai::DeleteAIVehicleTrafficFromInterface<0x54u>);
NFS_DIAGNOSTIC_CODE(0x00432220, nfs::ai::DeleteAIVehicleTrafficFromInterface<0x54u>);
NFS_BIND_CODE(0x00432230, nfs::ai::DeleteAIVehicleTrafficFromInterface<0x73cu>);
NFS_DIAGNOSTIC_CODE(0x00432230, nfs::ai::DeleteAIVehicleTrafficFromInterface<0x73cu>);
