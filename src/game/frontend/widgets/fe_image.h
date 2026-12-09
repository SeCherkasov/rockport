#pragma once

#include "game/frontend/widgets/feobject.h"
#include "core/original.h"

namespace nfs::frontend {

struct __attribute__((may_alias)) FEImage {
    FEObject object;
    unsigned field_5c;

    void Initialize();
    void CopyInitialize(const FEImage* source, unsigned fieldwise);
    FEImage* Clone(unsigned fieldwise);
    void Destroy();
    FEImage* Delete(unsigned flags);
    static FEImage* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        InitializeStorage(FEImage* object);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        DestroyStorage(FEImage* object);
    static FEImage* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        DeleteStorage(FEImage* object, unsigned flags);
    static FEImage* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        CloneStorage(FEImage* object, unsigned fieldwise);

private:
    __attribute__((noipa)) FEImage* CloneBorrowed(const volatile unsigned* fieldwise);
    __attribute__((noipa)) FEImage* DeleteBorrowed(const volatile unsigned char* flags);
};
static_assert(sizeof(FEImage) == 0x60);
static_assert(offsetof(FEImage, object) == 0);
static_assert(offsetof(FEImage, field_5c) == 0x5c);

}  // namespace nfs::frontend
