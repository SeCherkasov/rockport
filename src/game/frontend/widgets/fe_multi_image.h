#pragma once

#include "game/frontend/widgets/fe_image.h"

namespace nfs::frontend {

struct __attribute__((may_alias)) FEMultiImage {
    FEImage image;
    unsigned field_60;
    unsigned field_64;
    unsigned field_68;
    unsigned field_6c;
    unsigned field_70;
    unsigned field_74;

    __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
    FEMultiImage* Initialize();
    // The native clone copies only the base and field_5c, leaving 60..74 alone.
    __attribute__((force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
    void CopyInitialize(const FEMultiImage* source, unsigned fieldwise);
    __attribute__((force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
    FEMultiImage* Clone(unsigned fieldwise);
    __attribute__((force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
    void Destroy();
    __attribute__((force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
    FEMultiImage* Delete(unsigned flags);

    static FEMultiImage* NFS_THISCALL InitializeStorage(FEMultiImage* image)
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")));
    static void NFS_THISCALL DestroyStorage(FEMultiImage* image)
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")));
    static FEMultiImage* NFS_THISCALL DeleteStorage(FEMultiImage* image, unsigned flags)
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")));
    static FEMultiImage* NFS_THISCALL CloneStorage(FEMultiImage* image, unsigned fieldwise)
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")));

private:
    FEMultiImage* CloneBorrowed(const volatile unsigned* fieldwise)
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")));
    FEMultiImage* DeleteBorrowed(const volatile unsigned char* flags)
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")));
};
static_assert(sizeof(FEMultiImage) == 0x78);
static_assert(offsetof(FEMultiImage, image) == 0);
static_assert(offsetof(FEMultiImage, field_60) == 0x60);
static_assert(offsetof(FEMultiImage, field_64) == 0x64);
static_assert(offsetof(FEMultiImage, field_68) == 0x68);
static_assert(offsetof(FEMultiImage, field_6c) == 0x6c);
static_assert(offsetof(FEMultiImage, field_70) == 0x70);
static_assert(offsetof(FEMultiImage, field_74) == 0x74);

}  // namespace nfs::frontend
