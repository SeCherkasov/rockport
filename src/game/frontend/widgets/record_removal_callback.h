#pragma once
#include "core/original.h"

namespace nfs::frontend {
struct FEObject;

// Borrowed callback prefix observed at 0x005162C0. Neither this access view
// nor its two operations establishes an allocation extent or a lifecycle.
struct __attribute__((may_alias)) FERecordRemovalCallback {
    unsigned char unk_00[4];
    void* context;
    void* receiver;

    // Native result is AL-only and always true. Upper EAX bits carry no
    // contract; the accepted removal operation itself has a void result.
    static bool NFS_THISCALL __attribute__((naked, noipa))
        RemoveLocal(FERecordRemovalCallback* self, FEObject* record);
    static bool NFS_THISCALL __attribute__((naked, noipa))
        RemoveGlobal(FERecordRemovalCallback* self, FEObject* record);

private:
    static bool __attribute__((noipa, force_align_arg_pointer))
        RemoveLocalFromValues(void* receiver, FEObject* record, void* context);
    static bool __attribute__((noipa, force_align_arg_pointer))
        RemoveGlobalFromValues(FERecordRemovalCallback* self, FEObject* record);
};
static_assert(__builtin_offsetof(FERecordRemovalCallback, context) == 4);
static_assert(__builtin_offsetof(FERecordRemovalCallback, receiver) == 8);

}  // namespace nfs::frontend
