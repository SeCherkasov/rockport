#include "game/thread/periodic_timer.h"
#include "game/thread/thread_launcher.h"
#include "game/memory/pools/platform_block_transfers.h"
#include "platform/clock.h"
#include "platform/threads.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::thread {

constinit periodic_timer_detail::PeriodicTimerActivity periodic_timer_detail::activity{};

namespace {
using periodic_timer_detail::Activity;

// The handle is stored as a word so the invalid initial value is constant.
struct __attribute__((may_alias)) PeriodicTimerSchedule {
    unsigned volatile handleWord;
    unsigned unk_04;
    TimerWordPair due;
    TimerWordPair period;
};
static_assert(sizeof(PeriodicTimerSchedule) == 24);
static_assert(offsetof(PeriodicTimerSchedule, due) == 8);
static_assert(offsetof(PeriodicTimerSchedule, period) == 16);

constinit PeriodicTimerSchedule schedule{0xffffffffu, 0u, {}, {}};
constinit volatile unsigned initialized{};

PeriodicTimerSchedule& Schedule() {
    return schedule;
}

unsigned volatile& Initialized() {
    return initialized;
}

// Both reset packets remain pending until both calls have returned.
void __attribute__((noipa, optimize("no-omit-frame-pointer"))) ResetStartup() {
    asm volatile(
        "push $32\n\tpush %%esi\n\tcall %P[clear]\n\t"
        "push $24\n\tpush %%ebx\n\tcall %P[clear]\n\tadd $16,%%esp"
        :
        : "S"(&Activity()), "b"(&Schedule()),
          [clear] "i"(&::nfs::memory::PlatformBlockTransfers::Clear)
        : "eax", "ecx", "edx", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

// Native 7EC6BA..6CC: three pending words, tick reset, creation, actual rate.
int __attribute__((noipa, optimize("no-omit-frame-pointer")))
CreateAndCaptureRate(const volatile int* incomingRate) {
    int rate;
    asm volatile(
        "push $0\n\tpush $1\n\tpush $0\n\t"
        "movl $0,%[ticks]\n\tcall %P[create]\n\tadd $12,%%esp\n\t"
        "mov (%%esi),%%edi\n\tmov %%eax,(%%ebx)"
        : "=D"(rate)
        : "S"(incomingRate), "b"(&Schedule()),
          [ticks] "m"(Activity().ticks),
          [create] "i"(&::nfs::platform::CreateWaitableTimer)
        : "eax", "ecx", "edx", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return rate;
}

// The signed quotient is sign-extended only after all six launch words exist.
void __attribute__((noipa, optimize("no-omit-frame-pointer")))
LaunchWithPeriod(int rate) {
    asm volatile(
        "mov $10000000,%%eax\n\tcdq\n\tidiv %%esi\n\t"
        "push $2\n\tpush $0\n\tpush $0\n\tpush $0\n\t"
        "push $%c[run]\n\tpush $0\n\tcdq\n\t"
        "mov %%eax,16(%%ebx)\n\tmov %%edx,20(%%ebx)\n\t"
        "call %P[start]\n\tadd $24,%%esp"
        :
        : "S"(rate), "b"(&Schedule()), [run] "i"(&PeriodicTimer::Run),
          [start] "i"(&ThreadLauncher::Start)
        : "eax", "ecx", "edx", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

// Native 7EC710..741: split reads and carry precede the six-word arm packet;
// that packet precedes due-time and held-rate publication.
void __attribute__((noipa, optimize("no-omit-frame-pointer")))
PublishFirstDue(const TimerWordPair* stamp, int rate) {
    asm volatile(
        "mov 16(%%ebx),%%eax\n\tadd (%%esi),%%eax\n\t"
        "mov 20(%%ebx),%%ecx\n\tadc 4(%%esi),%%ecx\n\t"
        "push $0\n\tpush $0\n\tpush $0\n\tpush $0\n\t"
        "lea 8(%%ebx),%%edx\n\tpush %%edx\n\tpush (%%ebx)\n\t"
        "mov %%eax,8(%%ebx)\n\tmov %%ecx,12(%%ebx)\n\t"
        "mov %%edi,%[liveRate]\n\tcall %P[arm]\n\tadd $24,%%esp"
        :
        : "b"(&Schedule()), "S"(stamp), "D"(rate),
          [liveRate] "m"(Activity().rate),
          [arm] "i"(&::nfs::platform::SetWaitableTimer)
        : "eax", "ecx", "edx", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

int __attribute__((noipa)) StartIncoming(const volatile int* incomingRate) {
    if (Initialized() == 0u) {
        ResetStartup();
        Activity().totalTicks = 0u;
        Initialized() = 1u;
    }

    const int rate = CreateAndCaptureRate(incomingRate);
    LaunchWithPeriod(rate);

    unsigned short systemTime[8];
    TimerWordPair stamp;
    ::nfs::platform::ReadSystemTime(systemTime);
    ::nfs::platform::SystemTimeToFileTime(systemTime, &stamp);
    PublishFirstDue(&stamp, rate);
    return Activity().rate;
}

// Keep the low-word write, late high-word read, pending zero and ADC together.
void __attribute__((noipa, optimize("no-omit-frame-pointer"))) AdvanceAndArm() {
    asm volatile(
        "mov 16(%%ebx),%%eax\n\tadd %%eax,8(%%ebx)\n\t"
        "mov 20(%%ebx),%%eax\n\tpush $0\n\tadc %%eax,12(%%ebx)\n\t"
        "push $0\n\tpush $0\n\tpush $0\n\tlea 8(%%ebx),%%eax\n\t"
        "push %%eax\n\tpush (%%ebx)\n\tcall %P[arm]\n\tadd $24,%%esp"
        :
        : "b"(&Schedule()), [arm] "i"(&::nfs::platform::SetWaitableTimer)
        : "eax", "ecx", "edx", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

// The wake handle is captured on the stack before either period word changes.
void __attribute__((noipa, optimize("no-omit-frame-pointer"))) WakeForStop() {
    asm volatile(
        "push (%%ebx)\n\tandl $0,16(%%ebx)\n\tandl $0,20(%%ebx)\n\t"
        "call %P[wake]\n\tadd $4,%%esp"
        :
        : "b"(&Schedule()), [wake] "i"(&::nfs::platform::SetEvent)
        : "eax", "ecx", "edx", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

// Native 7EC789..79E retains the reset packet through invalid-handle storage.
void* __attribute__((noipa, optimize("no-omit-frame-pointer"))) ResetStopped() {
    void* result;
    asm volatile(
        "push $24\n\tpush %%ebx\n\tcall %P[clear]\n\t"
        "orl $-1,(%%ebx)\n\tadd $8,%%esp"
        : "=a"(result)
        : "b"(&Schedule()), [clear] "i"(&::nfs::memory::PlatformBlockTransfers::Clear)
        : "ecx", "edx", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return result;
}

unsigned __attribute__((noipa)) SleepTicksIncoming(const volatile int* ticks) {
    int rate = static_cast<int>(PeriodicTimer::Rate());
    if (rate == 0) rate = 100;
    const int product = __builtin_bit_cast(int, static_cast<unsigned>(*ticks) * 1000u);
    return platform::SleepAlertable(static_cast<unsigned>(product / rate), 1);
}
}  // namespace

unsigned PeriodicTimer::Rate() {
    return static_cast<unsigned>(Activity().rate);
}

unsigned PeriodicTimer::Ticks() { return Activity().ticks; }

unsigned PeriodicTimer::SleepTicks(int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&SleepTicksIncoming) : "memory");
}

int PeriodicTimer::Start(int) {
    asm volatile(
        "lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[start]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :
        : [start] "i"(&StartIncoming)
        : "memory");
}

int PeriodicTimer::Run() {
    for (;;) {
        ::nfs::platform::WaitForObject(reinterpret_cast<void*>(Schedule().handleWord), 0xffffffffu);
        const unsigned low = Schedule().period.low;
        const unsigned high = Schedule().period.high;
        if ((low | high) == 0u) {
            Activity().rate = 0;
            return 0;
        }

        Activity().ticks = Activity().ticks + 1u;
        Activity().totalTicks = Activity().totalTicks + 1u;
        for (unsigned index = 0; index < 8; ++index) {
            PeriodicTimerCallback* const callback = Activity().callbacks[index];
            if (callback != nullptr) {
                callback();
            }
        }
        AdvanceAndArm();
    }
}

void* PeriodicTimer::Stop() {
    WakeForStop();
    while (Activity().rate != 0) {
        platform::SleepAlertable(1u, 1);
    }
    ::nfs::platform::CloseHandle(reinterpret_cast<void*>(Schedule().handleWord));
    return ResetStopped();
}

void PeriodicTimer::AddCallback(PeriodicTimerCallback* callback) {
    auto& callbacks = Activity().callbacks;
    for (const auto& slot : callbacks) {
        if (slot == callback) return;
    }
    for (auto& slot : callbacks) {
        if (slot == nullptr) {
            slot = callback;
            return;
        }
    }
}

void PeriodicTimer::RemoveCallback(PeriodicTimerCallback* callback) {
    for (auto& slot : Activity().callbacks) {
        if (slot == callback) {
            slot = nullptr;
            return;
        }
    }
}

}  // namespace nfs::thread

NFS_BIND_CODE(0x007ec67e, nfs::thread::PeriodicTimer::Start);
NFS_BIND_CODE(0x007ecdbc, nfs::thread::PeriodicTimer::Rate);
NFS_DIAGNOSTIC_CODE(0x007ecdbc, nfs::thread::PeriodicTimer::Rate);
NFS_BIND_CODE(0x007ec2a8, nfs::thread::PeriodicTimer::SleepTicks);
NFS_DIAGNOSTIC_CODE(0x007ec2a8, nfs::thread::PeriodicTimer::SleepTicks);
NFS_DIAGNOSTIC_CODE(0x007ec67e, nfs::thread::PeriodicTimer::Start);
NFS_BIND_CODE(0x007ec601, nfs::thread::PeriodicTimer::Run);
NFS_DIAGNOSTIC_CODE(0x007ec601, nfs::thread::PeriodicTimer::Run);
NFS_BIND_CODE(0x007ec750, nfs::thread::PeriodicTimer::Stop);
NFS_DIAGNOSTIC_CODE(0x007ec750, nfs::thread::PeriodicTimer::Stop);
NFS_BIND_CODE(0x007ecce4, nfs::thread::PeriodicTimer::AddCallback);
NFS_DIAGNOSTIC_CODE(0x007ecce4, nfs::thread::PeriodicTimer::AddCallback);
NFS_BIND_CODE(0x007ecd1a, nfs::thread::PeriodicTimer::RemoveCallback);
NFS_DIAGNOSTIC_CODE(0x007ecd1a, nfs::thread::PeriodicTimer::RemoveCallback);
