#include "game/thread/cooperative_timers.h"
#include "game/thread/cooperative_timer_storage.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/thread/thread_handle.h"
#include "game/thread/periodic_timer.h"
#include "platform/threads.h"

namespace nfs::thread {

constinit cooperative_timer_storage::SharedState cooperative_timer_storage::nativeState{};

namespace {
using cooperative_timer_storage::State;
using cooperative_timer_storage::TimerRecord;
using cooperative_timer_storage::kCapacity;

volatile unsigned& Deadline() {
    static constinit volatile unsigned deadline{};
    return deadline;
}

struct __attribute__((may_alias)) RegistrationArguments {
    CooperativeTimers::Callback* volatile callback;
    volatile int period;
    volatile unsigned delay;
    volatile unsigned argument;
};

unsigned Clock() { return PeriodicTimer::TotalTicksCell(); }

inline __attribute__((always_inline)) unsigned RegistrationDue(const RegistrationArguments& incoming) {
    const unsigned now = Clock();
    const unsigned delay = incoming.delay;
    const unsigned due = now + delay;
    auto& depth = State().nestingDepth;
    depth = depth - 1u;
    return due;
}

unsigned __attribute__((noipa)) RegisterIncoming(RegistrationArguments* incoming) {
    const int period = incoming->period;
    const unsigned normalized =
        period == -1 ? 0u : (period == 0 ? 1u : static_cast<unsigned>(period));
    auto& state = State();
    const unsigned depth = state.nestingDepth;
    state.nestingDepth = depth + 1u;
    CooperativeTimers::Callback* const callback = incoming->callback;
    incoming->period = __builtin_bit_cast(int, depth);
    constexpr unsigned noSlot = 0xffffffffu;
    unsigned selected = noSlot;
    for (unsigned index = 0; index != kCapacity; ++index) {
        CooperativeTimers::Callback* const key = state.records[index].callback;
        if (key == callback) {
            selected = index;
        } else if (key == nullptr && selected == noSlot) {
            const unsigned skip = static_cast<unsigned>(incoming->period);
            if (skip == 0) {
                selected = index;
            } else {
                incoming->period = __builtin_bit_cast(int, skip - 1u);
            }
        }
    }
    const unsigned displacement = selected * sizeof(TimerRecord);
    const unsigned argument = incoming->argument;
    if (selected == noSlot) {
        // The original writes at -20 and returns that displacement. Keep
        // the same writes without indexing outside the actual timer array.
        volatile auto& overlap = state.overlap;
        overlap.mainThread.handle = 0;
        overlap.shapeAllocator = reinterpret_cast<void*>(argument);
        const unsigned due = RegistrationDue(*incoming);
        overlap.mainThread.captured = normalized;
        overlap.styleHookTable = reinterpret_cast<void*>(callback);
        overlap.mainThread.id = due;
    } else {
        auto& record = state.records[selected];
        record.running = 0;
        record.argument = argument;
        const unsigned due = RegistrationDue(*incoming);
        record.period = normalized;
        record.callback = callback;
        record.due = due;
    }
    return displacement;
}

// Both callback words remain pending through rescheduling and running=0.
void __attribute__((noipa, optimize("no-omit-frame-pointer")))
Dispatch(TimerRecord* record, CooperativeTimers::Callback* callback, unsigned due) {
    volatile unsigned frameAnchor = 0;
    asm volatile("" : : "m"(frameAnchor) : "memory");
    asm volatile(
        "mov %[clock],%%eax\n\t"
        "sub %%ebx,%%eax\n\t"
        "push %%eax\n\t"
        "push 4(%%esi)\n\t"
        "movl $1,16(%%esi)\n\t"
        "call *%%edi\n\t"
        "mov %[clock],%%eax\n\t"
        "add 8(%%esi),%%eax\n\t"
        "movl $0,16(%%esi)\n\t"
        "add $8,%%esp\n\t"
        "mov %%eax,12(%%esi)"
        :
        : "S"(record), "D"(callback), "b"(due), [clock] "m"(PeriodicTimer::TotalTicksCell())
        : "eax", "ecx", "edx", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
}  // namespace

unsigned CooperativeTimers::SetDeadline(unsigned span) {
    const unsigned result = PeriodicTimer::TicksCell() + span;
    Deadline() = result;
    return result;
}

unsigned __attribute__((naked, noipa)) CooperativeTimers::Register(
    Callback*, int, unsigned, unsigned) {
    asm volatile(
        "lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&RegisterIncoming) : "memory");
}

unsigned CooperativeTimers::Remove(Callback* callback) {
    unsigned index = 0;
    while (State().records[index].callback != callback) {
        if (++index == kCapacity) {
            break;
        }
    }
    if (index == kCapacity) {
        return index;
    }
    TimerRecord& record = State().records[index];
    if (record.callback == callback) {
        record.callback = nullptr;
    }
    return reinterpret_cast<unsigned>(&record);
}

void CooperativeTimers::Service() {
    if (!ThreadHandle::IsCurrent(nullptr)) {
        return;
    }
    State().lastServiceTick = Clock();
    for (unsigned index = 0; index != kCapacity; ++index) {
        TimerRecord& record = State().records[index];
        Callback* const callback = record.callback;
        if (callback == nullptr) {
            continue;
        }
        const unsigned due = record.due;
        if (__builtin_bit_cast(int, Clock()) < __builtin_bit_cast(int, due)) {
            continue;
        }
        if (record.running != 0) {
            continue;
        }
        Dispatch(&record, callback, due);
    }
}

int __attribute__((naked, noipa)) CooperativeTimers::ServiceWithNativeReply() {
    // 0x0064CEF0 forwards the native service result without writing EAX.
#ifdef _WIN32
    asm volatile("jmp %P[service]"
                 : : [service] "i"(&CooperativeTimers::Service) : "memory");
#else
    asm volatile(
        "push %%ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_rel_offset ebp, 0\n\t"
        "mov %%esp,%%ebp\n\t"
        ".cfi_def_cfa_register ebp\n\t"
        "and $-16,%%esp\n\t"
        "call %P[service]\n\t"
        "leave\n\t"
        ".cfi_def_cfa esp, 4\n\t"
        ".cfi_restore ebp\n\t"
        "ret"
        : : [service] "i"(&CooperativeTimers::Service) : "memory");
#endif
    __builtin_unreachable();
}

void CooperativeTimers::Wait(unsigned ticks) {
    const auto& counter = PeriodicTimer::TicksCell();
    const unsigned target = counter + ticks;
    while (__builtin_bit_cast(int, counter - target) < 0) {
        Service();
        platform::SleepAlertable(0, 1);
    }
}

}  // namespace nfs::thread

NFS_BIND_CODE(0x007ec4d2, nfs::thread::CooperativeTimers::Register);
NFS_BIND_CODE(0x007ecd70, nfs::thread::CooperativeTimers::SetDeadline);
NFS_DIAGNOSTIC_CODE(0x007ecd70, nfs::thread::CooperativeTimers::SetDeadline);
NFS_DIAGNOSTIC_CODE(0x007ec4d2, nfs::thread::CooperativeTimers::Register);
NFS_BIND_CODE(0x007ec567, nfs::thread::CooperativeTimers::Remove);
NFS_DIAGNOSTIC_CODE(0x007ec567, nfs::thread::CooperativeTimers::Remove);
NFS_BIND_CODE(0x007ec59c, nfs::thread::CooperativeTimers::Service);
NFS_DIAGNOSTIC_CODE(0x007ec59c, nfs::thread::CooperativeTimers::Service);
NFS_BIND_CODE(0x007ecd94, nfs::thread::CooperativeTimers::Wait);
NFS_DIAGNOSTIC_CODE(0x007ecd94, nfs::thread::CooperativeTimers::Wait);
