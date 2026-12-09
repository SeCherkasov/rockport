#include "game/memory/scalar_deleting_entry.h"
#include "core/hook.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/widgets/fe_image.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {
namespace {
using Free = void(void*);

struct CloneAllocation {
    FEImage* source;
    const volatile unsigned* fieldwise;
    FEImage* block = nullptr;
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
    auto* const image = static_cast<FEImage*>(
        ::nfs::memory::runtime::Allocate(sizeof(FEImage)));
    allocation.block = image;
    allocation.armed = true;
    if (image != nullptr) {
        image->CopyInitialize(allocation.source, *allocation.fieldwise);
    }
    allocation.armed = false;
}
}  // namespace

void FEImage::Initialize() {
    object.Initialize();
    auto* const fields = static_cast<volatile FEImage*>(this);
    fields->object.table = NFS_AT(rdata_008A2DEC, 0x48);
    fields->object.kind = 1;
    fields->field_5c = 0;
}

void FEImage::CopyInitialize(const FEImage* source, unsigned fieldwise) {
    object.CopyInitialize(source, fieldwise);
    auto* const fields = static_cast<volatile FEImage*>(this);
    fields->object.table = NFS_AT(rdata_008A2DEC, 0x48);
    fields->field_5c = static_cast<const volatile FEImage*>(source)->field_5c;
}

FEImage* FEImage::Clone(unsigned fieldwise) {
    return CloneBorrowed(&fieldwise);
}

FEImage* FEImage::CloneBorrowed(const volatile unsigned* fieldwise) {
    CloneAllocation allocation{this, fieldwise};
    platform::RunWithRuntimeCleanup(CloneImage, ReleaseFailedClone, &allocation);
    return allocation.block;
}

void FEImage::Destroy() {
    static_cast<volatile FEImage*>(this)->object.table =
        NFS_AT(rdata_008A2DEC, 0x48);
    object.Destroy();
}

FEImage* FEImage::Delete(unsigned flags) {
    return DeleteBorrowed(reinterpret_cast<const volatile unsigned char*>(&flags));
}

FEImage* FEImage::DeleteBorrowed(const volatile unsigned char* flags) {
    Destroy();
    if ((*flags & 1u) != 0) {
        CodeAt<Free>(0x00652b00u)(this);
    }
    return this;
}

FEImage* NFS_THISCALL FEImage::InitializeStorage(FEImage* object) {
    object->Initialize();
    return object;
}

void NFS_THISCALL FEImage::DestroyStorage(FEImage* object) {
    object->Destroy();
}

FEImage* NFS_THISCALL FEImage::DeleteStorage(FEImage* object, unsigned flags) {
    return object->DeleteBorrowed(reinterpret_cast<const volatile unsigned char*>(&flags));
}

FEImage* NFS_THISCALL FEImage::CloneStorage(FEImage* object, unsigned fieldwise) {
    return object->CloneBorrowed(&fieldwise);
}


namespace {

__attribute__((naked, noipa, no_icf))
void NFS_THISCALL DestroyPublishedImage(FEImage*) {
    asm volatile("movl %[table], (%%ecx)\n\tjmp %P[base]"
        : : [table] "i"(NFS_AT(rdata_008A2DEC, 0x48)),
            [base] "i"(&FEObject::DestroyStorage) : "memory");
}

__attribute__((naked, noipa, no_icf))
FEImage* NFS_THISCALL DeletePublishedImage(FEImage*, unsigned) {
    NFS_DELETE_AFTER_OWNED_DESTRUCTION(&DestroyPublishedImage, &memory::runtime::Release);
}

__attribute__((naked, noipa, no_icf))
void NFS_THISCALL DestroyAlternatePublishedImage(FEImage*) {
    asm volatile("movl %[table], (%%ecx)\n\tjmp %P[base]"
        : : [table] "i"(NFS_AT(rdata_008A2DEC, 0x48)),
            [base] "i"(&FEObject::DestroyStorage) : "memory");
}

__attribute__((naked, noipa, no_icf))
FEImage* NFS_THISCALL DeleteAlternatePublishedImage(FEImage*, unsigned) {
    NFS_DELETE_AFTER_OWNED_DESTRUCTION(&DestroyAlternatePublishedImage, &memory::runtime::Release);
}

}  // namespace
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005be510, nfs::frontend::FEImage::InitializeStorage);
NFS_DIAGNOSTIC_CODE(0x005be510, nfs::frontend::FEImage::InitializeStorage);
NFS_BIND_CODE(0x005be530, nfs::frontend::FEImage::DestroyStorage);
NFS_DIAGNOSTIC_CODE(0x005be530, nfs::frontend::FEImage::DestroyStorage);
NFS_BIND_CODE(0x005be540, nfs::frontend::FEImage::DeleteStorage);
NFS_DIAGNOSTIC_CODE(0x005be540, nfs::frontend::FEImage::DeleteStorage);
NFS_BIND_CODE(0x005c44b0, nfs::frontend::FEImage::CloneStorage);
NFS_DIAGNOSTIC_CODE(0x005c44b0, nfs::frontend::FEImage::CloneStorage);

NFS_BIND_CODE(0x005bec00, nfs::frontend::DestroyPublishedImage);
NFS_DIAGNOSTIC_CODE(0x005bec00, nfs::frontend::DestroyPublishedImage);
NFS_BIND_CODE(0x005bebe0, nfs::frontend::DeletePublishedImage);
NFS_DIAGNOSTIC_CODE(0x005bebe0, nfs::frontend::DeletePublishedImage);
NFS_BIND_CODE(0x005bee60, nfs::frontend::DestroyAlternatePublishedImage);
NFS_DIAGNOSTIC_CODE(0x005bee60, nfs::frontend::DestroyAlternatePublishedImage);
NFS_BIND_CODE(0x005bee40, nfs::frontend::DeleteAlternatePublishedImage);
NFS_DIAGNOSTIC_CODE(0x005bee40, nfs::frontend::DeleteAlternatePublishedImage);
