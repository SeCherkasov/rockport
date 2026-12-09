#include "game/world/streaming/car_loader_resource_window.h"
#include "game/render/geometry/buffer_allocation.h"
#include "core/hook.h"

namespace nfs::world {
int NFS_THISCALL CarLoaderResourceWindow::AcceptTexture(
    CarLoaderResourceWindow* owner, CarLoadedResourceRecord* record) {
    render::BufferAllocation* const allocation = record->textureAllocation;
    if (allocation == nullptr) return 1;
    const unsigned start = owner->begin;
    if (start == 0) return 0;
    const unsigned size = owner->bytes;
    return allocation->IsWithin(start, size) ? 1 : 0;
}

bool CarLoaderResourceWindow::ContainsModel(
    const volatile CarResidentModel* model) const {
    const unsigned point = model->dataAddress;
    const unsigned start = begin;
    if (start == 0 || point < start) return false;
    // The original performs a wrapping DWORD add, not a widened range test.
    const unsigned end = start + bytes;
    return point < end;
}

int NFS_THISCALL CarLoaderResourceWindow::AcceptSolid(
    CarLoaderResourceWindow* owner, CarLoadedResourceRecord* record) {
    // Native keeps ESI/EDI across IsWithin; callback writes to the incoming
    // parameter or resource fields must not replace these held identities.
    auto* heldOwner = owner;
    auto* heldRecord = record;
    asm volatile("" : "+r"(heldOwner), "+r"(heldRecord) : : "memory");
    render::BufferAllocation* const allocation = heldRecord->solidAllocation;
    if (allocation != nullptr) {
        const unsigned start = heldOwner->begin;
        if (start != 0) {
            const unsigned size = heldOwner->bytes;
            if (allocation->IsWithin(start, size)) return 1;
        }
    }
    // Both the alternate model and the window are read after the callback.
    const volatile CarResidentModel* const model = heldRecord->model;
    if (model == nullptr) return 0;
    return heldOwner->ContainsModel(model) ? 1 : 0;
}

int CarLoaderResourceWindow::AppendTextureAddressesIncoming(
    const volatile CarAddressListArguments& incoming) {
    CarLoadedResourceRecord* const record = incoming.record;
    render::BufferAllocation* const allocation = record->textureAllocation;
    if (allocation == nullptr) return incoming.index;
    // Native reads index before output; keep the original cells borrowed.
    const int index = incoming.index;
    unsigned* const output = incoming.output;
    return allocation->AppendAddresses(output, index);
}
namespace {
int __attribute__((noipa, used)) AppendAddressArguments(
    const volatile CarAddressListArguments* incoming) {
    return CarLoaderResourceWindow::AppendTextureAddressesIncoming(*incoming);
}
}  // namespace
int __attribute__((naked)) NFS_STDCALL CarLoaderResourceWindow::AppendTextureAddresses(
    CarLoadedResourceRecord*, unsigned*, int) {
    asm volatile(
        "leal 4(%%esp), %%eax; pushl %%eax; .cfi_def_cfa_offset 8;"
        "call %P0; addl $4, %%esp; .cfi_def_cfa_offset 4; ret $12"
        : : "i"(&AppendAddressArguments) : "memory");
}
}  // namespace nfs::world
NFS_BIND_CODE(0x0073a470, nfs::world::CarLoaderResourceWindow::AcceptTexture);
NFS_DIAGNOSTIC_CODE(0x0073a470, nfs::world::CarLoaderResourceWindow::AcceptTexture);
NFS_BIND_CODE(0x0073a4a0, nfs::world::CarLoaderResourceWindow::AppendTextureAddresses);
NFS_DIAGNOSTIC_CODE(0x0073a4a0, nfs::world::CarLoaderResourceWindow::AppendTextureAddresses);
NFS_BIND_CODE(0x0073a4d0, nfs::world::CarLoaderResourceWindow::AcceptSolid);
NFS_DIAGNOSTIC_CODE(0x0073a4d0, nfs::world::CarLoaderResourceWindow::AcceptSolid);
