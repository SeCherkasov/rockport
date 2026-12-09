#include "game/message/events/arena_storage.h"
#include "game/message/events/fire_trigger_speed_condition.h"
#include "game/message/events/event_scratch.h"

#include "core/hook.h"
#include "platform/native_frame_unwind.h"
#include "game/world/triggers/wtrigger.h"
#include "game/math/legacy/rawmath.h"
#include "game/message/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl {
void* FindPairByKey_5d51f0(const void* first, const void* last, unsigned key);
}

namespace nfs::message {
namespace {
using Word = unsigned __attribute__((may_alias));

unsigned Read(const volatile unsigned& value) {
    const unsigned held = value;
    asm volatile("" ::: "memory");
    return held;
}

struct __attribute__((may_alias)) ConstructionCells {
    unsigned returnAddress;
    unsigned volatile trigger, threshold, below, key;
};

__attribute__((noinline, noipa, force_align_arg_pointer))
unsigned long long Construct(FireTriggerSpeedConditionEvent* storage,
                             ConstructionCells* cells, unsigned* belowReply) {
    auto* const self = static_cast<volatile FireTriggerSpeedConditionEvent*>(storage);
    const unsigned threshold = Read(cells->threshold);
    const unsigned trigger = Read(cells->trigger);
    self->trigger = reinterpret_cast<void*>(trigger);
    const unsigned below = Read(cells->below);
    *reinterpret_cast<volatile Word*>(&self->speedThreshold) = threshold;
    const unsigned key = Read(cells->key);
    self->event.bytes = 0x20;
    self->event.vtable = NFS_AT(rdata_008A6C74, offsetof(::nfs::copy::Rdata_008A6C74, field_14));
    self->fireBelowThreshold = below;
    self->subjectKey = key;
    *belowReply = below;
    return (static_cast<unsigned long long>(key) << 32) |
           reinterpret_cast<unsigned>(storage);
}

// F is the original S-18h: velocity scratch and EH registration stay in place.
struct __attribute__((may_alias)) RetirementFrame {
    unsigned savedEsi;
    float squaredSpeed;
    FireTriggerSpeedConditionEvent* volatile self;
    unsigned volatile previous;
    unsigned handler;
    unsigned volatile state;
};
static_assert(offsetof(RetirementFrame, squaredSpeed) == 4);
static_assert(offsetof(RetirementFrame, self) == 8);
static_assert(offsetof(RetirementFrame, previous) == 0x0c);
static_assert(offsetof(RetirementFrame, state) == 0x14);
static_assert(sizeof(RetirementFrame) == 0x18);
struct SubjectSearch { unsigned first, count, lookup; };

__attribute__((noinline, noipa, force_align_arg_pointer))
unsigned long long PrepareSubjectSearch(RetirementFrame* frame, unsigned incomingEdx,
                                        SubjectSearch* search) {
    auto* const self = static_cast<volatile FireTriggerSpeedConditionEvent*>(frame->self);
    self->event.vtable = NFS_AT(rdata_008A6C74, offsetof(::nfs::copy::Rdata_008A6C74, field_14));
    const unsigned trigger = reinterpret_cast<unsigned>(self->trigger);
    frame->state = 0;
    search->lookup = 0;
    if (trigger != 0) {
        const unsigned key = Read(self->subjectKey);
        if (key != 0) {
            const unsigned count = Read(*reinterpret_cast<volatile Word*>(
                NFS_AT(bss_0092FEB0, offsetof(::nfs::copy::Bss_0092FEB0, count_0C))));
            const unsigned first = Read(*reinterpret_cast<volatile Word*>(
                NFS_AT(bss_0092FEB0, offsetof(::nfs::copy::Bss_0092FEB0, field_04))));
            search->first = first;
            search->count = count;
            search->lookup = 1;
            return (static_cast<unsigned long long>(first + count * 8u) << 32) | key;
        }
    }
    return static_cast<unsigned long long>(incomingEdx) << 32;
}

__attribute__((noinline, noipa, force_align_arg_pointer, optimize("no-omit-frame-pointer")))
unsigned long long FindVelocity(void* node, unsigned incomingEdx, unsigned* found) {
    *found = 0;
    void* const object = *reinterpret_cast<void* const volatile*>(
        static_cast<unsigned char*>(node) + 4);
    if (object == nullptr)
        return (static_cast<unsigned long long>(incomingEdx) << 32) |
               reinterpret_cast<unsigned>(node);

    // These two existing virtual operations also return opaque EDX bits.
    unsigned eax = *reinterpret_cast<const volatile unsigned*>(object);
    unsigned edx = incomingEdx;
    void* ecx = object;
    // EBP remains the helper's CFA anchor while EBX holds the private stack.
    asm volatile("push %%ebx\n\tmov %%esp,%%ebx\n\tand $-16,%%esp\n\t"
                 "call *84(%%eax)\n\tmov %%ebx,%%esp\n\tpop %%ebx"
        : "+a"(eax), "+d"(edx), "+c"(ecx) :: "ebx", "memory", "cc",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    ecx = reinterpret_cast<void*>(eax);
    edx = *reinterpret_cast<const volatile unsigned*>(eax);
    asm volatile("push %%ebx\n\tmov %%esp,%%ebx\n\tand $-16,%%esp\n\t"
                 "call *36(%%edx)\n\tmov %%ebx,%%esp\n\tpop %%ebx"
        : "+a"(eax), "+d"(edx), "+c"(ecx) :: "ebx", "memory", "cc",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    *found = 1;
    return (static_cast<unsigned long long>(edx) << 32) | eax;
}

__attribute__((noinline, noipa, force_align_arg_pointer))
unsigned long long TakeCallbackStorage(unsigned incomingEdx, unsigned* nextReply) {
    auto* const cursor = reinterpret_cast<volatile Word*>(::nfs::message::EventArenaCursorAddress());
    const unsigned previous = Read(*cursor);
    const unsigned next = previous + 0x20u;
    *cursor = next;
    *nextReply = next;
    return (static_cast<unsigned long long>(incomingEdx) << 32) | previous;
}

__attribute__((naked, noipa)) void UnwindSpeedConditionBase() {
    asm volatile("mov -0x10(%%ebp),%%ecx\n\tjmp " NFS_ASM_CODE(6422256) ::: "memory");
}
constexpr platform::NativeCleanupStep kRetirementSteps[] = {{-1, &UnwindSpeedConditionBase}};
constexpr platform::NativeCleanupPlan kRetirementPlan{kRetirementSteps};
} // namespace

FireTriggerSpeedConditionEvent* NFS_THISCALL FireTriggerSpeedConditionEvent::Initialize(
    FireTriggerSpeedConditionEvent*, void*, unsigned, unsigned, unsigned) {
    asm volatile(
        "sub $96,%%esp\n\t.cfi_adjust_cfa_offset 96\n\t"
        "lea 92(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "lea 100(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[construct]\n\t"
        "add $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tmov 92(%%esp),%%ecx\n\t"
        "lea 96(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -96\n\tret $16"
        :: [construct] "i"(&Construct) : "memory", "cc");
}

void NFS_THISCALL FireTriggerSpeedConditionEvent::Release(FireTriggerSpeedConditionEvent*) {
    asm volatile(
        "push $-1\n\t.cfi_adjust_cfa_offset 4\n\tpush $%c[handler]\n\t.cfi_adjust_cfa_offset 4\n\t"
        "mov %%fs:0,%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tmov %%esp,%%fs:0\n\t"
        "sub $8,%%esp\n\t.cfi_adjust_cfa_offset 8\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-28\n\t"
        "mov %%ecx,%%esi\n\tmov %%esi,8(%%esp)\n\t"
        "sub $96,%%esp\n\t.cfi_adjust_cfa_offset 96\n\t"
        "lea 80(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\tlea 104(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[search]\n\t"
        "add $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tmov 80(%%esp),%%ecx\n\t"
        "cmpl $0,88(%%esp)\n\tlea 96(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -96\n\tje 5f\n\t"
        // The accepted lookup retains its original three outgoing words.
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\tmov %%ecx,%%eax\n\tmov -8(%%esp),%%ecx\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[lookup]\n\t"
        "add $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\ttest %%eax,%%eax\n\tje 5f\n\t"
        "sub $96,%%esp\n\t.cfi_adjust_cfa_offset 96\n\t"
        "lea 92(%%esp),%%ecx\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[velocity]\n\tadd $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
        "cmpl $0,92(%%esp)\n\tlea 96(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -96\n\tje 5f\n\t"
        // Z/Y/X stay live until the native binary32 squared-speed checkpoint.
        "flds 8(%%eax)\n\tflds 4(%%eax)\n\tflds (%%eax)\n\tfld %%st(0)\n\t"
        "fmul %%st(1),%%st\n\tfld %%st(2)\n\tfmul %%st(3),%%st\n\t"
        "faddp %%st,%%st(1)\n\tfld %%st(3)\n\tfmul %%st(4),%%st\n\t"
        "faddp %%st,%%st(1)\n\tfstps 4(%%esp)\n\tmov 4(%%esp),%%eax\n\t"
        "fstp %%st(0)\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "fstp %%st(0)\n\tfstp %%st(0)\n\tcall %P[sqrt]\n\t"
        // The direction read precedes removing the pending sqrt argument.
        "mov 16(%%esi),%%ecx\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "test %%ecx,%%ecx\n\tje 1f\n\tfcoms 12(%%esi)\n\tfnstsw %%ax\n\t"
        "test $5,%%ah\n\tjnp 3f\n\ttest %%ecx,%%ecx\n\tjne 4f\n\t"
        "1: fcomps 12(%%esi)\n\tfnstsw %%ax\n\ttest $65,%%ah\n\tjne 5f\n\t"
        "mov 20(%%esi),%%ecx\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "mov 8(%%esi),%%ecx\n\tcall %P[fire]\n\t.cfi_adjust_cfa_offset -4\n\tjmp 5f\n\t"
        "3: mov 20(%%esi),%%ecx\n\tfstp %%st(0)\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "mov 8(%%esi),%%ecx\n\tcall %P[fire]\n\t.cfi_adjust_cfa_offset -4\n\tjmp 5f\n\t"
        "4: fstp %%st(0)\n\t"
        // Previous FS is borrowed before base publication, including skip arms.
        "5: mov 12(%%esp),%%ecx\n\tmovl $%c[base],(%%esi)\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tmov %%ecx,%%fs:0\n\t"
        "add $20,%%esp\n\t.cfi_adjust_cfa_offset -20\n\tret"
        :: [handler] "i"(&platform::NativeCleanupHandler<kRetirementPlan>), [search] "i"(&PrepareSubjectSearch),
           [lookup] "i"(&::nfs::stl::FindPairByKey_5d51f0), [velocity] "i"(&FindVelocity),
           [sqrt] "i"(&::nfs::math::SquareRootRaw),
           [fire] "i"(&::nfs::world::WTrigger::FireEvents),
           [base] "i"(NFS_AT(rdata_008A66F8)) : "memory", "cc");
}

FireTriggerSpeedConditionEvent* NFS_THISCALL FireTriggerSpeedConditionEvent::Delete(
    FireTriggerSpeedConditionEvent*, unsigned) {
    asm volatile(
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "mov %%ecx,%%esi\n\tcall %P[release]\n\ttestb $1,8(%%esp)\n\tje 1f\n\t"
        "mov %[retired],%%ecx\n\tmov 4(%%esi),%%eax\n\tadd %%eax,%%ecx\n\t"
        "mov %%ecx,%[retired]\n\t1: mov %%esi,%%eax\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret $4"
        : [retired] "+m"(*reinterpret_cast<volatile Word*>(::nfs::message::EventArenaRetirementAddress()))
        : [release] "i"(&Release) : "memory", "cc");
}

void FireTriggerSpeedConditionEvent::Make(const void*) {
    asm volatile(
        "sub $96,%%esp\n\t.cfi_adjust_cfa_offset 96\n\t"
        "lea 92(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[take]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tmov 92(%%esp),%%ecx\n\t"
        "lea 96(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -96\n\ttest %%eax,%%eax\n\tje 1f\n\t"
        // The float is live before conditional saved ESI; source reads straddle it.
        "mov %[key],%%edx\n\tmov 4(%%esp),%%ecx\n\tflds 8(%%ecx)\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "mov 12(%%ecx),%%esi\n\tmov 4(%%ecx),%%ecx\n\tfstps 12(%%eax)\n\t"
        "mov %%esi,16(%%eax)\n\tmovl $32,4(%%eax)\n\tmovl $%c[table],(%%eax)\n\t"
        "mov %%ecx,8(%%eax)\n\tmov %%edx,20(%%eax)\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\t1: ret"
        :: [take] "i"(&TakeCallbackStorage),
           [key] "m"(static_cast<volatile unsigned&>(EventScratch::Word(EventScratch::Slot::SourceKey))),
           [table] "i"(NFS_AT(rdata_008A6C74, offsetof(::nfs::copy::Rdata_008A6C74, field_14)))
        : "memory", "cc");
}

unsigned FireTriggerSpeedConditionEvent::Name() { return NFS_AT(rdata_008A6C90); }

void FireTriggerSpeedConditionEvent::PublishLua(FireTriggerSpeedConditionEvent* storage,
                                               void* trigger, unsigned thresholdBits,
                                               unsigned below, unsigned key) {
    auto* const self = static_cast<volatile FireTriggerSpeedConditionEvent*>(storage);
    self->trigger = trigger;
    self->fireBelowThreshold = below;
    self->subjectKey = key;
    *reinterpret_cast<volatile Word*>(&self->speedThreshold) = thresholdBits;
    self->event.bytes = 0x20;
    self->event.vtable = NFS_AT(rdata_008A6C74, offsetof(::nfs::copy::Rdata_008A6C74, field_14));
}
} // namespace nfs::message

NFS_BIND_CODE(0x00622210, nfs::message::FireTriggerSpeedConditionEvent::Initialize);
NFS_DIAGNOSTIC_CODE(0x00622210, nfs::message::FireTriggerSpeedConditionEvent::Initialize);
NFS_BIND_CODE(0x00638750, nfs::message::FireTriggerSpeedConditionEvent::Release);
NFS_DIAGNOSTIC_CODE(0x00638750, nfs::message::FireTriggerSpeedConditionEvent::Release);
NFS_BIND_CODE(0x00640940, nfs::message::FireTriggerSpeedConditionEvent::Delete);
NFS_DIAGNOSTIC_CODE(0x00640940, nfs::message::FireTriggerSpeedConditionEvent::Delete);
NFS_BIND_CODE(0x0062ccf0, nfs::message::FireTriggerSpeedConditionEvent::Make);
NFS_DIAGNOSTIC_CODE(0x0062ccf0, nfs::message::FireTriggerSpeedConditionEvent::Make);
NFS_BIND_CODE(0x00622240, nfs::message::FireTriggerSpeedConditionEvent::Name);
NFS_DIAGNOSTIC_CODE(0x00622240, nfs::message::FireTriggerSpeedConditionEvent::Name);
NFS_BIND_CODE(0x00878d70, nfs::message::UnwindSpeedConditionBase);
NFS_DIAGNOSTIC_CODE(0x00878d70, nfs::message::UnwindSpeedConditionBase);
