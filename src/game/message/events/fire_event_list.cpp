#include "game/message/events/arena_storage.h"
#include "game/message/events/fire_event_list.h"
#include "game/message/events/event_scratch.h"

#include "core/hook.h"
#include "platform/native_frame_unwind.h"
#include "game/message/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::message {
// Accepted named provider: its public front has one formal argument. The
// original callers still transport a second physical flag word below it.
void FireEventList_633f40(void* list);
namespace {
using Word = unsigned __attribute__((may_alias));

// The native SETNE writes only CL/AL; the upper three flag bytes survive.
unsigned BooleanWord(unsigned flag) {
    return (flag & 0xffffff00u) | static_cast<unsigned>(flag != 0);
}

struct __attribute__((may_alias)) LifetimeFrame {
    unsigned savedEsi;
    FireEventListEvent* volatile self;
    unsigned volatile previous;
    unsigned handler;
    unsigned volatile state;
    unsigned returnAddress;
    void* volatile list;
    unsigned volatile fireOnRetire;
    unsigned volatile fireFlag;
};
static_assert(offsetof(LifetimeFrame, self) == 4);
static_assert(offsetof(LifetimeFrame, previous) == 8);
static_assert(offsetof(LifetimeFrame, state) == 0x10);
static_assert(offsetof(LifetimeFrame, list) == 0x18);
static_assert(offsetof(LifetimeFrame, fireOnRetire) == 0x1c);
static_assert(offsetof(LifetimeFrame, fireFlag) == 0x20);

struct ConstructionPacket { unsigned flag, fire; };
__attribute__((noinline, noipa, force_align_arg_pointer))
unsigned long long PrepareConstruction(LifetimeFrame* frame, ConstructionPacket* packet) {
    auto* const self = static_cast<volatile FireEventListEvent*>(frame->self);
    // 63855D publishes the size before borrowing the three original cells.
    self->event.bytes = 0x20;
    void* const list = frame->list;
    const unsigned fireOnRetire = frame->fireOnRetire;
    const unsigned flag = frame->fireFlag;
    frame->state = 0;
    self->event.vtable = NFS_AT(rdata_008A7C20);
    self->list = list;
    self->fireOnRetire = fireOnRetire;
    self->fireFlag = flag;
    packet->flag = BooleanWord(flag);
    packet->fire = list != nullptr && fireOnRetire == 0;
    return (static_cast<unsigned long long>(fireOnRetire) << 32) |
           reinterpret_cast<unsigned>(list);
}

__attribute__((noinline, noipa, force_align_arg_pointer))
unsigned long long BeginRetirement(LifetimeFrame* frame, unsigned incomingEdx,
                                  unsigned* fire) {
    auto* const self = static_cast<volatile FireEventListEvent*>(frame->self);
    self->event.vtable = NFS_AT(rdata_008A7C20);
    const unsigned list = reinterpret_cast<unsigned>(self->list);
    frame->state = 0;
    unsigned gate = list;
    if (gate != 0) gate = self->fireOnRetire;
    *fire = gate != 0;
    // Every skipped arm's last TEST operand is zero.
    return (static_cast<unsigned long long>(incomingEdx) << 32) | gate;
}

__attribute__((noinline, noipa, force_align_arg_pointer))
unsigned long long ResetAndPrepareFire(FireEventListEvent* heldSelf) {
    volatile unsigned* const scratch = EventScratch::Words();
    for (unsigned index = 0; index != EventScratch::kWordCount; ++index) scratch[index] = 0;
    auto* const self = static_cast<volatile FireEventListEvent*>(heldSelf);
    // Both reads occur after clearing, flag first; list is not the gate snapshot.
    const unsigned flag = self->fireFlag;
    void* const list = self->list;
    return (static_cast<unsigned long long>(reinterpret_cast<unsigned>(list)) << 32) |
           BooleanWord(flag);
}

__attribute__((noinline, noipa, force_align_arg_pointer))
unsigned long long TakeFactoryStorage(unsigned incomingEdx, unsigned* allocation) {
    auto* const cursor = reinterpret_cast<volatile Word*>(::nfs::message::EventArenaCursorAddress());
    const unsigned previous = *cursor;
    const unsigned next = previous + 0x20u;
    *cursor = next;
    *allocation = previous;
    return (static_cast<unsigned long long>(incomingEdx) << 32) | next;
}

__attribute__((naked, noipa)) void UnwindConstructionBase() {
    asm volatile("mov -0x10(%%ebp),%%ecx\n\tjmp " NFS_ASM_CODE(6422256) ::: "memory");
}
__attribute__((naked, noipa)) void UnwindRetirementBase() {
    asm volatile("mov -0x10(%%ebp),%%ecx\n\tjmp " NFS_ASM_CODE(6422256) ::: "memory");
}
__attribute__((naked, noipa)) void AccountFactoryStorage() {
    // 878D30 leaves 0x14 pending, although the arena stride is 0x20.
    asm volatile("push $20\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "mov -0x10(%%ebp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
                 :: "i"(&EventArena::Account) : "memory", "cc");
}
constexpr platform::NativeCleanupStep kConstructionSteps[] = {{-1, &UnwindConstructionBase}};
constexpr platform::NativeCleanupPlan kConstructionPlan{kConstructionSteps};
constexpr platform::NativeCleanupStep kRetirementSteps[] = {{-1, &UnwindRetirementBase}};
constexpr platform::NativeCleanupPlan kRetirementPlan{kRetirementSteps};
constexpr platform::NativeCleanupStep kFactorySteps[] = {{-1, &AccountFactoryStorage}};
constexpr platform::NativeCleanupPlan kFactoryPlan{kFactorySteps};
} // namespace

FireEventListEvent* NFS_THISCALL FireEventListEvent::Initialize(
    FireEventListEvent*, void*, unsigned, unsigned) {
    asm volatile(
        "push $-1\n\t.cfi_adjust_cfa_offset 4\n\tpush $%c[handler]\n\t.cfi_adjust_cfa_offset 4\n\t"
        "mov %%fs:0,%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tmov %%esp,%%fs:0\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-24\n\t"
        "mov %%ecx,%%esi\n\tmov %%esi,4(%%esp)\n\t"
        "sub $96,%%esp\n\t.cfi_adjust_cfa_offset 96\n\t"
        "lea 88(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "lea 100(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[prepare]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "mov 88(%%esp),%%ecx\n\tcmpl $0,92(%%esp)\n\t"
        "lea 96(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -96\n\tje 1f\n\t"
        // Both words occupy the original outgoing cells after the C++ stage.
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[fire]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "1: mov 8(%%esp),%%ecx\n\tmov %%esi,%%eax\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tmov %%ecx,%%fs:0\n\t"
        "add $16,%%esp\n\t.cfi_adjust_cfa_offset -16\n\tret $12"
        :: [handler] "i"(&platform::NativeCleanupHandler<kConstructionPlan>), [prepare] "i"(&PrepareConstruction),
           [fire] "i"(&FireEventList_633f40) : "memory", "cc");
}

void NFS_THISCALL FireEventListEvent::Release(FireEventListEvent*) {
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
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-28\n\t"
        "sub $96,%%esp\n\t.cfi_adjust_cfa_offset 96\n\tmov %%edx,92(%%esp)\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[prepare]\n\t"
        "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tmov %%edx,%%ecx\n\t"
        "mov 92(%%esp),%%edx\n\tlea 96(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -96\n\t"
        "mov $%c[scratchEnd],%%edi\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[fire]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "pop %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 7\n\t"
        "1: mov 8(%%esp),%%ecx\n\tmovl $%c[base],(%%esi)\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tmov %%ecx,%%fs:0\n\t"
        "add $16,%%esp\n\t.cfi_adjust_cfa_offset -16\n\tret"
        :: [handler] "i"(&platform::NativeCleanupHandler<kRetirementPlan>), [begin] "i"(&BeginRetirement),
           [prepare] "i"(&ResetAndPrepareFire), [fire] "i"(&FireEventList_633f40),
           [scratchEnd] "i"(EventScratch::EndImmediate()),
           [base] "i"(NFS_AT(rdata_008A66F8)) : "memory", "cc");
}

FireEventListEvent* NFS_THISCALL FireEventListEvent::Delete(FireEventListEvent*, unsigned) {
    asm volatile(
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "mov %%ecx,%%esi\n\tcall %P[release]\n\ttestb $1,8(%%esp)\n\tje 1f\n\t"
        "mov %[retired],%%ecx\n\tmov 4(%%esi),%%eax\n\tadd %%eax,%%ecx\n\t"
        "mov %%ecx,%[retired]\n\t1: mov %%esi,%%eax\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret $4"
        : [retired] "+m"(*reinterpret_cast<volatile Word*>(::nfs::message::EventArenaRetirementAddress()))
        : [release] "i"(&Release) : "memory", "cc");
}

void FireEventListEvent::Make(const void*) {
    asm volatile(
        "push $-1\n\t.cfi_adjust_cfa_offset 4\n\tpush $%c[handler]\n\t.cfi_adjust_cfa_offset 4\n\t"
        "mov %%fs:0,%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tmov %%esp,%%fs:0\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "sub $96,%%esp\n\t.cfi_adjust_cfa_offset 96\n\t"
        "lea 92(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[take]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tmov 92(%%esp),%%ecx\n\t"
        "lea 96(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -96\n\t"
        "mov %%ecx,(%%esp)\n\ttest %%ecx,%%ecx\n\tmovl $0,12(%%esp)\n\tje 1f\n\t"
        // The third source read remains after the first outgoing PUSH.
        "mov 20(%%esp),%%eax\n\tmov 12(%%eax),%%edx\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\tmov 8(%%eax),%%edx\n\t"
        "mov 4(%%eax),%%eax\n\tpush %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[initialize]\n\t.cfi_adjust_cfa_offset -12\n\t"
        "1: mov 4(%%esp),%%ecx\n\tmov %%ecx,%%fs:0\n\t"
        "add $16,%%esp\n\t.cfi_adjust_cfa_offset -16\n\tret"
        :: [handler] "i"(&platform::NativeCleanupHandler<kFactoryPlan>), [take] "i"(&TakeFactoryStorage),
           [initialize] "i"(&Initialize) : "memory", "cc");
}

unsigned FireEventListEvent::Name() { return NFS_AT(rdata_008A6C5C); }

__attribute__((noinline, noipa, optimize("no-omit-frame-pointer")))
void FireEventListEvent::InitializeImmediate(FireEventListEvent* storage, void* list) {
    auto* const self = static_cast<volatile FireEventListEvent*>(storage);
    self->event.bytes = 0x20;
    self->event.vtable = NFS_AT(rdata_008A7C20);
    self->list = list;
    self->fireOnRetire = 0;
    self->fireFlag = 0;
    if (list != nullptr) {
        asm volatile("push $0\n\tpush %[list]\n\tcall %P[fire]\n\tadd $8,%%esp"
            :: [list] "r"(list), [fire] "i"(&FireEventList_633f40)
            : "eax", "ecx", "edx", "memory", "cc", "st", "st(1)", "st(2)",
              "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    }
}
} // namespace nfs::message

NFS_BIND_CODE(0x00638540, nfs::message::FireEventListEvent::Initialize);
NFS_DIAGNOSTIC_CODE(0x00638540, nfs::message::FireEventListEvent::Initialize);
NFS_BIND_CODE(0x006385c0, nfs::message::FireEventListEvent::Release);
NFS_DIAGNOSTIC_CODE(0x006385c0, nfs::message::FireEventListEvent::Release);
NFS_BIND_CODE(0x00640910, nfs::message::FireEventListEvent::Delete);
NFS_DIAGNOSTIC_CODE(0x00640910, nfs::message::FireEventListEvent::Delete);
NFS_BIND_CODE(0x00638640, nfs::message::FireEventListEvent::Make);
NFS_DIAGNOSTIC_CODE(0x00638640, nfs::message::FireEventListEvent::Make);
NFS_BIND_CODE(0x00621f10, nfs::message::FireEventListEvent::Name);
NFS_DIAGNOSTIC_CODE(0x00621f10, nfs::message::FireEventListEvent::Name);
NFS_BIND_CODE(0x00878cf0, nfs::message::UnwindConstructionBase);
NFS_DIAGNOSTIC_CODE(0x00878cf0, nfs::message::UnwindConstructionBase);
NFS_BIND_CODE(0x00878d10, nfs::message::UnwindRetirementBase);
NFS_DIAGNOSTIC_CODE(0x00878d10, nfs::message::UnwindRetirementBase);
NFS_BIND_CODE(0x00878d30, nfs::message::AccountFactoryStorage);
NFS_DIAGNOSTIC_CODE(0x00878d30, nfs::message::AccountFactoryStorage);
