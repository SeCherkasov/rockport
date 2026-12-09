#include "game/frontend/widgets/record_removal_callback.h"
#include "game/frontend/widgets/feobject.h"
#include "core/hook.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {

// Existing accepted void boundary, also called by CreditsRollScreen.
void NFS_THISCALL RemoveCachedRender_59aae0(void* self, void* object, void* with);

bool FERecordRemovalCallback::RemoveLocalFromValues(
    void* receiver, FEObject* record, void* context) {
    RemoveCachedRender_59aae0(receiver, record, context);
    return true;
}

bool FERecordRemovalCallback::RemoveGlobalFromValues(
    FERecordRemovalCallback* self, FEObject* record) {
    typedef unsigned Word __attribute__((may_alias));
    typedef void* Pointer __attribute__((may_alias));
    auto& flags = *reinterpret_cast<volatile Word*>(&record->flags);
    flags = flags | 0x00400000u;
    // The dirty write can alias the callback prefix or the global receiver.
    // Read both only afterwards, context first, as in the original body.
    void* const context = *reinterpret_cast<Pointer const volatile*>(
        reinterpret_cast<unsigned>(self) + 4u);
    void* const receiver = *reinterpret_cast<Pointer const volatile*>(
        NFS_AT(bss_0091CFA8));
    RemoveCachedRender_59aae0(receiver, record, context);
    return true;
}

// 0x005162C0: context, actual record word, then receiver, before the call.
// Copy values into a private packet without writing the original S4 cell.
bool NFS_THISCALL FERecordRemovalCallback::RemoveLocal(
    FERecordRemovalCallback*, FEObject*) {
    asm volatile("movl 4(%%ecx), %%edx\n\t"
                 "movl 4(%%esp), %%eax\n\t"
                 "movl 8(%%ecx), %%ecx\n\t"
                 "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "addl $12, %%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
                 "ret $4\n\t"
                 : : "i"(&FERecordRemovalCallback::RemoveLocalFromValues));
}

// 0x005162E0 holds the actual record before its dirty write. The C++ stage
// receives a private copy, so no spill can reuse the original argument home.
bool NFS_THISCALL FERecordRemovalCallback::RemoveGlobal(
    FERecordRemovalCallback*, FEObject*) {
    asm volatile("movl 4(%%esp), %%eax\n\t"
                 "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
                 "ret $4\n\t"
                 : : "i"(&FERecordRemovalCallback::RemoveGlobalFromValues));
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005162c0, nfs::frontend::FERecordRemovalCallback::RemoveLocal);
NFS_DIAGNOSTIC_CODE(0x005162c0, nfs::frontend::FERecordRemovalCallback::RemoveLocal);
NFS_BIND_CODE(0x005162e0, nfs::frontend::FERecordRemovalCallback::RemoveGlobal);
NFS_DIAGNOSTIC_CODE(0x005162e0, nfs::frontend::FERecordRemovalCallback::RemoveGlobal);
