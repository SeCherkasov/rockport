#include "game/thread/processor_identity_text.h"
#include "game/thread/processor_clock.h"
#include "game/memory/pools/platform_block_transfers.h"
#include "game/runtime/unsigned_division.h"
#include "game/runtime/processor_features.h"
#include "platform/clock.h"
#include "platform/threads.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/thread/original_data/objects.h"

namespace nfs::thread {

constinit ProcessorClock::CalibrationData ProcessorClock::calibration_{};
constinit unsigned char ProcessorClock::initialized_{};

namespace {
inline long long DivideU64(long long dividend, long long divisor) {
    return static_cast<long long>(::nfs::runtime::UnsignedDivision::Quotient(
        static_cast<unsigned long long>(dividend),
        static_cast<unsigned long long>(divisor)));
}

}  // namespace
}  // namespace nfs::thread


namespace nfs::thread {
namespace {

template <typename T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}

// Keep the native ordered byte copy, including its terminator.
inline void CopyString(char* dst, const char* src) {
    unsigned char c;
    do {
        c = static_cast<unsigned char>(*src++);
        *dst++ = static_cast<char>(c);
        __asm__ volatile("" ::: "memory");
    } while (c != 0);
}

// `rep movsd` of whole dwords, then the odd tail — the original's own shape.
inline void CopyDwords(void* dst, const void* src, unsigned dwords) {
    __asm__ volatile("rep movsl"
                     : "+D"(dst), "+S"(src), "+c"(dwords)
                     :
                     : "memory");
}

}  // namespace
}  // namespace nfs::thread

// ---------------------------------------------------------------------------
// The processor probe and the clock it calibrates.
// ---------------------------------------------------------------------------

namespace nfs::thread {
namespace {

// cpuid with ebx saved by hand. GCC keeps the GOT pointer in ebx on x86-32 and
// will not let it be an output on every configuration; the exchange pair is the
// form that compiles everywhere and emits the same three instructions.
inline void CpuIdInto(unsigned leaf, unsigned* out) {
    unsigned a, b, c, d;
    __asm__ volatile("xchgl %%ebx, %k1\n\tcpuid\n\txchgl %%ebx, %k1"
                     : "=a"(a), "=&r"(b), "=c"(c), "=d"(d)
                     : "0"(leaf));
    // The original stores them eax, ebx, edx, ecx -- not in register order.
    out[0] = a;
    out[1] = b;
    out[2] = d;
    out[3] = c;
}

// Thirteen bytes, the vendor string and its terminator, compared the way the
// original does it: `repz cmpsb` with ecx = 13.
inline bool SameThirteen(const void* left, const void* right) {
    const void* a = left;
    const void* b = right;
    unsigned count = 13u;
    unsigned char equal;
    __asm__ volatile("repz cmpsb\n\tsete %0"
                     : "=q"(equal), "+S"(a), "+D"(b), "+c"(count)
                     :
                     : "memory", "cc");
    return equal != 0;
}

inline unsigned ReadTimeStamp() {
    return static_cast<unsigned>(::nfs::platform::ProcessorCounter());
}

}  // namespace

// 0x007ec948. Fills the 0x38-byte block at 0x009bb0c8 out of cpuid and answers
// the x87 control word. The vendor flag byte is 0x009bb0db, which is why the
// later `test DWORD PTR ds:0x9bb0d8,0x2000000` reads a dword four bytes below
// it: bit 25 of that dword is bit 1 of the flag byte -- AuthenticAMD -- and the
// extended-leaf query is guarded on the vendor, not on a feature.
int ProcessorClock::Probe() {
    auto& data = Calibration();
    memory::PlatformBlockTransfers::Clear(&data, sizeof(data));

    if (::nfs::runtime::CpuId::ProbeRestoringFlags() == 0) {
        const int stepping = ::nfs::runtime::CpuId::HasCyrixFlags();
        unsigned patch = (static_cast<unsigned>(stepping) << 26) ^
                         data.identityBits;
        patch &= 0x4000000u;
        data.identityBits ^= patch;
    } else {
        unsigned char info[64];
        ::nfs::platform::ReadSystemInfo(info);
        data.processorCount = At<unsigned>(info, 0x14u);  // processors

        unsigned regs[4];
        CpuIdInto(0u, regs);
        const int highest = static_cast<int>(regs[0]);
        // ebx, edx, ecx of leaf zero are the twelve vendor bytes.
        CopyDwords(data.vendor, &regs[1], 3u);
        data.vendor[12] = 0;

        if (highest > 0) {
            if (SameThirteen(data.vendor, IntelVendor())) {
                data.vendorFlags |= 0x1u;   // GenuineIntel
            } else if (SameThirteen(data.vendor, AmdVendor())) {
                data.vendorFlags |= 0x2u;   // AuthenticAMD
            } else if (SameThirteen(data.vendor, reinterpret_cast<const void*>(NFS_AT(rdata_008C1F30)))) {
                data.vendorFlags |= 0x4u;   // CyrixInstead
            } else if (SameThirteen(data.vendor, reinterpret_cast<const void*>(NFS_AT(rdata_008C1F20)))) {
                data.vendorFlags |= 0x8u;   // CentaurHauls
            }

            CpuIdInto(1u, regs);
            const unsigned signature = regs[0];
            data.family =
                static_cast<unsigned char>((signature >> 8) & 0xfu);   // family
            data.stepping =
                static_cast<unsigned char>(signature & 0xfu);          // stepping
            data.model =
                static_cast<unsigned char>((signature >> 4) & 0xfu);   // model

            CpuIdInto(0x80000000u, regs);
            if ((data.identityBits & 0x2000000u) != 0 &&
                regs[0] > 0x80000000u) {
                CpuIdInto(0x80000001u, regs);
                data.features |= regs[2] & 0x80400000u;
            }

            CpuIdInto(1u, regs);
            data.features |= regs[2] & 0x6000000u;
            if ((data.features & 0x2000000u) != 0) {
                reinterpret_cast<unsigned char*>(&data.features)[2] |= 0x40u;
            }

            if (highest >= 2) {
                CpuIdInto(2u, regs);
            }
        }
    }

    unsigned short control = 0;
    __asm__ volatile("fnstcw %0" : "=m"(control));
    return control;
}

// 0x007EC875: discard the first sample, then retain the two smallest deltas.
int ProcessorClock::MeasureSpinCost() {

    const long long ticks = CounterFrequency();
    const long long fifth = DivideU64(ticks, 5);

    unsigned previous = 0;
    unsigned result = 0;
    for (int round = 0; round < 5; ++round) {
        SpinForTicks(1);
        const unsigned before = ReadTimeStamp();
        SpinForTicks(static_cast<unsigned long long>(fifth));
        const unsigned delta = ReadTimeStamp() - before;

        if (round != 0) {
            if (delta < previous || previous == 0) {
                result = previous;
                previous = delta;
            } else if (delta < result || result == 0) {
                result = delta;
            }
        }
    }
    if (result == 0) {
        result = previous;
    }
    return static_cast<int>(result);
}

// 0x007ecbbe. The cached clock frequency, computed once. 0x009bb100 is the
// "already done" byte and the answer lives at 0x009bb0c8 as a 64-bit value.
// The divisor is a million when the registry answered, and five when it
// did not and the spin measurement stood in for it.
long long ProcessorClock::Frequency() {
    auto& data = Calibration();
    auto& initialized = FrequencyInitialized();
    if (initialized == 1u) {
        return data.frequency;
    }
    initialized = 1u;

    Probe();
    int measured = RegistryMhz();
    unsigned divisor = 0xf4240u;
    if (measured == 0) {
        measured = MeasureSpinCost();
        divisor = 5u;
    }

    const unsigned long long measuredTicks = static_cast<unsigned>(measured);
    const long long value = static_cast<long long>(measuredTicks * divisor);

    if (value != 0) {
        data.frequency = value;
        CopyString(data.processorName, Name());
    } else {
        memory::PlatformBlockTransfers::Clear(&data, sizeof(data));
    }

    return value;
}

}  // namespace nfs::thread

NFS_BIND_CODE(0x007ec948, nfs::thread::ProcessorClock::Probe);
NFS_DIAGNOSTIC_CODE(0x007ec948, nfs::thread::ProcessorClock::Probe);
NFS_BIND_CODE(0x007ec875, nfs::thread::ProcessorClock::MeasureSpinCost);
NFS_DIAGNOSTIC_CODE(0x007ec875, nfs::thread::ProcessorClock::MeasureSpinCost);
NFS_BIND_CODE(0x007ecbbe, nfs::thread::ProcessorClock::Frequency);
NFS_DIAGNOSTIC_CODE(0x007ecbbe, nfs::thread::ProcessorClock::Frequency);
