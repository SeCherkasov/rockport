#include "game/message/events/arena_storage.h"
#include "game/message/events/random_event_list.h"
#include "game/message/events/event_scratch.h"
#include "game/message/events/chunk_handlers.h"

#include "core/hook.h"
#include "platform/native_frame_unwind.h"
#include "game/message/original_data/objects.h"
#include "game/runtime/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::message {
namespace {
using Word = unsigned __attribute__((may_alias));

unsigned Read(const volatile unsigned& source) {
    const unsigned held = source;
    asm volatile("" ::: "memory");
    return held;
}
void Publish(RandomEventListEvent* storage, void* list) {
    auto* const self = static_cast<volatile RandomEventListEvent*>(storage);
    self->event.bytes = 0x10;
    self->event.vtable = NFS_AT(rdata_008A7270, offsetof(::nfs::copy::Rdata_008A7270, field_10));
    self->list = list;
}

struct __attribute__((may_alias)) ConstructionCells {
    unsigned returnAddress;
    void* volatile list;
};
__attribute__((noinline, noipa, force_align_arg_pointer))
unsigned long long Construct(RandomEventListEvent* self, ConstructionCells* cells,
                             unsigned incomingEdx, unsigned* listReply) {
    void* const list = cells->list;
    Publish(self, list);
    *listReply = reinterpret_cast<unsigned>(list);
    return (static_cast<unsigned long long>(incomingEdx) << 32) |
           reinterpret_cast<unsigned>(self);
}

struct __attribute__((may_alias)) RetirementFrame {
    unsigned savedEsi;
    RandomEventListEvent* volatile self;
    unsigned volatile previous;
    unsigned handler;
    unsigned volatile state;
};
static_assert(offsetof(RetirementFrame, self) == 4);
static_assert(offsetof(RetirementFrame, previous) == 8);
static_assert(offsetof(RetirementFrame, state) == 0x10);
static_assert(sizeof(RetirementFrame) == 0x14);

__attribute__((noinline, noipa, force_align_arg_pointer))
unsigned long long BeginRetirement(RetirementFrame* frame, unsigned incomingEdx,
                                   unsigned* choose) {
    auto* const self = static_cast<volatile RandomEventListEvent*>(frame->self);
    self->event.vtable = NFS_AT(rdata_008A7270, offsetof(::nfs::copy::Rdata_008A7270, field_10));
    void* const list = self->list;
    frame->state = 0;
    *choose = list != nullptr &&
              Read(*static_cast<const volatile Word*>(list)) != 0;
    // The native zero-count arm leaves the nonnull list pointer in EAX.
    return (static_cast<unsigned long long>(incomingEdx) << 32) |
           reinterpret_cast<unsigned>(list);
}

unsigned ArithmeticShift16(unsigned value) {
    return (value >> 16) | ((0u - (value >> 31)) << 16);
}

__attribute__((noinline, noipa, force_align_arg_pointer))
unsigned long long ResetAndDraw(RandomEventListEvent* storage, unsigned* countReply) {
    volatile unsigned* const scratch = EventScratch::Words();
    for (unsigned index = 0; index != EventScratch::kWordCount; ++index) scratch[index] = 0;
    auto* const self = static_cast<volatile RandomEventListEvent*>(storage);
    void* const list = self->list;
    const unsigned count = Read(*static_cast<const volatile Word*>(list));
    const unsigned multiplier = Read(*reinterpret_cast<volatile Word*>(NFS_AT(data_00901AD0)));
    const unsigned previous = Read(*reinterpret_cast<volatile Word*>(NFS_AT(data_00901ACC)));
    const unsigned product = multiplier * previous;
    const unsigned draw = (product >> 8) & 0xffffu;
    const unsigned chosen = ArithmeticShift16(draw * count);
    const unsigned nextState = product & 0xffffu;
    *countReply = count;
    // Publication is deferred until the raw caller has pushed zero and index.
    return (static_cast<unsigned long long>(nextState) << 32) | chosen;
}

struct __attribute__((may_alias)) CallbackCells {
    unsigned returnAddress;
    const void* volatile source;
};
__attribute__((noinline, noipa, force_align_arg_pointer))
unsigned long long PublishCallback(unsigned incomingEdx, CallbackCells* cells,
                                   unsigned* ecxReply) {
    auto* const cursor = reinterpret_cast<volatile Word*>(::nfs::message::EventArenaCursorAddress());
    const unsigned previous = Read(*cursor);
    const unsigned next = previous + 0x10u;
    *cursor = next;
    unsigned ecx = next;
    if (previous != 0) {
        const void* const source = cells->source;
        void* const list = *reinterpret_cast<void* const volatile*>(
            static_cast<const unsigned char*>(source) + 4);
        Publish(reinterpret_cast<RandomEventListEvent*>(previous), list);
        ecx = reinterpret_cast<unsigned>(list);
    }
    *ecxReply = ecx;
    return (static_cast<unsigned long long>(incomingEdx) << 32) | previous;
}

__attribute__((naked, noipa)) void UnwindRandomListBase() {
    asm volatile("mov -0x10(%%ebp),%%ecx\n\tjmp " NFS_ASM_CODE(6422256) ::: "memory");
}
constexpr platform::NativeCleanupStep kRetirementSteps[] = {{-1, &UnwindRandomListBase}};
constexpr platform::NativeCleanupPlan kRetirementPlan{kRetirementSteps};
} // namespace

RandomEventListEvent* NFS_THISCALL RandomEventListEvent::Initialize(RandomEventListEvent*, void*) {
    asm volatile(
        "sub $96,%%esp\n\t.cfi_adjust_cfa_offset 96\n\t"
        "lea 92(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\tlea 104(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[construct]\n\tadd $16,%%esp\n\t.cfi_adjust_cfa_offset -16\n\t"
        "mov 92(%%esp),%%ecx\n\tlea 96(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -96\n\tret $4"
        :: [construct] "i"(&Construct) : "memory", "cc");
}

void NFS_THISCALL RandomEventListEvent::Release(RandomEventListEvent*) {
    asm volatile(
        "push $-1\n\t.cfi_adjust_cfa_offset 4\n\tpush $%c[handler]\n\t.cfi_adjust_cfa_offset 4\n\t"
        "mov %%fs:0,%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tmov %%esp,%%fs:0\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-24\n\t"
        "mov %%ecx,%%esi\n\tmov %%esi,4(%%esp)\n\t"
        "sub $96,%%esp\n\t.cfi_adjust_cfa_offset 96\n\t"
        "lea 92(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\tlea 104(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[begin]\n\t"
        "add $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tcmpl $0,92(%%esp)\n\t"
        "lea 96(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -96\n\tje 1f\n\t"
        "xor %%eax,%%eax\n\tpush %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-28\n\t"
        "sub $96,%%esp\n\t.cfi_adjust_cfa_offset 96\n\t"
        "lea 92(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[draw]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tmov 92(%%esp),%%ecx\n\t"
        "lea 96(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -96\n\tmov $%c[scratchEnd],%%edi\n\t"
        // State publication is between the second and third physical PUSHes.
        "push $0\n\t.cfi_adjust_cfa_offset 4\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "mov %%edx,%[state]\n\tmov 8(%%esi),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[dispatch]\n\tadd $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
        "pop %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 7\n\t"
        "1: mov 8(%%esp),%%ecx\n\tmovl $%c[base],(%%esi)\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tmov %%ecx,%%fs:0\n\t"
        "add $16,%%esp\n\t.cfi_adjust_cfa_offset -16\n\tret"
        : [state] "+m"(*reinterpret_cast<volatile Word*>(NFS_AT(data_00901ACC)))
        : [handler] "i"(&platform::NativeCleanupHandler<kRetirementPlan>), [begin] "i"(&BeginRetirement), [draw] "i"(&ResetAndDraw),
          [dispatch] "i"(&chunk_handlers::DispatchListEntry),
          [scratchEnd] "i"(EventScratch::EndImmediate()), [base] "i"(NFS_AT(rdata_008A66F8))
        : "memory", "cc");
}

RandomEventListEvent* NFS_THISCALL RandomEventListEvent::Delete(RandomEventListEvent*, unsigned) {
    asm volatile(
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "mov %%ecx,%%esi\n\tcall %P[release]\n\ttestb $1,8(%%esp)\n\tje 1f\n\t"
        "mov %[retired],%%ecx\n\tmov 4(%%esi),%%eax\n\tadd %%eax,%%ecx\n\t"
        "mov %%ecx,%[retired]\n\t1: mov %%esi,%%eax\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret $4"
        : [retired] "+m"(*reinterpret_cast<volatile Word*>(::nfs::message::EventArenaRetirementAddress()))
        : [release] "i"(&Release) : "memory", "cc");
}

RandomEventListEvent* RandomEventListEvent::Make(const void*) {
    asm volatile(
        "sub $96,%%esp\n\t.cfi_adjust_cfa_offset 96\n\t"
        "lea 92(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "lea 100(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[publish]\n\t"
        "add $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tmov 92(%%esp),%%ecx\n\t"
        "lea 96(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -96\n\tret"
        :: [publish] "i"(&PublishCallback) : "memory", "cc");
}

unsigned RandomEventListEvent::Name() { return NFS_AT(rdata_008A7288); }
} // namespace nfs::message

NFS_BIND_CODE(0x00624440, nfs::message::RandomEventListEvent::Initialize);
NFS_DIAGNOSTIC_CODE(0x00624440, nfs::message::RandomEventListEvent::Initialize);
NFS_BIND_CODE(0x0063ae80, nfs::message::RandomEventListEvent::Release);
NFS_DIAGNOSTIC_CODE(0x0063ae80, nfs::message::RandomEventListEvent::Release);
NFS_BIND_CODE(0x00641810, nfs::message::RandomEventListEvent::Delete);
NFS_DIAGNOSTIC_CODE(0x00641810, nfs::message::RandomEventListEvent::Delete);
NFS_BIND_CODE(0x00630030, nfs::message::RandomEventListEvent::Make);
NFS_DIAGNOSTIC_CODE(0x00630030, nfs::message::RandomEventListEvent::Make);
NFS_BIND_CODE(0x00624460, nfs::message::RandomEventListEvent::Name);
NFS_DIAGNOSTIC_CODE(0x00624460, nfs::message::RandomEventListEvent::Name);
NFS_BIND_CODE(0x00879440, nfs::message::UnwindRandomListBase);
NFS_DIAGNOSTIC_CODE(0x00879440, nfs::message::UnwindRandomListBase);
