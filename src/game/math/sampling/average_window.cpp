#include "game/math/sampling/sample_bits.h"
#include "game/math/curves/curve_operands.h"
#if defined(__x86_64__)
#define NFS_CURVE_REAL Real
#else
#define NFS_CURVE_REAL ::nfs::math::Calculation
#endif
#include "game/math/calculation.h"
#if defined(__x86_64__)
#include <cstdlib>
#include <cstdint>
#endif
#include "game/math/calculation.h"
#if !defined(__x86_64__)
#include "core/original_data/shared/shared_numeric_constants.h"
#endif
#include "game/math/sampling/average_window.h"

#include "core/fill.h"
#if !defined(__x86_64__)
#include "core/hook.h"
#endif
#include "core/original.h"
#include "game/math/scalar/integer_conversion.h"
#if !defined(__x86_64__)
#include "game/memory/legacy/memory.h"
#endif
#include "platform/runtime_cleanup.h"
#if !defined(__x86_64__)
#include "game/math/original_data/objects.h"
#endif
#if !defined(__x86_64__)
#include "core/original_data/shared/objects.h"
#endif

namespace nfs::math {
namespace {

using SampleWord = unsigned __attribute__((may_alias));
void RunCleanup(void (*operation)(void*), void (*cleanup)(void*), void* payload) {
#if defined(__x86_64__)
    try { operation(payload); } catch (...) { cleanup(payload); throw; }
    cleanup(payload);
#else
    platform::RunWithRuntimeCleanup(operation, cleanup, payload);
#endif
}

void StoreBits(volatile float& destination, unsigned bits) {
    *reinterpret_cast<volatile SampleWord*>(&destination) = bits;
}

std::uintptr_t Vtable() {
#if defined(__x86_64__)
    static constexpr auto slots = &AverageWindow::Delete;
    return reinterpret_cast<std::uintptr_t>(&slots);
#else
 return NFS_AT(rdata_008A8AC4, 0x18);
#endif
}
#if !defined(__x86_64__)
const char* WindowTag() { return reinterpret_cast<const char*>(NFS_AT(rdata_008A8AC4)); }
#endif

#if defined(__x86_64__)
bool IsZero(const float& value) { return value == ::nfs::math::CurveOperands::Zero(); }
bool IsPositive(const float& value) { return value > ::nfs::math::CurveOperands::Zero(); }
bool HasExpired(unsigned stampBits, const float& oldestStamp,
                const volatile unsigned& durationBits) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> bool {
#endif

    return (static_cast<NFS_CURVE_REAL>(__builtin_bit_cast(float, stampBits)) - oldestStamp) >
           __builtin_bit_cast(float, static_cast<unsigned>(durationBits));

#if defined(__x86_64__)
    });
#endif
}

#else
bool IsZero(const float& value) {
    const auto& zero = *reinterpret_cast<const float*>(NFS_AT(sharedFloatZero));
    unsigned short status;
    asm volatile("flds %1\n\tflds %2\n\tfucompp\n\tfnstsw %%ax"
                 : "=a"(status) : "m"(zero), "m"(value) : "st", "st(1)", "memory");
    return (status & 0x4400u) == 0x4000u;
}

bool IsPositive(const float& value) {
    const auto& zero = *reinterpret_cast<const float*>(NFS_AT(sharedFloatZero));
    unsigned short status;
    asm volatile("flds %1\n\tfcomps %2\n\tfnstsw %%ax"
                 : "=a"(status) : "m"(value), "m"(zero) : "st", "memory");
    return (status & 0x4100u) == 0;
}

bool HasExpired(unsigned stampBits, const float& oldestStamp,
                const volatile unsigned& durationBits) {
    unsigned short status;
    // Compare the extended subtraction directly; no binary32 difference slot.
    asm volatile("flds %1\n\tfsubs %2\n\tfcomps %3\n\tfnstsw %%ax"
                 : "=a"(status) : "m"(stampBits), "m"(oldestStamp), "m"(durationBits)
                 : "st", "memory");
    return (status & 0x4100u) == 0;
}

#endif

}  // namespace

struct AverageWindow::Lifetime {
    AverageWindow* window;
    const volatile unsigned* durationWord;
    unsigned rateBits;
    volatile int stage;
};

void AverageWindow::DestroySamples(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    if (lifetime.stage == 0) {
        lifetime.stage = -1;
        lifetime.window->samples.Destroy();
    }
}

void AverageWindow::ConstructStorage(void* payload) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#endif

    auto& lifetime = *static_cast<Lifetime*>(payload);
    AverageWindow* const window = lifetime.window;
    auto& storage = *static_cast<volatile AverageWindow*>(window);
    #if defined(__x86_64__)
    const float half = 0.5f;
#else
    const auto& half = *reinterpret_cast<const float*>(NFS_AT(sharedGeneralHalf));
#endif
#if defined(__x86_64__)
    const NFS_CURVE_REAL capacity = static_cast<NFS_CURVE_REAL>(__builtin_bit_cast(float, static_cast<unsigned>(*lifetime.durationWord))) *
        __builtin_bit_cast(float, lifetime.rateBits) + half;
    const int count = IntegerConversion::ToInt32(capacity);
#else
    NFS_CURVE_REAL capacity;
    asm volatile("flds %1\n\tfmuls %2\n\tfadds %3"
                 : "=t"(capacity) : "m"(*lifetime.durationWord), "m"(lifetime.rateBits),
                   "m"(half) : "memory");
    const int count = IntegerConversion::ToInt32(capacity);
#endif
    window->samples.Initialize(__builtin_bit_cast(unsigned, count));
    const unsigned bytes = static_cast<unsigned>(storage.samples.capacity) * 4u;
    lifetime.stage = 0;
    storage.oldest = 0;
    storage.durationBits = *lifetime.durationWord;
    storage.samples.vtable = Vtable();
    storage.timestampBytes = bytes;
    #if defined(__x86_64__)
    float* const timestamps = static_cast<float*>(std::malloc(bytes));
#else
    float* const timestamps = static_cast<float*>(memory::PoolAlloc(bytes, WindowTag()));
#endif
    const unsigned fillBytes = static_cast<unsigned>(storage.samples.capacity) * 4u;
    storage.timestamps = timestamps;
    FillBlock(timestamps, 0, fillBytes);
    lifetime.stage = -1;

#if defined(__x86_64__)
    });
#endif
}

AverageWindow* AverageWindow::Initialize(const unsigned& durationWord, unsigned rateBits) {
    Lifetime lifetime{this, &durationWord, rateBits, -1};
    RunCleanup(ConstructStorage, DestroySamples, &lifetime);
    return this;
}

void AverageWindow::ReleaseStorage(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    AverageWindow* const window = lifetime.window;
    auto& storage = *static_cast<volatile AverageWindow*>(window);
    storage.samples.vtable = Vtable();
    float* const timestamps = storage.timestamps;
#if !defined(__x86_64__)
    const unsigned bytes = storage.timestampBytes;
#endif
    lifetime.stage = 0;
    if (timestamps != nullptr)
#if defined(__x86_64__)
        std::free(timestamps);
#else
        memory::PoolFree(timestamps, bytes, WindowTag());
#endif
    lifetime.stage = -1;
    window->samples.Destroy();
}

void AverageWindow::Destroy() {
    Lifetime lifetime{this, nullptr, 0, -1};
    RunCleanup(ReleaseStorage, DestroySamples, &lifetime);
}

#if defined(__x86_64__)
void AverageWindow::Reset(unsigned valueBits) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#endif

    auto& storage = *static_cast<volatile AverageWindow*>(this);
    for (int index = 0; index < storage.samples.capacity; ++index) {
        storage.samples.ring[index] = QuietSample(valueBits);
        StoreBits(storage.timestamps[index], 0);
    }
    const int capacity = storage.samples.capacity;
    StoreBits(storage.samples.mean, 0);
    storage.samples.count = 0;
    storage.oldest = 0;
    storage.samples.cursor = 0;
    storage.samples.sum = static_cast<float>(static_cast<NFS_CURVE_REAL>(capacity) * __builtin_bit_cast(float, valueBits));

#if defined(__x86_64__)
    });
#endif
}
Calculation AverageWindow::OldestValue() const {
    const auto& storage = *static_cast<const volatile AverageWindow*>(this);
    return storage.samples.ring[storage.oldest];
}
Calculation AverageWindow::OldestTimestamp() const {
    const auto& storage = *static_cast<const volatile AverageWindow*>(this);
    return storage.timestamps[storage.oldest];
}
void AverageWindow::Record(unsigned valueBits, unsigned stampBits) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#endif

    auto& storage = *static_cast<volatile AverageWindow*>(this);
    const unsigned cursor = storage.samples.cursor;
    float* const cell = storage.samples.ring + cursor;
    if (IsZero(*cell) && IsZero(storage.timestamps[cursor]))
        storage.samples.count = static_cast<unsigned char>(storage.samples.count + 1);
    else storage.samples.sum = static_cast<float>(static_cast<NFS_CURVE_REAL>(storage.samples.sum) - *cell);
    storage.samples.sum = static_cast<float>(static_cast<NFS_CURVE_REAL>(__builtin_bit_cast(float, valueBits)) + storage.samples.sum);
    StoreBits(*cell, valueBits);
    storage.timestamps[storage.samples.cursor] = QuietSample(stampBits);
    while (HasExpired(stampBits, storage.timestamps[storage.oldest], storage.durationBits)) {
        const int index = storage.oldest;
        if (IsPositive(storage.timestamps[index])) {
            float* const expired = storage.samples.ring + index;
            storage.samples.sum = static_cast<float>(static_cast<NFS_CURVE_REAL>(storage.samples.sum) - *expired);
            StoreBits(*expired, 0);
            StoreBits(storage.timestamps[storage.oldest], 0);
            storage.samples.count = static_cast<unsigned char>(storage.samples.count - 1);
        }
        const int next = __builtin_bit_cast(int, __builtin_bit_cast(unsigned, storage.oldest) + 1u);
        storage.oldest = next;
        if (next >= storage.samples.capacity) storage.oldest = 0;
    }
    const int count = storage.samples.count;
    const unsigned char capacity = storage.samples.capacity;
    const unsigned char next = static_cast<unsigned char>(storage.samples.cursor + 1);
    storage.samples.cursor = next;
    storage.samples.mean = static_cast<float>(static_cast<NFS_CURVE_REAL>(storage.samples.sum) / count);
    if (next >= capacity) storage.samples.cursor = 0;

#if defined(__x86_64__)
    });
#endif
}
#else
void AverageWindow::Reset(unsigned valueBits) {
    auto& storage = *static_cast<volatile AverageWindow*>(this);
    if (storage.samples.capacity != 0) {
        int index = 0;
        do {
            float* const ring = storage.samples.ring;
            asm volatile("flds %1\n\tfstps %0"
                         : "=m"(ring[index]) : "m"(valueBits) : "st", "memory");
            float* const stamps = storage.timestamps;
            StoreBits(stamps[index], 0);
            const int capacity = storage.samples.capacity;
            ++index;
            if (index >= capacity) break;
        } while (true);
    }
    const int capacity = storage.samples.capacity;
    StoreBits(storage.samples.mean, 0);
    storage.samples.count = 0;
    ::nfs::math::Calculation count;
    asm volatile("fildl %1" : "=t"(count) : "m"(capacity) : "memory");
    storage.oldest = 0;
    storage.samples.cursor = 0;
    asm volatile("fmuls %1\n\tfstps %0"
                 : "=m"(storage.samples.sum) : "m"(valueBits), "t"(count) : "st", "memory");
}

::nfs::math::Calculation AverageWindow::OldestValue() const {
    const auto& storage = *static_cast<const volatile AverageWindow*>(this);
    const int index = storage.oldest;
    const float* const ring = storage.samples.ring;
    ::nfs::math::Calculation answer;
    asm volatile("flds %1" : "=t"(answer) : "m"(ring[index]) : "memory");
    return answer;
}

::nfs::math::Calculation AverageWindow::OldestTimestamp() const {
    const auto& storage = *static_cast<const volatile AverageWindow*>(this);
    const int index = storage.oldest;
    const float* const stamps = storage.timestamps;
    ::nfs::math::Calculation answer;
    asm volatile("flds %1" : "=t"(answer) : "m"(stamps[index]) : "memory");
    return answer;
}

void AverageWindow::Record(unsigned valueBits, unsigned stampBits) {
    auto& storage = *static_cast<volatile AverageWindow*>(this);
    const unsigned cursor = storage.samples.cursor;
    float* const cell = storage.samples.ring + cursor;
    if (IsZero(*cell) && IsZero(storage.timestamps[cursor])) {
        storage.samples.count = static_cast<unsigned char>(storage.samples.count + 1);
    } else {
        asm volatile("flds %0\n\tfsubs %1\n\tfstps %0"
                     : "+m"(storage.samples.sum) : "m"(*cell) : "st", "memory");
    }
    asm volatile("flds %1\n\tfadds %0\n\tfstps %0"
                 : "+m"(storage.samples.sum) : "m"(valueBits) : "st", "memory");
    StoreBits(*cell, valueBits);
    const unsigned writeCursor = storage.samples.cursor;
    ::nfs::math::Calculation stamp;
    asm volatile("flds %1" : "=t"(stamp) : "m"(stampBits) : "memory");
    float* const timestamps = storage.timestamps;
    asm volatile("fstps %0" : "=m"(timestamps[writeCursor])
                 : "t"(stamp) : "st", "memory");

    int index = storage.oldest;
    const float* stamps = storage.timestamps;
    while (HasExpired(stampBits, stamps[index], storage.durationBits)) {
        index = storage.oldest;
        stamps = storage.timestamps;
        if (IsPositive(stamps[index])) {
            float* const expired = storage.samples.ring + index;
            asm volatile("flds %0\n\tfsubs %1\n\tfstps %0"
                         : "+m"(storage.samples.sum) : "m"(*expired) : "st", "memory");
            StoreBits(*expired, 0);
            float* const freshStamps = storage.timestamps;
            const int freshOldest = storage.oldest;
            StoreBits(freshStamps[freshOldest], 0);
            storage.samples.count = static_cast<unsigned char>(storage.samples.count - 1);
        }
        const unsigned oldestBits = __builtin_bit_cast(unsigned, storage.oldest);
        const int capacity = storage.samples.capacity;
        const int next = __builtin_bit_cast(int, oldestBits + 1u);
        storage.oldest = next;
        if (next >= capacity) storage.oldest = 0;
        index = storage.oldest;
        stamps = storage.timestamps;
    }
    const int count = storage.samples.count;
    const unsigned char previousCursor = storage.samples.cursor;
    const unsigned char capacity = storage.samples.capacity;
    const unsigned char next = static_cast<unsigned char>(previousCursor + 1);
    ::nfs::math::Calculation denominator;
    asm volatile("fildl %1" : "=t"(denominator) : "m"(count) : "memory");
    storage.samples.cursor = next;
    asm volatile("fdivrs %1\n\tfstps %0"
                 : "=m"(storage.samples.mean) : "m"(storage.samples.sum), "t"(denominator)
                 : "st", "memory");
    if (next >= capacity) storage.samples.cursor = 0;
}

#endif

// 0x0065C640: retain the scalar-delete flags and original reply.
__attribute__((force_align_arg_pointer)) void* NFS_THISCALL
AverageWindow::Delete(void* self, unsigned flags) {
    static_cast<AverageWindow*>(self)->Destroy();
    if ((flags & 1) != 0 && self != nullptr) {
        #if defined(__x86_64__)
        std::free(self);
#else
        memory::FastMemFree(memory::kFastMem, self, sizeof(AverageWindow), nullptr);
#endif
    }
    return self;
}

}  // namespace nfs::math

#if !defined(__x86_64__)
NFS_BIND_CODE(0x0065c640, nfs::math::AverageWindow::Delete);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x0065c640, nfs::math::AverageWindow::Delete);
#endif
