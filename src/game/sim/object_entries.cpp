#include "game/sim/object.h"
#include "core/hook.h"
#include "core/preserve.h"

namespace nfs::sim {
struct SimObjectEntries {
    static void* Destroy(SimObject* object) { return object->DestroyResult(); }
    static void* AddTask(SimObject* object, const unsigned* key,
                         const unsigned* level, const unsigned* rate,
                         const unsigned* flags) {
        return object->AddTaskArguments(*key, *level, *rate, *flags);
    }
};
void* NFS_THISCALL Sim_Object_Object(void* self, unsigned kind) {
    return SimObject::Initialize(self, kind);
}
void* NFS_THISCALL Sim_Object_Destruct(void* self) {
    return SimObjectEntries::Destroy(static_cast<SimObject*>(self));
}
__attribute__((naked)) void* NFS_THISCALL Sim_Object_AddTask(
    void*, const unsigned*, float, float, unsigned) {
    asm volatile(
        "lea 16(%%esp),%%eax\n\tpush %%eax\n\t"
        "lea 16(%%esp),%%eax\n\tpush %%eax\n\t"
        "lea 16(%%esp),%%eax\n\tpush %%eax\n\t"
        "lea 16(%%esp),%%eax\n\tpush %%eax\n\t"
        "push %%ecx\n\tcall %P0\n\tlea 20(%%esp),%%esp\n\tret $16"
        :: "i"(&SimObjectEntries::AddTask));
}
namespace {
void NFS_THISCALL RemoveTask(void* self, const void* token) {
    static_cast<SimObject*>(self)->RemoveTask(token);
}
}
// The native leaf never changes incoming ECX.
NFS_KEEP_ECX_THISCALL_R(1, void, Sim_Object_RemoveTask,
                       (void* self, const void* token), RemoveTask)
void NFS_THISCALL Sim_Object_CloseService(void* self, void* service) {
    static_cast<SimObject*>(self)->CloseService(service);
}

// Default task/service table slots leave upper EAX untouched and pop two words.
__attribute__((naked, noipa)) bool NFS_THISCALL UnhandledObjectTask(SimObject*, void*, float) {
    asm volatile("xorb %%al, %%al\n\tret $8" ::: "eax", "cc");
}

__attribute__((naked, noipa)) bool NFS_THISCALL UnhandledObjectService(SimObject*, void*, void*) {
    asm volatile("xorb %%al, %%al\n\tret $8" ::: "eax", "cc");
}

template <unsigned Offset>
void* NFS_THISCALL DeleteSimObjectFromInterface(void* face, unsigned flags) {
    return SimObject::Delete(static_cast<char*>(face) - Offset, flags);
}
}  // namespace nfs::sim

NFS_BIND_CODE(0x006ee860, nfs::sim::Sim_Object_Object);
NFS_DIAGNOSTIC_CODE(0x006ee860, nfs::sim::Sim_Object_Object);
NFS_BIND_CODE(0x006ee930, nfs::sim::Sim_Object_Destruct);
NFS_DIAGNOSTIC_CODE(0x006ee930, nfs::sim::Sim_Object_Destruct);
NFS_BIND_CODE(0x006ee9b0, nfs::sim::Sim_Object_AddTask);
NFS_DIAGNOSTIC_CODE(0x006ee9b0, nfs::sim::Sim_Object_AddTask);
NFS_BIND_CODE(0x006e9c90, nfs::sim::Sim_Object_RemoveTask);
NFS_DIAGNOSTIC_CODE(0x006e9c90, nfs::sim::Sim_Object_RemoveTask);
NFS_BIND_CODE(0x006eea10, nfs::sim::Sim_Object_CloseService);
NFS_DIAGNOSTIC_CODE(0x006eea10, nfs::sim::Sim_Object_CloseService);

NFS_BIND_CODE(0x006ee920, nfs::sim::DeleteSimObjectFromInterface<0x08u>);
NFS_DIAGNOSTIC_CODE(0x006ee920, nfs::sim::DeleteSimObjectFromInterface<0x08u>);

NFS_BIND_CODE(0x004028e0, nfs::sim::UnhandledObjectTask);
NFS_DIAGNOSTIC_CODE(0x004028e0, nfs::sim::UnhandledObjectTask);

NFS_BIND_CODE(0x00406600, nfs::sim::UnhandledObjectService);
NFS_DIAGNOSTIC_CODE(0x00406600, nfs::sim::UnhandledObjectService);
