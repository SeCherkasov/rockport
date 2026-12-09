#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::array::pairs {

// Elements are transported as two ordered words; their meaning is policy-owned.
struct __attribute__((may_alias)) PairVec {
    void** vtable;
    unsigned* data;
    unsigned capacity;
    int count;

    using AllocateFn = unsigned* NFS_THISCALL(PairVec*, unsigned, unsigned);
    using DeallocateFn = void NFS_THISCALL(PairVec*, unsigned*, unsigned);
    using GrowToFn = unsigned NFS_THISCALL(PairVec*, unsigned);
    using CapacityNoticeFn = void NFS_THISCALL(PairVec*, unsigned);

    void Reserve(unsigned wanted);
    void Append(unsigned first, unsigned second);
    void AddUnique(unsigned first, unsigned second);
};
static_assert(sizeof(PairVec) == 0x10);
static_assert(offsetof(PairVec, vtable) == 0x00);
static_assert(offsetof(PairVec, data) == 0x04);
static_assert(offsetof(PairVec, capacity) == 0x08);
static_assert(offsetof(PairVec, count) == 0x0c);

void NFS_THISCALL PairReserve(PairVec* self, unsigned capacity);
}  // namespace nfs::array::pairs
