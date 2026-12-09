#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/message/events/arena_storage.h"
#include "game/message/events/random_trigger_event.h"
#include "game/message/events/event_scratch.h"

#include "core/hook.h"
#include "platform/native_frame_unwind.h"
#include "game/world/triggers/wtrigger.h"
#include "game/message/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::message {
namespace {
using Word = unsigned __attribute__((may_alias));

unsigned Read(const volatile unsigned& source) {
    const unsigned value = source;
    asm volatile("" ::: "memory");
    return value;
}
void StoreWeight(volatile RandomTriggerEvent::Choice& choice, unsigned bits) {
    *reinterpret_cast<volatile Word*>(&choice.weight) = bits;
}
struct __attribute__((may_alias)) ConstructionCells {
    unsigned returnAddress;
    unsigned volatile values[9];
};

__attribute__((noinline, noipa, force_align_arg_pointer))
unsigned long long Construct(RandomTriggerEvent* storage, ConstructionCells* cells,
                             unsigned* keyReply) {
    auto* const self = static_cast<volatile RandomTriggerEvent*>(storage);
    const unsigned firstWeight = Read(cells->values[1]);
    void* const first = reinterpret_cast<void*>(Read(cells->values[0]));
    self->choices[0].trigger = first;
    void* const second = reinterpret_cast<void*>(Read(cells->values[2]));
    StoreWeight(self->choices[0], firstWeight);
    const unsigned secondWeight = Read(cells->values[3]);
    self->choices[1].trigger = second;
    void* const third = reinterpret_cast<void*>(Read(cells->values[4]));
    StoreWeight(self->choices[1], secondWeight);
    const unsigned thirdWeight = Read(cells->values[5]);
    self->choices[2].trigger = third;
    void* const fourth = reinterpret_cast<void*>(Read(cells->values[6]));
    StoreWeight(self->choices[2], thirdWeight);
    const unsigned fourthWeight = Read(cells->values[7]);
    self->choices[3].trigger = fourth;
    const unsigned key = Read(cells->values[8]);
    self->event.bytes = 0x30;
    self->event.vtable = NFS_AT(rdata_008A6C5C, offsetof(::nfs::copy::Rdata_008A6C5C, field_10));
    StoreWeight(self->choices[3], fourthWeight);
    self->subjectKey = key;
    *keyReply = key;
    return (static_cast<unsigned long long>(fourthWeight) << 32) |
           reinterpret_cast<unsigned>(storage);
}

struct __attribute__((may_alias)) RetirementFrame {
    unsigned savedEsi;
    float volatile chance;
    float volatile throughSecond;
    unsigned volatile drawOrThroughThird;
    RandomTriggerEvent* volatile self;
    unsigned volatile previous;
    unsigned handler;
    unsigned volatile state;
};
static_assert(offsetof(RetirementFrame, chance) == 4);
static_assert(offsetof(RetirementFrame, throughSecond) == 8);
static_assert(offsetof(RetirementFrame, drawOrThroughThird) == 0x0c);
static_assert(offsetof(RetirementFrame, self) == 0x10);
static_assert(offsetof(RetirementFrame, previous) == 0x14);
static_assert(offsetof(RetirementFrame, state) == 0x1c);
static_assert(sizeof(RetirementFrame) == 0x20);

bool AtOrBelow(unsigned status) {
    // TEST AH,41h followed by JP: one condition bit chooses, unordered does not.
    const unsigned masked = status & 0x4100u;
    return masked == 0x0100u || masked == 0x4000u;
}

__attribute__((noinline, noipa, force_align_arg_pointer))
unsigned long long SelectTrigger(RetirementFrame* frame, unsigned incomingEdx,
                                 void** selectedReply) {
    auto* const self = static_cast<volatile RandomTriggerEvent*>(frame->self);
    self->event.vtable = NFS_AT(rdata_008A6C5C, offsetof(::nfs::copy::Rdata_008A6C5C, field_10));
    // IMUL keeps the low DWORD; the masked SAR result equals these 16 bits.
    const unsigned multiplier = Read(*reinterpret_cast<volatile Word*>(NFS_AT(data_00901AD0)));
    const unsigned previous = Read(*reinterpret_cast<volatile Word*>(NFS_AT(data_00901ACC)));
    const unsigned product = multiplier * previous;
    const unsigned draw = (product >> 8) & 0xffffu;
    frame->drawOrThroughThird = draw;
    *reinterpret_cast<volatile Word*>(NFS_AT(data_00901ACC)) = product & 0xffffu;
    // State zero begins after the actual scratch FILD, before either scaling.
    asm volatile("fildl %[draw]\n\tmovl $0,%[state]\n\t"
                 "fmuls %[unit]\n\tfmuls %[hundred]\n\tfstps %[chance]"
        : [state] "=m"(frame->state), [chance] "=m"(frame->chance)
        : [draw] "m"(frame->drawOrThroughThird),
          [unit] "m"(*reinterpret_cast<const float*>(NFS_AT(earlySharedFloatHundred))),
          [hundred] "m"(*reinterpret_cast<const float*>(NFS_AT(sharedFixed16Unit)))
        : "memory", "st");

    unsigned status = draw;
    // The first bound stays extended. The second is stored without popping;
    // the third adds to that still-wide sum before its own binary32 store.
    asm volatile("flds %[first]\n\tfld %%st(0)\n\tfadds %[secondWeight]\n\t"
                 "fsts %[second]\n\tfadds %[thirdWeight]\n\tfstps %[third]\n\t"
                 "flds %[chance]\n\tfcomp %%st(1)\n\tfnstsw %%ax\n\tfstp %%st(0)"
        : "+a"(status), [second] "=m"(frame->throughSecond),
          [third] "=m"(frame->drawOrThroughThird)
        : [first] "m"(self->choices[0].weight), [secondWeight] "m"(self->choices[1].weight),
          [thirdWeight] "m"(self->choices[2].weight), [chance] "m"(frame->chance)
        : "memory", "st", "st(1)", "st(2)");

    void* selected = nullptr;
    if (AtOrBelow(status)) {
        selected = self->choices[0].trigger;
    } else {
        asm volatile("flds %[chance]\n\tfcomps %[second]\n\tfnstsw %%ax"
            : "+a"(status) : [chance] "m"(frame->chance),
              [second] "m"(frame->throughSecond) : "memory", "st");
        if (AtOrBelow(status)) {
            selected = self->choices[1].trigger;
        } else {
            asm volatile("flds %[chance]\n\tfcomps %[third]\n\tfnstsw %%ax"
                : "+a"(status) : [chance] "m"(frame->chance),
                  [third] "m"(frame->drawOrThroughThird) : "memory", "st");
            if (AtOrBelow(status)) {
                selected = self->choices[2].trigger;
            } else {
                asm volatile("flds %[third]\n\tfadds %[fourth]\n\t"
                             "fcomps %[chance]\n\tfnstsw %%ax"
                    : "+a"(status) : [third] "m"(frame->drawOrThroughThird),
                      [fourth] "m"(self->choices[3].weight),
                      [chance] "m"(frame->chance) : "memory", "st");
                if ((status & 0x0100u) == 0) selected = self->choices[3].trigger;
            }
        }
    }
    // A selected null trigger terminates selection; it does not try another bin.
    *selectedReply = selected;
    return (static_cast<unsigned long long>(incomingEdx) << 32) | status;
}

__attribute__((noinline, noipa, force_align_arg_pointer))
unsigned long long TakeCallbackStorage(unsigned incomingEdx, unsigned* nextReply) {
    auto* const cursor = reinterpret_cast<volatile Word*>(::nfs::message::EventArenaCursorAddress());
    const unsigned previous = Read(*cursor);
    const unsigned next = previous + 0x30u;
    *cursor = next;
    *nextReply = next;
    return (static_cast<unsigned long long>(incomingEdx) << 32) | previous;
}

__attribute__((naked, noipa)) void UnwindRandomTriggerBase() {
    asm volatile("mov -0x10(%%ebp),%%ecx\n\tjmp " NFS_ASM_CODE(6422256) ::: "memory");
}
constexpr platform::NativeCleanupStep kRetirementSteps[] = {{-1, &UnwindRandomTriggerBase}};
constexpr platform::NativeCleanupPlan kRetirementPlan{kRetirementSteps};
} // namespace

RandomTriggerEvent* NFS_THISCALL RandomTriggerEvent::Initialize(
    RandomTriggerEvent*, void*, unsigned, void*, unsigned, void*, unsigned,
    void*, unsigned, unsigned) {
    asm volatile(
        "sub $96,%%esp\n\t.cfi_adjust_cfa_offset 96\n\t"
        "lea 92(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "lea 100(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[construct]\n\t"
        "add $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tmov 92(%%esp),%%ecx\n\t"
        "lea 96(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -96\n\tret $36"
        :: [construct] "i"(&Construct) : "memory", "cc");
}

void NFS_THISCALL RandomTriggerEvent::Release(RandomTriggerEvent*) {
    asm volatile(
        "push $-1\n\t.cfi_adjust_cfa_offset 4\n\tpush $%c[handler]\n\t.cfi_adjust_cfa_offset 4\n\t"
        "mov %%fs:0,%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tmov %%esp,%%fs:0\n\t"
        "sub $16,%%esp\n\t.cfi_adjust_cfa_offset 16\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-36\n\t"
        "mov %%ecx,%%esi\n\tmov %%esi,16(%%esp)\n\t"
        "sub $96,%%esp\n\t.cfi_adjust_cfa_offset 96\n\t"
        "lea 92(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\tlea 104(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[select]\n\t"
        "add $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tmov 92(%%esp),%%ecx\n\t"
        "lea 96(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -96\n\ttest %%ecx,%%ecx\n\tje 1f\n\t"
        "mov 40(%%esi),%%edx\n\tpush %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[fire]\n\t.cfi_adjust_cfa_offset -4\n\t"
        "1: mov 20(%%esp),%%ecx\n\tmovl $%c[base],(%%esi)\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tmov %%ecx,%%fs:0\n\t"
        "add $28,%%esp\n\t.cfi_adjust_cfa_offset -28\n\tret"
        :: [handler] "i"(&platform::NativeCleanupHandler<kRetirementPlan>), [select] "i"(&SelectTrigger),
           [fire] "i"(&::nfs::world::WTrigger::FireEvents),
           [base] "i"(NFS_AT(rdata_008A66F8)) : "memory", "cc");
}

RandomTriggerEvent* NFS_THISCALL RandomTriggerEvent::Delete(RandomTriggerEvent*, unsigned) {
    asm volatile(
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "mov %%ecx,%%esi\n\tcall %P[release]\n\ttestb $1,8(%%esp)\n\tje 1f\n\t"
        "mov %[retired],%%ecx\n\tmov 4(%%esi),%%eax\n\tadd %%eax,%%ecx\n\t"
        "mov %%ecx,%[retired]\n\t1: mov %%esi,%%eax\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret $4"
        : [retired] "+m"(*reinterpret_cast<volatile Word*>(::nfs::message::EventArenaRetirementAddress()))
        : [release] "i"(&Release) : "memory", "cc");
}

void RandomTriggerEvent::Make(const void*) {
    asm volatile(
        "sub $96,%%esp\n\t.cfi_adjust_cfa_offset 96\n\t"
        "lea 92(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[take]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tmov 92(%%esp),%%ecx\n\t"
        "lea 96(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -96\n\ttest %%eax,%%eax\n\tje 1f\n\t"
        // The four live floats and conditional homes interleave source reads.
        "mov 4(%%esp),%%ecx\n\tflds 32(%%ecx)\n\tmov %[key],%%edx\n\tflds 24(%%ecx)\n\t"
        "push %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 3,-8\n\t"
        "flds 16(%%ecx)\n\tmov 12(%%ecx),%%ebx\n\tflds 8(%%ecx)\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-12\n\t"
        "mov 28(%%ecx),%%esi\n\tpush %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-16\n\t"
        "mov 20(%%ecx),%%edi\n\tmov 4(%%ecx),%%ecx\n\tfstps 12(%%eax)\n\t"
        "mov %%edi,24(%%eax)\n\tfstps 20(%%eax)\n\t"
        "pop %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 7\n\t"
        "mov %%esi,32(%%eax)\n\tfstps 28(%%eax)\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\t"
        "mov %%ebx,16(%%eax)\n\tfstps 36(%%eax)\n\tmovl $48,4(%%eax)\n\t"
        "movl $%c[table],(%%eax)\n\tmov %%ecx,8(%%eax)\n\tmov %%edx,40(%%eax)\n\t"
        "pop %%ebx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 3\n\t1: ret"
        :: [take] "i"(&TakeCallbackStorage),
           [key] "m"(static_cast<volatile unsigned&>(EventScratch::Word(EventScratch::Slot::SourceKey))),
           [table] "i"(NFS_AT(rdata_008A6C5C, offsetof(::nfs::copy::Rdata_008A6C5C, field_10)))
        : "memory", "cc");
}

unsigned RandomTriggerEvent::Name() { return NFS_AT(rdata_008A6C74); }

void RandomTriggerEvent::PublishLua(RandomTriggerEvent* storage,
                                    void* first, unsigned firstWeightBits,
                                    void* second, unsigned secondWeightBits,
                                    void* third, unsigned thirdWeightBits,
                                    void* fourth, unsigned fourthWeightBits, unsigned key) {
    auto* const self = static_cast<volatile RandomTriggerEvent*>(storage);
    self->choices[0].trigger = first;
    StoreWeight(self->choices[0], firstWeightBits);
    self->choices[3].trigger = fourth;
    self->choices[1].trigger = second;
    StoreWeight(self->choices[1], secondWeightBits);
    self->subjectKey = key;
    self->choices[2].trigger = third;
    self->event.bytes = 0x30;
    self->event.vtable = NFS_AT(rdata_008A6C5C, offsetof(::nfs::copy::Rdata_008A6C5C, field_10));
    StoreWeight(self->choices[2], thirdWeightBits);
    StoreWeight(self->choices[3], fourthWeightBits);
}
} // namespace nfs::message

NFS_BIND_CODE(0x00622010, nfs::message::RandomTriggerEvent::Initialize);
NFS_DIAGNOSTIC_CODE(0x00622010, nfs::message::RandomTriggerEvent::Initialize);
NFS_BIND_CODE(0x00622070, nfs::message::RandomTriggerEvent::Release);
NFS_DIAGNOSTIC_CODE(0x00622070, nfs::message::RandomTriggerEvent::Release);
NFS_BIND_CODE(0x0062cb60, nfs::message::RandomTriggerEvent::Delete);
NFS_DIAGNOSTIC_CODE(0x0062cb60, nfs::message::RandomTriggerEvent::Delete);
NFS_BIND_CODE(0x0062cb90, nfs::message::RandomTriggerEvent::Make);
NFS_DIAGNOSTIC_CODE(0x0062cb90, nfs::message::RandomTriggerEvent::Make);
NFS_BIND_CODE(0x00622160, nfs::message::RandomTriggerEvent::Name);
NFS_DIAGNOSTIC_CODE(0x00622160, nfs::message::RandomTriggerEvent::Name);
NFS_BIND_CODE(0x00876ee0, nfs::message::UnwindRandomTriggerBase);
NFS_DIAGNOSTIC_CODE(0x00876ee0, nfs::message::UnwindRandomTriggerBase);
