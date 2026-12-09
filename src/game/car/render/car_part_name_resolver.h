#pragma once
#include "core/original.h"
#include <cstddef>

namespace nfs::car {
struct CarPart;
using CarPartNameWord = unsigned __attribute__((may_alias));
struct __attribute__((may_alias)) CarPartNameDescriptor {
    volatile unsigned char hashNames;
    unsigned char unk_01;
    volatile unsigned short prefixTag;
    volatile CarPartNameWord firstRow[5];
};
struct __attribute__((may_alias)) CarDescriptorNameArguments {
    volatile CarPartNameWord seed;
    volatile CarPartNameWord row;
    volatile CarPartNameWord column;
};
struct __attribute__((may_alias)) CarPartNameArguments {
    volatile CarPartNameWord row;
    volatile CarPartNameWord column;
};
// Selects a part's naming descriptor and seed, then composes its model key.
class CarPartNameResolver {
public:
    static unsigned NFS_THISCALL ForPart(const CarPart*, unsigned row, unsigned column);
    static unsigned NFS_THISCALL FromDescriptor(CarPartNameDescriptor*, unsigned seed,
                                               unsigned row, unsigned column);
    static unsigned ResolvePart(const CarPart*, const volatile CarPartNameArguments&);
    static unsigned ResolveDescriptor(CarPartNameDescriptor*, volatile CarDescriptorNameArguments&);
};
static_assert(sizeof(CarPartNameDescriptor) == 24);
static_assert(offsetof(CarPartNameDescriptor, prefixTag) == 2);
static_assert(offsetof(CarPartNameDescriptor, firstRow) == 4);
static_assert(sizeof(CarDescriptorNameArguments) == 12);
static_assert(sizeof(CarPartNameArguments) == 8);
}  // namespace nfs::car
