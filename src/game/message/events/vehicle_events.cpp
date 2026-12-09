#include "game/net/sessions/online_manager_storage.h"
#include "game/ai/ai_asset_names.h"
#include "game/message/original_data/owned_record_names.h"
#include "game/message/events/arena_storage.h"
#include "game/race/status/race_publication.h"
#include "game/message/events/vehicle_events.h"

#include "core/hash.h"
#include "core/hook.h"
#include "platform/native_frame_unwind.h"
#include "core/original.h"
#include "game/sim/world.h"
#include "game/stl/algorithms/sortedmap.h"
#include "game/message/original_data/objects.h"
#include "game/runtime/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl {
void* FindPairByKey_5d51f0(const void* first, const void* last, unsigned key);
}
namespace nfs::message {
unsigned* MNotifyEngineBlown__GetKind(unsigned* out);
unsigned* MSetTrafficSpeed__GetKind(unsigned* out);
}

namespace nfs::message {
namespace {

using Word = unsigned __attribute__((may_alias));
template<class T> T Read(const void* base, unsigned offset = 0) {
    return *reinterpret_cast<const volatile T*>(
        reinterpret_cast<unsigned>(base) + offset);
}
template<class T> void Write(void* base, unsigned offset, T value) {
    *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(base) + offset) = value;
}
void* Pointer(unsigned bits) { return reinterpret_cast<void*>(bits); }
unsigned Bits(const void* pointer) { return reinterpret_cast<unsigned>(pointer); }
unsigned EngineTable() { return NFS_AT(rdata_008A6B38, 0x14); }
unsigned JointTable() { return NFS_AT(jointEventBaseTable); }
unsigned BaseTable() { return NFS_AT(rdata_008A66F8); }

// These calls capture physical replies, including upper EAX bits after AL
// callbacks. They do not invent C++ return types for unknown virtual methods.
struct Registers { unsigned eax, ecx, edx; };
__attribute__((noinline, noipa, optimize("no-omit-frame-pointer")))
Registers Call0(unsigned target, unsigned receiver, const Registers& incoming) {
    Registers result = incoming;
    asm volatile("call *%[target]"
        : "+a"(result.eax), "+c"(receiver), "+d"(result.edx)
        : [target] "r"(target)
        : "memory", "cc", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    result.ecx = receiver;
    return result;
}
__attribute__((noinline, noipa, optimize("no-omit-frame-pointer")))
Registers Call1(unsigned target, unsigned receiver, unsigned value, const Registers& incoming) {
    Registers result = incoming;
    asm volatile("push %[value]\n\tcall *%[target]"
        : "+a"(result.eax), "+c"(receiver), "+d"(result.edx)
        : [target] "r"(target), [value] "r"(value)
        : "memory", "cc", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    result.ecx = receiver;
    return result;
}
__attribute__((noinline, noipa, optimize("no-omit-frame-pointer")))
Registers Call2(unsigned target, unsigned receiver, unsigned first, unsigned second,
                const Registers& incoming) {
    Registers result = incoming;
    const unsigned arguments[] = {first, second};
    asm volatile("push 4(%[arguments])\n\tpush 0(%[arguments])\n\tcall *%[target]"
        : "+a"(result.eax), "+c"(receiver), "+d"(result.edx)
        : [target] "r"(target), [arguments] "r"(arguments)
        : "memory", "cc", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    result.ecx = receiver;
    return result;
}
__attribute__((noinline, noipa, optimize("no-omit-frame-pointer")))
Registers Call4(unsigned target, unsigned receiver, unsigned first, unsigned second,
                unsigned third, unsigned fourth, const Registers& incoming) {
    Registers result = incoming;
    const unsigned arguments[] = {first, second, third, fourth};
    asm volatile("push 12(%[arguments])\n\tpush 8(%[arguments])\n\tpush 4(%[arguments])\n\t"
                 "push 0(%[arguments])\n\tcall *%[target]"
        : "+a"(result.eax), "+c"(receiver), "+d"(result.edx)
        : [target] "r"(target), [arguments] "r"(arguments)
        : "memory", "cc", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    result.ecx = receiver;
    return result;
}
__attribute__((noinline, noipa, optimize("no-omit-frame-pointer")))
Registers Cdecl1(unsigned target, unsigned receiver, unsigned value, const Registers& incoming) {
    Registers result = incoming;
    asm volatile("push %[value]\n\tcall *%[target]\n\tadd $4,%%esp"
        : "+a"(result.eax), "+c"(receiver), "+d"(result.edx)
        : [target] "r"(target), [value] "r"(value)
        : "memory", "cc", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    result.ecx = receiver;
    return result;
}
__attribute__((noinline, noipa, optimize("no-omit-frame-pointer")))
Registers FindSubject(unsigned key) {
    unsigned count = Read<Word>(Pointer(NFS_AT(bss_0092FEB0)), 0xc);
    asm volatile("" ::: "memory");
    const unsigned first = Read<Word>(Pointer(NFS_AT(bss_0092FEB0)), 4);
    const unsigned end = first + count * 8u;
    Registers result{first, count, end};
    const unsigned target = reinterpret_cast<unsigned>(&::nfs::stl::FindPairByKey_5d51f0);
    const unsigned arguments[] = {first, end, key};
    asm volatile("push 8(%[arguments])\n\tpush 4(%[arguments])\n\tpush 0(%[arguments])\n\t"
                 "call *%[target]\n\tadd $12,%%esp"
        : "+a"(result.eax), "+c"(count), "+d"(result.edx)
        : [arguments] "r"(arguments), [target] "r"(target)
        : "memory", "cc", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    result.ecx = count;
    return result;
}
Registers VirtualEdx(unsigned object, unsigned slot, Registers incoming) {
    const unsigned table = Read<Word>(Pointer(object));
    incoming.edx = table;
    return Call0(Read<Word>(Pointer(table), slot), object, incoming);
}
Registers VirtualEax(unsigned object, unsigned slot, Registers incoming) {
    const unsigned table = Read<Word>(Pointer(object));
    incoming.eax = table;
    return Call0(Read<Word>(Pointer(table), slot), object, incoming);
}
unsigned long long Reply(const Registers& registers) {
    return (static_cast<unsigned long long>(registers.edx) << 32) | registers.eax;
}

// These views start at the original post-save ESP, not at a worker frame.
struct __attribute__((may_alias)) EngineFrame {
    unsigned savedEdi, savedEsi, savedEbx;
    EngineBlownEvent* volatile self;
    unsigned volatile allocationOrKind;
    unsigned volatile notification[5];
    unsigned volatile previous;
    unsigned handler;
    unsigned volatile state;
};
struct __attribute__((may_alias)) JointFrame {
    unsigned savedEdi, savedEsi;
    unsigned volatile kindOrChannel;
    JointDetachedEvent* volatile self;
    unsigned volatile notification[7];
    unsigned volatile previous;
    unsigned handler;
    unsigned volatile state;
};
static_assert(offsetof(EngineFrame, self) == 0x0c);
static_assert(offsetof(EngineFrame, allocationOrKind) == 0x10);
static_assert(offsetof(EngineFrame, notification) == 0x14);
static_assert(offsetof(EngineFrame, previous) == 0x28);
static_assert(offsetof(EngineFrame, state) == 0x30);
static_assert(sizeof(EngineFrame) == 0x34);
static_assert(offsetof(JointFrame, self) == 0x0c);
static_assert(offsetof(JointFrame, notification) == 0x10);
static_assert(offsetof(JointFrame, previous) == 0x2c);
static_assert(offsetof(JointFrame, state) == 0x34);
static_assert(sizeof(JointFrame) == 0x38);

// Private transport is outside the native work/frame cells. previous is read
// at its native stage; the raw entry restores that held value without rereading.
struct Completion { unsigned previous, earlyPops; };

struct EngineRetirement {
    EngineFrame& frame;
    Completion& completion;
    Registers reply;

    unsigned long long FinishEarly(EngineBlownEvent* self) {
        const unsigned previous = frame.previous;
        Write<Word>(self, 0, BaseTable());
        completion = {previous, 1};
        return Reply(reply);
    }
    unsigned long long Finish(EngineBlownEvent* self) {
        Write<Word>(self, 0, BaseTable());
        completion = {frame.previous, 0};
        return Reply(reply);
    }
    unsigned long long Run() {
        EngineBlownEvent* const self = frame.self;
        Write<Word>(self, 0, EngineTable());
        const unsigned key = Read<Word>(self, 8);
        frame.state = 0;
        reply.eax = key;
        if (key == 0) return FinishEarly(self);
        reply = FindSubject(key);
        if (reply.eax == 0) return FinishEarly(self);
        const unsigned racer = Read<Word>(Pointer(reply.eax), 4);
        if (racer == 0) return FinishEarly(self);

        reply = Call1(CodeAddress(0x005e8b20u),
                      Read<Word>(Pointer(::nfs::race::PublishedRaceStatus::Address())), racer, reply);
        const unsigned info = reply.eax;
        if (info != 0) reply = Call0(CodeAddress(0x00600420u), info, reply);

        auto* const channel = reinterpret_cast<volatile unsigned*>(Bits(&frame) - 4u);
        *channel = 0x20d60dbfu;
        const unsigned subject = Read<Word>(Pointer(racer), 8);
        frame.allocationOrKind = Bits(const_cast<unsigned*>(channel));
        reply.eax = Bits(const_cast<unsigned*>(&frame.allocationOrKind));
        reply = Cdecl1(reinterpret_cast<unsigned>(&::nfs::message::MNotifyEngineBlown__GetKind), reply.ecx, reply.eax, reply);
        frame.notification[0] = frame.allocationOrKind;
        frame.notification[1] = 0;
        frame.notification[2] = 0x14;
        frame.notification[3] = 0;
        frame.notification[4] = subject;
        reply = Call1(CodeAddress(0x00654af0u),
                      Bits(const_cast<unsigned*>(frame.notification)), *channel, reply);

        reply = VirtualEdx(racer, 0x20, reply);
        const unsigned part = reply.eax;
        if (part != 0) {
            reply = VirtualEax(part, 0x40, reply);
            if ((reply.eax & 0xffu) != 0) reply = VirtualEdx(part, 0x50, reply);
        }
        reply = Call1(reinterpret_cast<unsigned>(&::nfs::stl::SortedFindValue8),
                      Read<Word>(Pointer(racer), 4), CodeAddress(0x00403f80u), reply);
        if (reply.eax != 0) {
            const unsigned face = reply.eax;
            const unsigned table = Read<Word>(Pointer(face));
            reply.edx = table;
            reply = Call1(Read<Word>(Pointer(table), 4), face, 1, reply);
        }
        reply = Call2(CodeAddress(0x005ff2e0u),
                      Read<Word>(Pointer(::nfs::race::PublishedRaceStatus::Address())), 0, racer, reply);
        reply = Call0(CodeAddress(0x00735620u), NFS_AT(onlineManagerStorage), reply);
        if ((reply.eax & 0xffu) != 0) {
            // The original reads +10 before +0C, and deliberately has no null gate.
            const unsigned second = Read<Word>(Pointer(info), 0x10);
            const unsigned first = Read<Word>(Pointer(info), 0x0c);
            reply.eax = second;
            reply = Call4(CodeAddress(0x00755140u), NFS_AT(onlineManagerStorage),
                          first, second, 0, 8, reply);
        }
        reply = Call0(reinterpret_cast<unsigned>(&::nfs::sim::SimulationWorld::UserMode), reply.ecx, reply);
        if (reply.eax != 1) {
            EngineBlownEvent* const lateSelf = frame.self;
            reply.eax = Bits(lateSelf);
            return Finish(lateSelf);
        }
        reply = VirtualEax(racer, 0x24, reply);
        if ((reply.eax & 0xffu) == 0) {
            EngineBlownEvent* const lateSelf = frame.self;
            reply.edx = Bits(lateSelf);
            return Finish(lateSelf);
        }

        const unsigned record = Read<Word>(Pointer(::nfs::message::EventArenaCursorAddress()));
        reply.eax = record + 16u;
        Write<Word>(Pointer(::nfs::message::EventArenaCursorAddress()), 0, reply.eax);
        frame.allocationOrKind = record;
        // Only the state byte is updated at 63847E, after pointer publication.
        *reinterpret_cast<volatile unsigned char*>(&frame.state) = 1;
        if (record == 0) return Finish(frame.self);
        reply = VirtualEdx(racer, 0x20, reply);
        Write<Word>(Pointer(record), 4, 16);
        Write<Word>(Pointer(record), 0, NFS_AT(rdata_008A7500, 0x14));
        Write<Word>(Pointer(record), 8, reply.eax);
        EngineBlownEvent* const lateSelf = frame.self;
        reply.eax = Bits(lateSelf);
        return Finish(lateSelf);
    }
};

__attribute__((noinline, noipa, force_align_arg_pointer))
unsigned long long RetireEngine(EngineFrame* frame, unsigned edx, Completion* completion) {
    return EngineRetirement{*frame, *completion, {0, 0, edx}}.Run();
}

__attribute__((noinline, noipa, force_align_arg_pointer))
unsigned long long RetireJoint(JointFrame* frame, unsigned edx, Completion* completion) {
    JointDetachedEvent* const self = frame->self;
    Write<Word>(self, 0, JointTable());
    const unsigned key = Read<Word>(self, 8);
    frame->state = 0;
    Registers reply{key, 0, edx};
    if (key != 0) {
        reply = FindSubject(key);
        if (reply.eax != 0) {
            const unsigned subject = Read<Word>(Pointer(reply.eax), 4);
            if (subject != 0) {
                const unsigned initialTable = Read<Word>(Pointer(subject));
                reply.eax = initialTable;
                reply = Call1(Read<Word>(Pointer(initialTable), 0x78), subject,
                              0xe16b3a09u, reply);
                reply = VirtualEdx(subject, 4, reply);
                if (reply.eax == 1) {
                    reply.eax = Bits(const_cast<unsigned*>(&frame->kindOrChannel));
                    reply = Cdecl1(reinterpret_cast<unsigned>(&::nfs::message::MSetTrafficSpeed__GetKind), reply.ecx, reply.eax, reply);
                    const unsigned kind = frame->kindOrChannel;
                    // 638BDB holds this table before publishing the message.
                    const unsigned table = Read<Word>(Pointer(subject));
                    frame->notification[0] = kind;
                    frame->notification[1] = 0;
                    frame->notification[2] = 0x1c;
                    frame->notification[3] = 0;
                    frame->notification[4] = 0;
                    frame->notification[5] = 0;
                    frame->notification[6] = 1;
                    reply.edx = table;
                    reply = Call0(Read<Word>(Pointer(table), 0x70), subject, reply);
                    auto* const channel = reinterpret_cast<volatile unsigned*>(Bits(frame) - 4u);
                    *channel = reply.ecx;
                    frame->kindOrChannel = Bits(const_cast<unsigned*>(channel));
                    frame->notification[3] = reply.eax;
                    reply = Cdecl1(reinterpret_cast<unsigned>(&::nfs::HashString_5cc240), reply.ecx,
                                   NFS_AT(aiActionName), reply);
                    *channel = reply.eax;
                    reply = Call1(CodeAddress(0x00654af0u),
                                  Bits(const_cast<unsigned*>(frame->notification)), *channel, reply);
                }
            }
        }
    }
    const unsigned previous = frame->previous;
    Write<Word>(self, 0, BaseTable());
    completion->previous = previous;
    return Reply(reply);
}

__attribute__((naked, noipa)) void ResetEngineBase() {
    asm volatile("mov -0x28(%%ebp),%%ecx\n\tjmp " NFS_ASM_CODE(6422256) ::: "memory");
}
__attribute__((naked, noipa)) void AccountPendingEngineEvent() {
    asm volatile("push $12\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "mov -0x24(%%ebp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
                 :: "i"(&EventArena::Account) : "memory", "cc");
}
__attribute__((naked, noipa)) void ResetJointBase() {
    asm volatile("mov -0x2c(%%ebp),%%ecx\n\tjmp " NFS_ASM_CODE(6422256) ::: "memory");
}
constexpr platform::NativeCleanupStep kEngineSteps[] = {{-1, &ResetEngineBase}, {0, &AccountPendingEngineEvent}};
constexpr platform::NativeCleanupPlan kEnginePlan{kEngineSteps};
constexpr platform::NativeCleanupStep kJointSteps[] = {{-1, &ResetJointBase}};
constexpr platform::NativeCleanupPlan kJointPlan{kJointSteps};

} // namespace

EngineBlownEvent* NFS_THISCALL EngineBlownEvent::Initialize(EngineBlownEvent* self, unsigned subject) {
    auto* const record = static_cast<volatile EngineBlownEvent*>(self);
    record->event.bytes = 16;
    record->event.vtable = EngineTable();
    record->subject = subject;
    return self;
}
JointDetachedEvent* NFS_THISCALL JointDetachedEvent::Initialize(JointDetachedEvent* self, unsigned subject) {
    auto* const record = static_cast<volatile JointDetachedEvent*>(self);
    record->event.bytes = 16;
    record->event.vtable = JointTable();
    record->subject = subject;
    return self;
}
EngineBlownEvent* EngineBlownEvent::Make(const void* source) {
    auto* const event = static_cast<EngineBlownEvent*>(EventArena::Allocate(16));
    asm volatile("" ::: "memory");
    if (event != nullptr) Initialize(event, Read<Word>(source, 4));
    return event;
}
JointDetachedEvent* JointDetachedEvent::Make(const void* source) {
    auto* const event = static_cast<JointDetachedEvent*>(EventArena::Allocate(16));
    asm volatile("" ::: "memory");
    if (event != nullptr) Initialize(event, Read<Word>(source, 4));
    return event;
}
const char* EngineBlownEvent::Name() { return ::nfs::copy::rdata_008A6B54.field_00; }
unsigned JointDetachedEvent::Name() { return NFS_AT(rdata_008A6D78); }

void NFS_THISCALL EngineBlownEvent::Release(EngineBlownEvent*) {
    asm volatile(
        "push $-1\n\t.cfi_adjust_cfa_offset 4\n\tpush $%c[handler]\n\t.cfi_adjust_cfa_offset 4\n\t"
        "mov %%fs:0,%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tmov %%esp,%%fs:0\n\t"
        "sub $28,%%esp\n\t.cfi_adjust_cfa_offset 28\n\t"
        "push %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 3,-48\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-52\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-56\n\t"
        "mov %%ecx,12(%%esp)\n\tsub $96,%%esp\n\t.cfi_adjust_cfa_offset 96\n\t"
        "lea 88(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\tlea 104(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[worker]\n\t"
        "add $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
        "mov 88(%%esp),%%ecx\n\tcmpl $0,92(%%esp)\n\t"
        "lea 96(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -96\n\tjne 1f\n\t"
        "mov %%ecx,%%fs:0\n\tpop %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 7\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tjmp 2f\n\t"
        "1: .cfi_remember_state\n\t.cfi_adjust_cfa_offset 8\n\t.cfi_offset 7,-56\n\t.cfi_offset 6,-52\n\t"
        "pop %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 7\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tmov %%ecx,%%fs:0\n\t"
        "2: pop %%ebx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 3\n\t"
        "add $40,%%esp\n\t.cfi_adjust_cfa_offset -40\n\tret\n\t.cfi_restore_state"
        :: [handler] "i"(&platform::NativeCleanupHandler<kEnginePlan>), [worker] "i"(&RetireEngine) : "memory", "cc");
}
void NFS_THISCALL JointDetachedEvent::Release(JointDetachedEvent*) {
    asm volatile(
        "push $-1\n\t.cfi_adjust_cfa_offset 4\n\tpush $%c[handler]\n\t.cfi_adjust_cfa_offset 4\n\t"
        "mov %%fs:0,%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tmov %%esp,%%fs:0\n\t"
        "sub $36,%%esp\n\t.cfi_adjust_cfa_offset 36\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-56\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-60\n\t"
        "mov %%ecx,12(%%esp)\n\tsub $96,%%esp\n\t.cfi_adjust_cfa_offset 96\n\t"
        "lea 88(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\tlea 104(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[worker]\n\t"
        "add $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tmov 88(%%esp),%%ecx\n\t"
        "add $96,%%esp\n\t.cfi_adjust_cfa_offset -96\n\t"
        "pop %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 7\n\tmov %%ecx,%%fs:0\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\t"
        "add $48,%%esp\n\t.cfi_adjust_cfa_offset -48\n\tret"
        :: [handler] "i"(&platform::NativeCleanupHandler<kJointPlan>), [worker] "i"(&RetireJoint) : "memory", "cc");
}

#define VEHICLE_EVENT_DELETE(Type) \
Type* NFS_THISCALL Type::Delete(Type*, unsigned) { \
    asm volatile("push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t" \
                 "mov %%ecx,%%esi\n\tcall %P[release]\n\t" \
                 "testb $1,8(%%esp)\n\tje 1f\n\t" \
                 "mov %[retired],%%ecx\n\tmov 4(%%esi),%%eax\n\tadd %%eax,%%ecx\n\t" \
                 "mov %%ecx,%[retired]\n\t1: mov %%esi,%%eax\n\t" \
                 "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret $4" \
        : [retired] "+m"(*reinterpret_cast<volatile Word*>(::nfs::message::EventArenaRetirementAddress())) \
        : [release] "i"(&Type::Release) : "memory", "cc"); \
}
VEHICLE_EVENT_DELETE(EngineBlownEvent)
VEHICLE_EVENT_DELETE(JointDetachedEvent)
#undef VEHICLE_EVENT_DELETE

} // namespace nfs::message

NFS_BIND_CODE(0x00621b60, nfs::message::EngineBlownEvent::Initialize);
NFS_DIAGNOSTIC_CODE(0x00621b60, nfs::message::EngineBlownEvent::Initialize);
NFS_BIND_CODE(0x00621b80, nfs::message::EngineBlownEvent::Name);
NFS_DIAGNOSTIC_CODE(0x00621b80, nfs::message::EngineBlownEvent::Name);
NFS_BIND_CODE(0x0062c2a0, nfs::message::EngineBlownEvent::Make);
NFS_DIAGNOSTIC_CODE(0x0062c2a0, nfs::message::EngineBlownEvent::Make);
NFS_BIND_CODE(0x00638320, nfs::message::EngineBlownEvent::Release);
NFS_DIAGNOSTIC_CODE(0x00638320, nfs::message::EngineBlownEvent::Release);
NFS_BIND_CODE(0x006407a0, nfs::message::EngineBlownEvent::Delete);
NFS_DIAGNOSTIC_CODE(0x006407a0, nfs::message::EngineBlownEvent::Delete);
NFS_BIND_CODE(0x006224e0, nfs::message::JointDetachedEvent::Initialize);
NFS_DIAGNOSTIC_CODE(0x006224e0, nfs::message::JointDetachedEvent::Initialize);
NFS_BIND_CODE(0x00622500, nfs::message::JointDetachedEvent::Name);
NFS_DIAGNOSTIC_CODE(0x00622500, nfs::message::JointDetachedEvent::Name);
NFS_BIND_CODE(0x0062d260, nfs::message::JointDetachedEvent::Make);
NFS_DIAGNOSTIC_CODE(0x0062d260, nfs::message::JointDetachedEvent::Make);
NFS_BIND_CODE(0x00638b50, nfs::message::JointDetachedEvent::Release);
NFS_DIAGNOSTIC_CODE(0x00638b50, nfs::message::JointDetachedEvent::Release);
NFS_BIND_CODE(0x00640ae0, nfs::message::JointDetachedEvent::Delete);
NFS_DIAGNOSTIC_CODE(0x00640ae0, nfs::message::JointDetachedEvent::Delete);
NFS_BIND_CODE(0x00878cc0, nfs::message::ResetEngineBase);
NFS_DIAGNOSTIC_CODE(0x00878cc0, nfs::message::ResetEngineBase);
NFS_BIND_CODE(0x00878cc8, nfs::message::AccountPendingEngineEvent);
NFS_DIAGNOSTIC_CODE(0x00878cc8, nfs::message::AccountPendingEngineEvent);
NFS_BIND_CODE(0x00878e30, nfs::message::ResetJointBase);
NFS_DIAGNOSTIC_CODE(0x00878e30, nfs::message::ResetJointBase);
