#include "game/sim/connection.h"
#include "core/hook.h"
#include "game/memory/pools/fast_mem_object_lifetime.h"

namespace nfs::sim {

struct SimConnectionEntries {
    static SimConnection* Initialize(void* self, const void* const* source) {
        return SimConnection::InitializeArgument(self, *source);
    }
    static unsigned Service(SimConnection* self, const unsigned* word) {
        return self->ServiceArgument(*word);
    }
};

// Smackable, vehicle fragment, body and effect connections are always active.
// Their +8 slot uses the same integer result as the stateful render connection.
int NFS_THISCALL SimConnection::ActiveWithoutLoading(const SimConnection*) {
    return 1;
}

// Keep the physical argument cells until the operation reaches each load.
__attribute__((naked)) void* NFS_THISCALL Construct_6eeb40(void*, const void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\tret $4"
                 :: "i"(&SimConnectionEntries::Initialize));
}

void NFS_THISCALL Unregister_6eeb60(void* self) {
    static_cast<SimConnection*>(self)->Destroy();
}

__attribute__((naked)) unsigned NFS_THISCALL Sim_Connection_Service(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\tret $4"
                 :: "i"(&SimConnectionEntries::Service));
}

// These two original leaves retain caller ECX/EDX, and decrement also EAX.
__attribute__((naked)) void* NFS_THISCALL RegisterConnection_6eb8b0(void*) {
    asm volatile("push %%edx\n\tpush %%ecx\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tpop %%ecx\n\tpop %%edx\n\tret"
                 :: "i"(&SimConnection::RegisterInstance));
}

__attribute__((naked)) void UnregisterConnection_6eb8c0() {
    asm volatile("push %%eax\n\tpush %%ecx\n\tpush %%edx\n\tcall %P0\n\t"
                 "pop %%edx\n\tpop %%ecx\n\tpop %%eax\n\tret"
                 :: "i"(&SimConnection::UnregisterInstance));
}

}  // namespace nfs::sim


NFS_BIND_CODE(0x00742280, nfs::sim::SimConnection::ActiveWithoutLoading);
NFS_DIAGNOSTIC_CODE(0x00742280, nfs::sim::SimConnection::ActiveWithoutLoading);
NFS_BIND_CODE(0x007476d0, nfs::sim::SimConnection::ActiveWithoutLoading);
NFS_DIAGNOSTIC_CODE(0x007476d0, nfs::sim::SimConnection::ActiveWithoutLoading);
NFS_BIND_CODE(0x00781f30, nfs::sim::SimConnection::ActiveWithoutLoading);
NFS_DIAGNOSTIC_CODE(0x00781f30, nfs::sim::SimConnection::ActiveWithoutLoading);
NFS_BIND_CODE(0x00783330, nfs::sim::SimConnection::ActiveWithoutLoading);
NFS_DIAGNOSTIC_CODE(0x00783330, nfs::sim::SimConnection::ActiveWithoutLoading);

NFS_BIND_CODE(0x006eeb40, nfs::sim::Construct_6eeb40);
NFS_DIAGNOSTIC_CODE(0x006eeb40, nfs::sim::Construct_6eeb40);
NFS_BIND_CODE(0x006eeb60, nfs::sim::Unregister_6eeb60);
NFS_DIAGNOSTIC_CODE(0x006eeb60, nfs::sim::Unregister_6eeb60);
NFS_BIND_CODE(0x006e9e40, nfs::sim::Sim_Connection_Service);
NFS_DIAGNOSTIC_CODE(0x006e9e40, nfs::sim::Sim_Connection_Service);
NFS_BIND_CODE(0x006f2510, nfs::memory::FastMemObjectLifetime<nfs::sim::SimConnection>::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x006f2510, nfs::memory::FastMemObjectLifetime<nfs::sim::SimConnection>::DeleteEntry);
NFS_BIND_CODE(0x006eb8b0, nfs::sim::RegisterConnection_6eb8b0);
NFS_DIAGNOSTIC_CODE(0x006eb8b0, nfs::sim::RegisterConnection_6eb8b0);
NFS_BIND_CODE(0x006eb8c0, nfs::sim::UnregisterConnection_6eb8c0);
NFS_DIAGNOSTIC_CODE(0x006eb8c0, nfs::sim::UnregisterConnection_6eb8c0);
