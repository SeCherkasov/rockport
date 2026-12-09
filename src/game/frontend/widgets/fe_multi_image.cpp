#include "game/frontend/widgets/fe_multi_image.h"
#include "game/memory/runtime_memory.h"
#include "core/original.h"
#include "core/hook.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {
namespace {
using Free = void(void*);

struct CloneAllocation {
    FEMultiImage* source;
    const volatile unsigned* fieldwise;
    FEMultiImage* block = nullptr;
    volatile bool armed = false;
};

void ReleaseFailedClone(void* payload) {
    auto& allocation = *static_cast<CloneAllocation*>(payload);
    if (allocation.armed) {
        allocation.armed = false;
        CodeAt<Free>(0x00652b00u)(allocation.block);
    }
}

void CloneImage(void* payload) {
    auto& allocation = *static_cast<CloneAllocation*>(payload);
    FEMultiImage* const source = allocation.source;
    auto* const image = static_cast<FEMultiImage*>(
        ::nfs::memory::runtime::Allocate(sizeof(FEMultiImage)));
    allocation.block = image;
    allocation.armed = true;
    if (image != nullptr) {
        image->CopyInitialize(source, *allocation.fieldwise);
    }
    allocation.armed = false;
}
}  // namespace

FEMultiImage* FEMultiImage::Initialize() {
    image.object.Initialize();
    auto* const fields = static_cast<volatile FEMultiImage*>(this);
    fields->image.field_5c = 0;
    fields->image.object.table = NFS_AT(rdata_008A2DEC, 0x50);
    fields->image.object.kind = 12;
    fields->field_60 = 0;
    fields->field_64 = 0;
    fields->field_68 = 0;
    fields->field_6c = 1;
    fields->field_70 = 1;
    fields->field_74 = 1;
    return this;
}

void FEMultiImage::CopyInitialize(const FEMultiImage* source,
                                  unsigned fieldwise) {
    image.CopyInitialize(&source->image, fieldwise);
    auto* const fields = static_cast<volatile FEMultiImage*>(this);
    fields->image.object.table = NFS_AT(rdata_008A2DEC, 0x50);
}

FEMultiImage* FEMultiImage::Clone(unsigned fieldwise) {
    return CloneBorrowed(&fieldwise);
}

FEMultiImage* FEMultiImage::CloneBorrowed(const volatile unsigned* fieldwise) {
    CloneAllocation allocation{this, fieldwise};
    platform::RunWithRuntimeCleanup(CloneImage, ReleaseFailedClone, &allocation);
    return allocation.block;
}

void FEMultiImage::Destroy() {
    image.Destroy();
}

FEMultiImage* FEMultiImage::Delete(unsigned flags) {
    return DeleteBorrowed(reinterpret_cast<const volatile unsigned char*>(&flags));
}

FEMultiImage* FEMultiImage::DeleteBorrowed(const volatile unsigned char* flags) {
    Destroy();
    if ((*flags & 1u) != 0) {
        CodeAt<Free>(0x00652b00u)(this);
    }
    return this;
}

FEMultiImage* NFS_THISCALL FEMultiImage::InitializeStorage(FEMultiImage* image) {
    return image->Initialize();
}

void NFS_THISCALL FEMultiImage::DestroyStorage(FEMultiImage* image) {
    image->Destroy();
}

FEMultiImage* NFS_THISCALL FEMultiImage::DeleteStorage(
    FEMultiImage* image, unsigned flags) {
    return image->DeleteBorrowed(
        reinterpret_cast<const volatile unsigned char*>(&flags));
}

FEMultiImage* NFS_THISCALL FEMultiImage::CloneStorage(
    FEMultiImage* image, unsigned fieldwise) {
    return image->CloneBorrowed(&fieldwise);
}
}  // namespace nfs::frontend

#define BIND_MULTI_IMAGE(Address, Operation) \
    NFS_BIND_CODE(Address, nfs::frontend::FEMultiImage::Operation); \
    NFS_DIAGNOSTIC_CODE(Address, nfs::frontend::FEMultiImage::Operation)
BIND_MULTI_IMAGE(0x005be560, InitializeStorage);
BIND_MULTI_IMAGE(0x005be5c0, DestroyStorage);
BIND_MULTI_IMAGE(0x005be5a0, DeleteStorage);
BIND_MULTI_IMAGE(0x005c4520, CloneStorage);
#undef BIND_MULTI_IMAGE
