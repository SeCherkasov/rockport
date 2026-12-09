#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::world {

// Fixed-capacity streaming pool: native 72D670/72D8C0, allocation 0x2750.
// The two rings index 0xC0 embedded 0x34-byte descriptors; the backing memory
// supplied to Initialize remains borrowed.
struct __attribute__((may_alias)) TSMemoryPoolArguments {
    void* memory;
    unsigned size;
    const char* name;
    unsigned index;
};
static_assert(sizeof(TSMemoryPoolArguments) == 0x10);
struct TSMemoryPool {
    TSMemoryPool* Initialize(volatile TSMemoryPoolArguments& incoming);
    void Destroy();

    unsigned index;
    const char* name;
    unsigned totalBytes;
    unsigned char field_c;
    unsigned char field_d;
    unsigned char pad_e[0x2];
    int field_10;
    int field_14;
    int field_18;
    unsigned char field_1c;
    unsigned char pad_1d[3];
    void* field_20;
    void* field_24;
    void* field_28;
    void* field_2c;
    alignas(4) unsigned char entryStorage[0x2700];
    alignas(4) unsigned char overrideStorage[0x20];
};
static_assert(sizeof(TSMemoryPool) == 0x2750);
static_assert(offsetof(TSMemoryPool, entryStorage) == 0x30);
static_assert(offsetof(TSMemoryPool, overrideStorage) == 0x2730);
static_assert(offsetof(TSMemoryPool, field_c) == 0xc);
static_assert(offsetof(TSMemoryPool, field_d) == 0xd);
static_assert(offsetof(TSMemoryPool, field_10) == 0x10);
static_assert(offsetof(TSMemoryPool, field_14) == 0x14);
static_assert(offsetof(TSMemoryPool, field_18) == 0x18);
static_assert(offsetof(TSMemoryPool, field_1c) == 0x1c);
static_assert(offsetof(TSMemoryPool, field_24) == 0x24);

TSMemoryPool* NFS_THISCALL InitializeStreamingMemoryPool(
    TSMemoryPool*, void*, unsigned, const char*, unsigned);
void NFS_THISCALL DestroyStreamingMemoryPool(TSMemoryPool*);

}  // namespace nfs::world
