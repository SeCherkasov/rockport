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
#include "core/original_data/shared/easter_eggs_and_average_dispatch.h"
#endif
#if !defined(__x86_64__)
#include "core/original_data/shared/camera_support_tables.h"
#endif
#include "game/math/sampling/average.h"

#include "core/fill.h"
#if !defined(__x86_64__)
#include "core/hook.h"
#endif
#include "core/original.h"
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
    static constexpr auto slots = &Average::Delete;
    return reinterpret_cast<std::uintptr_t>(&slots);
#else
 return NFS_AT(averageBaseDispatch);
#endif
}
#if !defined(__x86_64__)
const char* RingTag() { return reinterpret_cast<const char*>(NFS_AT(rdata_008A8AB4)); }
#endif

void FillSamples(Average* average, unsigned valueBits) {
    auto& storage = *static_cast<volatile Average*>(average);
    if (storage.capacity != 0) {
        int index = 0;
        do {
            float* const ring = storage.ring;
            // FLD/FSTP quiet a signaling value; a raw word fill does not.
#if defined(__x86_64__)
            ring[index] = QuietSample(valueBits);
#else
            asm volatile("flds %1\n\tfstps %0"
                         : "=m"(ring[index]) : "m"(valueBits) : "st", "memory");
#endif
            const int capacity = storage.capacity;
            ++index;
            if (index >= capacity) break;
        } while (true);
    }
}

}  // namespace

struct Average::Lifetime {
    Average* average;
    unsigned capacityWord;
    volatile int stage;
};

Average* Average::InitializeEmpty() {
    auto& storage = *static_cast<volatile Average*>(this);
    storage.kind = 4;
    storage.capacity = 0;
    storage.count = 0;
    storage.cursor = 0;
    storage.vtable = Vtable();
    StoreBits(storage.sum, 0);
    StoreBits(storage.mean, 0);
    storage.ring = nullptr;
    return this;
}

void Average::RestoreBase(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    if (lifetime.stage == 0) {
        lifetime.stage = -1;
        static_cast<volatile Average*>(lifetime.average)->vtable =
#if defined(__x86_64__)
            Vtable();
#else
            NFS_AT(sampleStorageBaseDispatch);
#endif
    }
}

void Average::ConstructStorage(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    Average* const average = lifetime.average;
    auto& storage = *static_cast<volatile Average*>(average);
    const unsigned capacityWord = lifetime.capacityWord;
    storage.kind = 4;
    storage.capacity = static_cast<unsigned char>(capacityWord);
    storage.count = 0;
    storage.cursor = 0;
    lifetime.stage = 0;
    storage.vtable = Vtable();
    StoreBits(storage.sum, 0);
    StoreBits(storage.mean, 0);
    storage.ring = nullptr;
    average->Resize(capacityWord);
    lifetime.stage = -1;
}

Average* Average::Initialize(unsigned capacityWord) {
    Lifetime lifetime{this, capacityWord, -1};
    RunCleanup(ConstructStorage, RestoreBase, &lifetime);
    return this;
}

void Average::Resize(const unsigned& capacityWord) {
    auto& storage = *static_cast<volatile Average*>(this);
    float* const previous = storage.ring;
    if (previous != nullptr && previous != inlineSamples) {
        #if defined(__x86_64__)
        std::free(previous);
#else
        memory::PoolFree(previous, static_cast<unsigned>(storage.capacity) * 4u, RingTag());
#endif
        storage.ring = nullptr;
    }
    const unsigned next = *static_cast<const volatile unsigned*>(&capacityWord);
    storage.capacity = static_cast<unsigned char>(next);
    storage.ring = inlineSamples;
    if (__builtin_bit_cast(int, next) > 5) {
        // Allocation uses BL, whereas the following REP fill uses full EBX.
        #if defined(__x86_64__)
        storage.ring = static_cast<float*>(std::malloc(static_cast<unsigned>(static_cast<unsigned char>(next)) * 4u));
#else
        storage.ring = static_cast<float*>(memory::PoolAlloc(
            static_cast<unsigned>(static_cast<unsigned char>(next)) * 4u, RingTag()));
#endif
    }
    FillWords(storage.ring, 0, next);
}

void Average::ReleaseStorage(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    Average* const average = lifetime.average;
    auto& storage = *static_cast<volatile Average*>(average);
    storage.vtable = Vtable();
    float* const ring = storage.ring;
    lifetime.stage = 0;
    if (ring != average->inlineSamples && ring != nullptr) {
        #if defined(__x86_64__)
        std::free(ring);
#else
        memory::PoolFree(ring, static_cast<unsigned>(storage.capacity) * 4u, RingTag());
#endif
    }
}

void Average::Destroy() {
    Lifetime lifetime{this, 0, -1};
    // The base header is restored after both successful and exceptional Free.
    RunCleanup(ReleaseStorage, RestoreBase, &lifetime);
}

#if defined(__x86_64__)
void Average::Recalculate() {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#endif

    auto& storage = *static_cast<volatile Average*>(this);
    storage.sum = static_cast<float>(static_cast<NFS_CURVE_REAL>(storage.sum) * ::nfs::math::CurveOperands::Zero());
    for (int i = 0; i < storage.capacity; ++i)
        storage.sum = static_cast<float>(static_cast<NFS_CURVE_REAL>(storage.ring[i]) + storage.sum);
    const int count = storage.count;
    const int divisor = count < 1 ? 1 : count;
    storage.mean = static_cast<float>((static_cast<NFS_CURVE_REAL>(::nfs::math::CurveOperands::One()) / divisor) * storage.sum);

#if defined(__x86_64__)
    });
#endif
}
void Average::Record(unsigned valueBits) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#endif

    auto& storage = *static_cast<volatile Average*>(this);
    const unsigned char count = storage.count;
    if (count < storage.capacity) storage.count = static_cast<unsigned char>(count + 1);
    const NFS_CURVE_REAL total = static_cast<NFS_CURVE_REAL>(__builtin_bit_cast(float, valueBits)) + storage.sum;
    float* const cell = storage.ring + storage.cursor;
    // Publish the rounded sum before the possibly aliasing eviction load.
    storage.sum = static_cast<float>(total);
    storage.sum = static_cast<float>(total - *cell);
    StoreBits(*cell, valueBits);
    const int divisor = storage.count;
    const unsigned char capacity = storage.capacity;
    const unsigned char next = static_cast<unsigned char>(storage.cursor + 1);
    storage.cursor = next;
    storage.mean = static_cast<float>(static_cast<NFS_CURVE_REAL>(storage.sum) / divisor);
    if (next >= capacity) storage.cursor = 0;

#if defined(__x86_64__)
    });
#endif
}
void Average::Reset(unsigned valueBits) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#endif

    FillSamples(this, valueBits);
    auto& storage = *static_cast<volatile Average*>(this);
    const int capacity = storage.capacity;
    storage.count = 0;
    storage.sum = static_cast<float>(static_cast<NFS_CURVE_REAL>(capacity) * __builtin_bit_cast(float, valueBits));

#if defined(__x86_64__)
    });
#endif
}
void Average::Flush(unsigned valueBits) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#endif

    FillSamples(this, valueBits);
    auto& storage = *static_cast<volatile Average*>(this);
    const int capacity = storage.capacity;
    storage.count = static_cast<unsigned char>(capacity);
    StoreBits(storage.mean, valueBits);
    storage.sum = static_cast<float>(static_cast<NFS_CURVE_REAL>(capacity) * __builtin_bit_cast(float, valueBits));

#if defined(__x86_64__)
    });
#endif
}
Calculation Average::LastRecordedValue() const {
    const auto& storage = *static_cast<const volatile Average*>(this);
    if (storage.count == 0) return ::nfs::math::CurveOperands::Zero();
    int index = static_cast<int>(storage.cursor) - 1;
    if (index < 0) index = static_cast<int>(storage.capacity) - 1;
    return storage.ring[index];
}
#else
void Average::Recalculate() {
    auto& storage = *static_cast<volatile Average*>(this);
    const auto& zero = *reinterpret_cast<const float*>(NFS_AT(sharedFloatZero));
    asm volatile("flds %0\n\tfmuls %1\n\tfstps %0"
                 : "+m"(storage.sum) : "m"(zero) : "st", "memory");
    if (storage.capacity != 0) {
        const float* value = storage.ring;
        int index = 0;
        do {
            asm volatile("flds %1\n\tfadds %0\n\tfstps %0"
                         : "+m"(storage.sum) : "m"(*value) : "st", "memory");
            ++value;
            ++index;
        } while (index < static_cast<int>(storage.capacity));
    }
    const int count = storage.count;
    const int divisor = count < 1 ? 1 : count;
    const auto& one = *reinterpret_cast<const float*>(NFS_AT(sharedUnitAndBaseInterface));
    asm volatile("fildl %1\n\tfdivrs %2\n\tfmuls %3\n\tfstps %0"
                 : "=m"(storage.mean)
                 : "m"(divisor), "m"(one), "m"(storage.sum) : "st", "memory");
}

void Average::Record(unsigned valueBits) {
    auto& storage = *static_cast<volatile Average*>(this);
    const unsigned char count = storage.count;
    if (count < storage.capacity) storage.count = static_cast<unsigned char>(count + 1);
    ::nfs::math::Calculation sample;
    asm volatile("flds %1" : "=t"(sample) : "m"(valueBits) : "memory");
    const unsigned slot = storage.cursor;
    ::nfs::math::Calculation total;
    asm volatile("fadds %2" : "=t"(total) : "0"(sample), "m"(storage.sum) : "memory");
    float* const cell = storage.ring + slot;
    // The intermediate rounded sum is observable when the evicted cell aliases it.
    asm volatile("fsts %0\n\tfsubs %1\n\tfstps %0"
                 : "+m"(storage.sum) : "m"(*cell), "t"(total) : "st", "memory");
    StoreBits(*cell, valueBits);
    const int divisor = storage.count;
    const unsigned char cursor = storage.cursor;
    const unsigned char capacity = storage.capacity;
    const unsigned char next = static_cast<unsigned char>(cursor + 1);
    ::nfs::math::Calculation denominator;
    asm volatile("fildl %1" : "=t"(denominator) : "m"(divisor) : "memory");
    storage.cursor = next;
    asm volatile("fdivrs %1\n\tfstps %0"
                 : "=m"(storage.mean) : "m"(storage.sum), "t"(denominator) : "st", "memory");
    if (next >= capacity) storage.cursor = 0;
}

void Average::Reset(unsigned valueBits) {
    FillSamples(this, valueBits);
    auto& storage = *static_cast<volatile Average*>(this);
    const int capacity = storage.capacity;
    storage.count = 0;
    asm volatile("fildl %1\n\tfmuls %2\n\tfstps %0"
                 : "=m"(storage.sum) : "m"(capacity), "m"(valueBits) : "st", "memory");
}

void Average::Flush(unsigned valueBits) {
    FillSamples(this, valueBits);
    auto& storage = *static_cast<volatile Average*>(this);
    const int capacity = storage.capacity;
    storage.count = static_cast<unsigned char>(capacity);
    ::nfs::math::Calculation count;
    asm volatile("fildl %1" : "=t"(count) : "m"(capacity) : "memory");
    // Publish the original word, independently of the FLD used for the sum.
    StoreBits(storage.mean, valueBits);
    asm volatile("fmuls %1\n\tfstps %0"
                 : "=m"(storage.sum) : "m"(valueBits), "t"(count) : "st", "memory");
}

::nfs::math::Calculation Average::LastRecordedValue() const {
    const auto& storage = *static_cast<const volatile Average*>(this);
    ::nfs::math::Calculation answer;
    if (storage.count == 0) {
        const auto& zero = *reinterpret_cast<const float*>(NFS_AT(sharedFloatZero));
        asm volatile("flds %1" : "=t"(answer) : "m"(zero) : "memory");
    } else {
        int index = static_cast<int>(storage.cursor) - 1;
        if (index < 0) index = static_cast<int>(storage.capacity) - 1;
        const float* const ring = storage.ring;
        asm volatile("flds %1" : "=t"(answer) : "m"(ring[index]) : "memory");
    }
    return answer;
}

#endif

// 0x0065C510: retain the scalar-delete flags and original reply.
__attribute__((force_align_arg_pointer)) void* NFS_THISCALL
Average::Delete(void* self, unsigned flags) {
    static_cast<Average*>(self)->Destroy();
    if ((flags & 1) != 0 && self != nullptr) {
        #if defined(__x86_64__)
        std::free(self);
#else
        memory::FastMemFree(memory::kFastMem, self, sizeof(Average), nullptr);
#endif
    }
    return self;
}

}  // namespace nfs::math

#if !defined(__x86_64__)
NFS_BIND_CODE(0x0065c510, nfs::math::Average::Delete);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x0065c510, nfs::math::Average::Delete);
#endif
