#include "game/nis/nisactivity.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::nis {
struct NISActivityLifecycleEntries {
    static NISActivity* Delete(NISActivity* object, const volatile unsigned* flags) {
        return object->DeleteArgument(*flags);
    }
};
NISActivity* NFS_THISCALL NISActivity_Initialize(void* storage) {
    return NISActivity::Initialize(storage);
}
void NFS_THISCALL NISActivity_Destroy(NISActivity* object) { object->Destroy(); }
void* NISActivity_Create() {
    auto* const object = NISActivity::Create();
    return object != nullptr ? reinterpret_cast<void*>(reinterpret_cast<unsigned>(object) + 0x2cu) : nullptr;
}
__attribute__((naked)) NISActivity* NFS_THISCALL NISActivity_Delete(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tadd $8,%%esp\n\tret $4"
                 :: "i"(&NISActivityLifecycleEntries::Delete));
}
#define NIS_DELETE_ADJUST(Name, Offset) \
__attribute__((naked)) void* NFS_THISCALL Name(void*, unsigned) { \
    asm volatile("sub $" #Offset ",%%ecx\n\tjmp %P0" :: "i"(&NISActivity_Delete)); \
}
NIS_DELETE_ADJUST(NISActivity_DeleteTask, 8)
NIS_DELETE_ADJUST(NISActivity_DeleteActivity, 0x2c)
NIS_DELETE_ADJUST(NISActivity_DeleteListener, 0x38)
NIS_DELETE_ADJUST(NISActivity_DeleteFirst, 0x48)
NIS_DELETE_ADJUST(NISActivity_DeleteSecond, 0x50)
NIS_DELETE_ADJUST(NISActivity_DeleteCache, 0x58)
#undef NIS_DELETE_ADJUST
}  // namespace nfs::nis

NFS_BIND_CODE(0x006fd3a0, nfs::nis::NISActivity_Initialize);
NFS_DIAGNOSTIC_CODE(0x006fd3a0, nfs::nis::NISActivity_Initialize);
NFS_BIND_CODE(0x006fce10, nfs::nis::NISActivity_Destroy);
NFS_DIAGNOSTIC_CODE(0x006fce10, nfs::nis::NISActivity_Destroy);
NFS_BIND_CODE(0x006fd5f0, nfs::nis::NISActivity_Delete);
NFS_DIAGNOSTIC_CODE(0x006fd5f0, nfs::nis::NISActivity_Delete);
NFS_BIND_CODE(0x006fd620, nfs::nis::NISActivity_Create);
NFS_DIAGNOSTIC_CODE(0x006fd620, nfs::nis::NISActivity_Create);
NFS_BIND_CODE(0x006fd210, nfs::nis::NISActivity_DeleteTask);
NFS_DIAGNOSTIC_CODE(0x006fd210, nfs::nis::NISActivity_DeleteTask);
NFS_BIND_CODE(0x006fd220, nfs::nis::NISActivity_DeleteActivity);
NFS_DIAGNOSTIC_CODE(0x006fd220, nfs::nis::NISActivity_DeleteActivity);
NFS_BIND_CODE(0x006fd230, nfs::nis::NISActivity_DeleteListener);
NFS_DIAGNOSTIC_CODE(0x006fd230, nfs::nis::NISActivity_DeleteListener);
NFS_BIND_CODE(0x006fd240, nfs::nis::NISActivity_DeleteFirst);
NFS_DIAGNOSTIC_CODE(0x006fd240, nfs::nis::NISActivity_DeleteFirst);
NFS_BIND_CODE(0x006fd250, nfs::nis::NISActivity_DeleteSecond);
NFS_DIAGNOSTIC_CODE(0x006fd250, nfs::nis::NISActivity_DeleteSecond);
NFS_BIND_CODE(0x006fd260, nfs::nis::NISActivity_DeleteCache);
NFS_DIAGNOSTIC_CODE(0x006fd260, nfs::nis::NISActivity_DeleteCache);
