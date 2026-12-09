#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/runtime/processor_calibration.h"
#include "game/math/scalar/integer_conversion_x87.h"

#include <bit>

#include "platform/clock.h"
#include "platform/threads.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::runtime {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

constexpr auto kCounterLow = NFS_DATA_LOCATION(bss_00982918);
constexpr auto kCounterHigh = NFS_DATA_LOCATION(bss_00982918, 0x4);

inline unsigned long long ReadTsc() {
    unsigned long long stamp;
    __asm__ volatile("rdtsc" : "=A"(stamp) : : "memory");
    return stamp;
}

}  // namespace

// Invocation state only: this is not a binary image or platform record overlay.
struct ProcessorCalibration::Measurement {
    unsigned long long frequency;
    void* process;
    void* thread;
    int priority_class;
    int thread_priority;
    unsigned process_mask;
    unsigned system_mask;
    unsigned long long counter_before;
    unsigned long long stamp_before;
    unsigned long long counter_after;
    unsigned long long stamp_after;
};

// 0x006CB240 returns the low word alone; graphics compares it as signed.
int ProcessorCalibration::ReadFrequencyLowWord() {
    return std::bit_cast<int>(Global<const volatile unsigned>(NFS_LOCATION_ADDRESS(kCounterLow)));
}

__attribute__((noipa, force_align_arg_pointer))
long long ProcessorCalibration::ReadCached() {
    const int high = Global<int>(NFS_LOCATION_ADDRESS(kCounterHigh));
    const unsigned low = Global<unsigned>(NFS_LOCATION_ADDRESS(kCounterLow));
    if (high < 0) {
        return 0;
    }
    if (high > 0 || low > 0u) {
        return static_cast<long long>(
            (static_cast<unsigned long long>(
                 static_cast<unsigned>(high))
             << 32) |
            low);
    }
    return 0;
}

__attribute__((noipa, force_align_arg_pointer))
bool ProcessorCalibration::CheckCapabilities(Measurement& measurement) {
    unsigned flipped;
    __asm__ volatile(
        "pushfl\n\t"
        "popl %%eax\n\t"
        "movl %%eax,%%ebx\n\t"
        "xorl $0x200000,%%eax\n\t"
        "pushl %%eax\n\t"
        "popfl\n\t"
        "pushfl\n\t"
        "popl %%eax\n\t"
        "xorl %%ebx,%%eax"
        : "=a"(flipped)
        :
        : "ebx", "cc", "memory");
    if (flipped == 0u) {
        return false;
    }

    unsigned features;
    {
        unsigned leaf = 1u;
        __asm__ volatile("cpuid"
                         : "+a"(leaf), "=d"(features)
                         :
                         : "ebx", "ecx", "memory");
    }
    if ((features & 0x10u) == 0u) {
        return false;
    }

    unsigned long long& frequency = measurement.frequency;
    if (::nfs::platform::QueryPerformanceFrequency(&frequency) == 0) {
        return false;
    }

    return true;
}

__attribute__((noipa, force_align_arg_pointer))
void ProcessorCalibration::CaptureScheduling(Measurement& measurement) {
    void*& process = measurement.process;
    void*& thread = measurement.thread;
    measurement.process = ::nfs::platform::CurrentProcess();
    measurement.thread = ::nfs::platform::CurrentThread();
    measurement.priority_class =
        ::nfs::platform::ProcessPriority(process);
    measurement.thread_priority =
        ::nfs::platform::ThreadPriority(thread);
    unsigned& process_mask = measurement.process_mask;
    unsigned& system_mask = measurement.system_mask;
    ::nfs::platform::ProcessAffinity(process, &process_mask,
                                                 &system_mask);
    ::nfs::platform::SetProcessPriority(process, 0x100u);
    ::nfs::platform::SetThreadPriority(thread, 0xfu);
    unsigned leaf =
        ::nfs::platform::SetProcessAffinity(process, 1u);
    __asm__ volatile("cpuid"
                     : "+a"(leaf)
                     :
                     : "ebx", "ecx", "edx", "memory");
}

__attribute__((noipa, force_align_arg_pointer))
void ProcessorCalibration::MeasureInterval(Measurement& measurement, unsigned sleep_ms) {
    unsigned long long& counter_before = measurement.counter_before;
    ::nfs::platform::QueryPerformanceCounter(&counter_before);
    measurement.stamp_before = ReadTsc();
    ::nfs::platform::SleepMilliseconds(sleep_ms);
    unsigned long long& counter_after = measurement.counter_after;
    ::nfs::platform::QueryPerformanceCounter(&counter_after);
    measurement.stamp_after = ReadTsc();
}

__attribute__((noipa, force_align_arg_pointer))
void ProcessorCalibration::RestoreScheduling(const Measurement& measurement) {
    void* const process = measurement.process;
    void* const thread = measurement.thread;
    const unsigned process_mask = measurement.process_mask;
    const int thread_priority = measurement.thread_priority;
    const int priority_class = measurement.priority_class;
    ::nfs::platform::SetProcessAffinity(process, process_mask);
    ::nfs::platform::SetThreadPriority(
        thread, static_cast<unsigned>(thread_priority));
    ::nfs::platform::SetProcessPriority(
        process, static_cast<unsigned>(priority_class));
}

__attribute__((noipa, force_align_arg_pointer))
long long ProcessorCalibration::PublishMeasurement(const Measurement& measurement) {
    const unsigned long long stamp_before = measurement.stamp_before;
    const unsigned long long stamp_after = measurement.stamp_after;
    const unsigned long long counter_before = measurement.counter_before;
    const unsigned long long counter_after = measurement.counter_after;
    const unsigned long long frequency = measurement.frequency;
    // Keep each unsigned conversion and both CRT truncations in one x87 chain.
    const unsigned long long stamps = stamp_after - stamp_before;
    const unsigned long long counts = counter_after - counter_before;
    struct NumericWords {
        unsigned long long stampsLow, stampsHigh;
        unsigned long long countsLow, countsHigh;
        unsigned long long rateLow, rateHigh;
        long long ticks;
    } words = {stamps & 0x7fffffffffffffffull,
               stamps & 0x8000000000000000ull,
               counts & 0x7fffffffffffffffull,
               counts & 0x8000000000000000ull,
               frequency & 0x7fffffffffffffffull,
               frequency & 0x8000000000000000ull, 0};
    long long speed;
    asm volatile(
        "fildll 0(%%esi)\n\t"
        "fildll 8(%%esi)\n\t"
        "fchs\n\t"
        "faddp %%st, %%st(1)\n\t"
        "fildll 16(%%esi)\n\t"
        "fildll 24(%%esi)\n\t"
        "fchs\n\t"
        "faddp %%st, %%st(1)\n\t"
        "fildll 32(%%esi)\n\t"
        "fildll 40(%%esi)\n\t"
        "fchs\n\t"
        "faddp %%st, %%st(1)\n\t"
        "fdivrp %%st, %%st(1)\n\t"
        "fdivrp %%st, %%st(1)\n\t"
        "call " NFS_ASM_TRUNCATE_X87 "\n\t"
        "movl %%eax, 48(%%esi)\n\t"
        "movl %%edx, 52(%%esi)\n\t"
        "fildll 48(%%esi)\n\t"
        "fmuls " NFS_ASM_AT(sharedAudioAndMathFloat1eMinus6, +0x0, 0x00896abc) "\n\t"
        "call " NFS_ASM_TRUNCATE_X87
        : "=A"(speed), "+m"(words)
        : "S"(&words)
        : "ecx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");

    ::nfs::StoreWordAt(NFS_LOCATION_ADDRESS(kCounterLow), static_cast<unsigned>(speed));
    ::nfs::StoreWordAt(
        NFS_LOCATION_ADDRESS(kCounterHigh),
        static_cast<unsigned>(static_cast<unsigned long long>(speed) >> 32));
    return speed;
}

// 6CAF90: zero requests only read the cache; failed capability gates return zero.
__attribute__((noipa, force_align_arg_pointer))
long long ProcessorCalibration::Measure(unsigned sleep_ms) {
    if (sleep_ms < 1u) return ReadCached();
    Measurement measurement;
    if (!CheckCapabilities(measurement)) return 0;
    CaptureScheduling(measurement);
    MeasureInterval(measurement, sleep_ms);
    RestoreScheduling(measurement);
    return PublishMeasurement(measurement);
}

}  // namespace nfs::runtime

NFS_BIND_CODE(0x006caf90, nfs::runtime::ProcessorCalibration::Measure);
NFS_DIAGNOSTIC_CODE(0x006caf90, nfs::runtime::ProcessorCalibration::Measure);
