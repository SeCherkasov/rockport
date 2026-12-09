#include "game/math/calculation.h"
#pragma once

#include <cstddef>
#include <cstdint>
#include "core/original.h"

namespace nfs::math {

// Fixed-capacity running samples. Small rings live in the object itself.
struct __attribute__((may_alias)) Average {
    std::uintptr_t vtable;
    unsigned char kind;
    unsigned char capacity;
    unsigned char count;
    unsigned char cursor;
    float sum;
    float mean;
    float* ring;
    float inlineSamples[5];

    Average* InitializeEmpty();
    Average* Initialize(unsigned capacityWord);
    void Resize(const unsigned& capacityWord);
    void Destroy();
    // Scalar delete: destroy first, optionally free storage, return original self.
    static void* NFS_THISCALL Delete(void* self, unsigned flags);
    void Recalculate();
    void Record(unsigned valueBits);
    void Reset(unsigned valueBits);
    void Flush(unsigned valueBits);
    ::nfs::math::Calculation LastRecordedValue() const;

private:
    struct Lifetime;
    static void ConstructStorage(void* payload);
    static void ReleaseStorage(void* payload);
    static void RestoreBase(void* payload);
};

#if !defined(__x86_64__)
static_assert(sizeof(Average) == 0x28);
static_assert(offsetof(Average, kind) == 0x04);
static_assert(offsetof(Average, capacity) == 0x05);
static_assert(offsetof(Average, count) == 0x06);
static_assert(offsetof(Average, cursor) == 0x07);
static_assert(offsetof(Average, sum) == 0x08);
static_assert(offsetof(Average, mean) == 0x0c);
static_assert(offsetof(Average, ring) == 0x10);
static_assert(offsetof(Average, inlineSamples) == 0x14);
#else
static_assert(sizeof(Average) == 0x38);
static_assert(offsetof(Average, kind) == 0x08);
static_assert(offsetof(Average, ring) == 0x18);
static_assert(offsetof(Average, inlineSamples) == 0x20);
#endif

}  // namespace nfs::math
