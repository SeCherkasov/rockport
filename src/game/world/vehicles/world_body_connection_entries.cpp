#include "game/world/vehicles/world_body_connection.h"
#include "game/memory/pools/fast_mem_object_lifetime.h"
#include "core/hook.h"

namespace nfs::world {
struct WorldBodyConnectionEntries {
    static void Update(WorldBodyConnection* body, const volatile float* step) {
        body->UpdateArgument(*step);
    }
    static void Fetch(const volatile unsigned* step) {
        WorldBodyConnection::FetchArgument(*step);
    }
};
void* NFS_THISCALL Construct_784fc0(void* self, void* seed) {
    return WorldBodyConnection::Initialize(self, seed);
}
void NFS_THISCALL Destroy_781eb0(void* self) {
    static_cast<WorldBodyConnection*>(self)->Destroy();
}
// The original caller's float cell remains live across Service and permutation.
__attribute__((naked)) void NFS_THISCALL WorldBodyConn_Update(void*, float) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\tret $4"
                 :: "i"(&WorldBodyConnectionEntries::Update));
}
__attribute__((naked)) void FetchData_770cb0(void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret"
                 :: "i"(&WorldBodyConnectionEntries::Fetch));
}
}  // namespace nfs::world
NFS_BIND_CODE(0x00784fc0, nfs::world::Construct_784fc0);
NFS_DIAGNOSTIC_CODE(0x00784fc0, nfs::world::Construct_784fc0);
NFS_BIND_CODE(0x00781eb0, nfs::world::Destroy_781eb0);
NFS_DIAGNOSTIC_CODE(0x00781eb0, nfs::world::Destroy_781eb0);
NFS_BIND_CODE(0x00768850, nfs::world::WorldBodyConn_Update);
NFS_DIAGNOSTIC_CODE(0x00768850, nfs::world::WorldBodyConn_Update);
NFS_BIND_CODE(0x00770cb0, nfs::world::FetchData_770cb0);
NFS_DIAGNOSTIC_CODE(0x00770cb0, nfs::world::FetchData_770cb0);
NFS_BIND_CODE(0x00783220, nfs::memory::FastMemObjectLifetime<nfs::world::WorldBodyConnection>::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x00783220, nfs::memory::FastMemObjectLifetime<nfs::world::WorldBodyConnection>::DeleteEntry);
