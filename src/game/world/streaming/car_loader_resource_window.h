#pragma once
#include "core/original.h"
#include <cstddef>

namespace nfs::render { struct BufferAllocation; }
namespace nfs::world {
using CarResourceWord = unsigned __attribute__((may_alias));
// The model word used by the residency fallback; no model ownership is implied.
struct __attribute__((may_alias)) CarResidentModel {
    unsigned char unk_00[0x3c];
    volatile CarResourceWord dataAddress;
};
struct __attribute__((may_alias)) CarLoadedResourceRecord {
    unsigned char unk_00[0x0c];
    render::BufferAllocation* volatile solidAllocation;
    const volatile CarResidentModel* volatile model;
    render::BufferAllocation* volatile textureAllocation;
};
struct __attribute__((may_alias)) CarAddressListArguments {
    CarLoadedResourceRecord* volatile record;
    unsigned* volatile output;
    volatile int index;
};
// Borrowed CarLoader span used by the loaded-resource acceptance protocol.
struct __attribute__((may_alias)) CarLoaderResourceWindow {
    unsigned char unk_00[0x60];
    volatile CarResourceWord begin;
    volatile CarResourceWord bytes;

    static int NFS_THISCALL AcceptTexture(CarLoaderResourceWindow*, CarLoadedResourceRecord*);
    static int NFS_THISCALL AcceptSolid(CarLoaderResourceWindow*, CarLoadedResourceRecord*);
    static int NFS_STDCALL AppendTextureAddresses(CarLoadedResourceRecord*, unsigned*, int);
    static int AppendTextureAddressesIncoming(const volatile CarAddressListArguments&);
private:
    bool ContainsModel(const volatile CarResidentModel*) const;
};
static_assert(offsetof(CarLoadedResourceRecord, solidAllocation) == 0x0c);
static_assert(offsetof(CarLoadedResourceRecord, model) == 0x10);
static_assert(offsetof(CarLoadedResourceRecord, textureAllocation) == 0x14);
static_assert(sizeof(CarLoadedResourceRecord) == 0x18);
static_assert(offsetof(CarResidentModel, dataAddress) == 0x3c);
static_assert(offsetof(CarLoaderResourceWindow, begin) == 0x60);
static_assert(offsetof(CarLoaderResourceWindow, bytes) == 0x64);
static_assert(sizeof(CarLoaderResourceWindow) == 0x68);
static_assert(sizeof(CarAddressListArguments) == 12);
}  // namespace nfs::world
