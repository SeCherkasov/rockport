#include "core/original_data/shared/text_tokens.h"
#include "game/thread/processor_identity_text.h"
#include "game/thread/processor_clock.h"
#include "platform/threads.h"
#include "platform/clock.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/thread/original_data/objects.h"

namespace nfs::thread {
namespace {

struct __attribute__((may_alias)) CounterSpan {
    unsigned volatile low;
    unsigned volatile high;
};

unsigned long long __attribute__((noipa)) SpinIncoming(const CounterSpan* span) {
    unsigned long long budget = 0xf4240ull;
    const auto start = static_cast<unsigned long long>(ProcessorClock::Counter());
    for (;;) {
        const auto now = static_cast<unsigned long long>(ProcessorClock::Counter());
        if (now == start && --budget == 0) return now;
        const unsigned long long elapsed = now - start;
        const unsigned high = static_cast<unsigned>(elapsed >> 32);
        // Native compares the borrowed high word first, after each callback;
        // it reads the low word only when those high words match.
        const unsigned limitHigh = span->high;
        if (high < limitHigh) continue;
        if (high > limitHigh || static_cast<unsigned>(elapsed) >= span->low)
            return elapsed;
    }
}

}  // namespace

// 0x007EC7A2. The processor's nominal clock in MHz, out of the registry.
// Zero when the key or the value is not there.
unsigned ProcessorClock::RegistryMhz() {
    void* key = nullptr;
    unsigned value = 0u;
    unsigned type = 4u;
    unsigned size = 4u;
    if (::nfs::platform::OpenRegistryKey(
            reinterpret_cast<void*>(0x80000002u),
            reinterpret_cast<const char*>(NFS_AT(rdata_008C1EF0)), &key) == 0) {
        ::nfs::platform::QueryRegistryValue(
            key, reinterpret_cast<const char*>(NFS_AT(rdata_008C1EE8)), nullptr, &type,
            &value, &size);
        ::nfs::platform::CloseRegistryKey(key);
    }
    return value;
}

// 0x007EC7F9. QueryPerformanceCounter, sixty-four bits in edx:eax.
long long ProcessorClock::Counter() {
    // The high output word initially holds entry ECX; only the low word is
    // zeroed. Preserve it even when the platform callback writes just one word.
    asm volatile("push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push $0\n\t.cfi_adjust_cfa_offset 4\n\tmov %%esp,%%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
                 "pop %%eax\n\t.cfi_adjust_cfa_offset -4\n\t"
                 "pop %%edx\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&platform::QueryPerformanceCounter) : "memory");
}

// 0x007EC85E. QueryPerformanceFrequency, the same way.
long long ProcessorClock::CounterFrequency() {
    asm volatile("push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tmov %%esp,%%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
                 "pop %%eax\n\t.cfi_adjust_cfa_offset -4\n\t"
                 "pop %%edx\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&platform::QueryPerformanceFrequency) : "memory");
}

// 0x007EC814. Spin until the performance counter has moved on by span.
//
// The million-turn budget is spent only on turns where the counter has not
// moved at all: it is the way out on a machine whose counter stands still,
// which would otherwise hang here. The comparison against span is unsigned
// and sixty-four bits wide.
unsigned long long ProcessorClock::SpinForTicks(unsigned long long) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&SpinIncoming) : "memory");
}

// 0x007ECB42. The processor's name, as a pointer into the game's own strings.
//
const char* ProcessorClock::Name() {
    const auto& data = Calibration();
    const volatile auto& physical = data;
    const unsigned vendor = data.identityBits;
    if ((vendor & 0x1000000u) != 0u) {
        // Preserve the original full feature-word read.
        const unsigned model = physical.features;
        if ((model & 0x2000000u) == 0u) {
            return reinterpret_cast<const char*>(NFS_AT(rdata_008C1F80));  // Pentium II
        }
        if ((model & 0x4000000u) == 0u) {
            return reinterpret_cast<const char*>(NFS_AT(rdata_008C1F8C));
        }
        return PentiumFour();      // Pentium IV
    }
    if ((vendor & 0x2000000u) != 0u) {
        if ((physical.features & 0x2000000u) == 0u) {
            return reinterpret_cast<const char*>(NFS_AT(rdata_008C1F60));  // Athlon
        }
        if (__builtin_bit_cast(int, data.processorCount) < 2) {
            return reinterpret_cast<const char*>(NFS_AT(rdata_008C1F68));  // AthlonXP
        }
        return reinterpret_cast<const char*>(NFS_AT(rdata_008C1F74));      // AthlonMP
    }
    if ((vendor & 0x4000000u) != 0u) {
        return reinterpret_cast<const char*>(NFS_AT(rdata_008C1F58));      // Cyrix
    }
    if ((vendor & 0x8000000u) != 0u) {
        return reinterpret_cast<const char*>(NFS_AT(rdata_008C1F50));      // WinChip
    }
    return reinterpret_cast<const char*>(NFS_AT(unknownTitlecaseText));          // Unknown
}
}  // namespace nfs::thread

NFS_BIND_CODE(0x007ec7a2, nfs::thread::ProcessorClock::RegistryMhz);
NFS_DIAGNOSTIC_CODE(0x007ec7a2, nfs::thread::ProcessorClock::RegistryMhz);
NFS_BIND_CODE(0x007ec7f9, nfs::thread::ProcessorClock::Counter);
NFS_DIAGNOSTIC_CODE(0x007ec7f9, nfs::thread::ProcessorClock::Counter);
NFS_BIND_CODE(0x007ec814, nfs::thread::ProcessorClock::SpinForTicks);
NFS_DIAGNOSTIC_CODE(0x007ec814, nfs::thread::ProcessorClock::SpinForTicks);
NFS_BIND_CODE(0x007ec85e, nfs::thread::ProcessorClock::CounterFrequency);
NFS_DIAGNOSTIC_CODE(0x007ec85e, nfs::thread::ProcessorClock::CounterFrequency);
NFS_BIND_CODE(0x007ecb42, nfs::thread::ProcessorClock::Name);
NFS_DIAGNOSTIC_CODE(0x007ecb42, nfs::thread::ProcessorClock::Name);
