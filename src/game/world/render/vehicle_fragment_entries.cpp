#include "game/world/render/vehicle_fragment_connection.h"
#include "game/memory/pools/fast_mem_object_lifetime.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/world/original_data/objects.h"

namespace nfs::world {
void NFS_THISCALL Update_75b130(void*, float);
namespace {
// Keep the unused physical argument as a DWORD all the way to RET4.
__attribute__((noinline)) void UpdateEncoded(VehicleFragmentConnection* owner,
                                           unsigned stepBits) {
    asm volatile("push %[word]\n\tcall %P[entry]"
                 : "+c"(owner)
                 : [word] "r"(stepBits), [entry] "i"(&Update_75b130)
                 : "eax", "edx", "memory", "cc");
}
void FetchArgument(const volatile unsigned& stepBits) {
    using Link = VehicleFragmentConnection::Link;
    const unsigned head = NFS_AT(bss_009B27E4);
    auto* link = *reinterpret_cast<Link* volatile*>(head);
    unsigned owner = link != nullptr ? reinterpret_cast<unsigned>(link) - 0x10u : 0u;
    const unsigned capturedStep = stepBits;
    const unsigned sentinel = head - 0x10u;
    while (owner != sentinel) {
        auto* const connection = reinterpret_cast<VehicleFragmentConnection*>(owner);
        UpdateEncoded(connection, capturedStep);
        link = static_cast<Link*>(connection->link.next);
        owner = link != nullptr ? reinterpret_cast<unsigned>(link) - 0x10u : 0u;
    }
}
}
void VehicleFragmentConnection::FetchData(unsigned stepBits) {
    FetchArgument(stepBits);
}
struct VehicleFragmentConnectionEntries {
    static void Fetch(const volatile unsigned& stepBits) { FetchArgument(stepBits); }
};
void* NFS_THISCALL Construct_7475c0(void* self, void* seed) {
    return VehicleFragmentConnection::Initialize(self, seed);
}
void NFS_THISCALL Destroy_756740(void* self) {
    static_cast<VehicleFragmentConnection*>(self)->Destroy();
}
void NFS_THISCALL Update_75b130(void* self, float) {
    static_cast<VehicleFragmentConnection*>(self)->Update();
}
void NFS_THISCALL VehicleFragmentConn_UpdateModel_75ae10(void* self) {
    static_cast<VehicleFragmentConnection*>(self)->UpdateModel();
}
}  // namespace nfs::world
namespace nfs::sweep19 {
__attribute__((naked)) void VehicleFragmentConn_FetchData(void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret"
                 :: "i"(&world::VehicleFragmentConnectionEntries::Fetch));
}
}  // namespace nfs::sweep19
NFS_BIND_CODE(0x007475c0, nfs::world::Construct_7475c0);
NFS_DIAGNOSTIC_CODE(0x007475c0, nfs::world::Construct_7475c0);
NFS_BIND_CODE(0x00756740, nfs::world::Destroy_756740);
NFS_DIAGNOSTIC_CODE(0x00756740, nfs::world::Destroy_756740);
NFS_BIND_CODE(0x007592b0, nfs::memory::FastMemObjectLifetime<nfs::world::VehicleFragmentConnection>::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x007592b0, nfs::memory::FastMemObjectLifetime<nfs::world::VehicleFragmentConnection>::DeleteEntry);
NFS_BIND_CODE(0x0075b1e0, nfs::sweep19::VehicleFragmentConn_FetchData);
NFS_DIAGNOSTIC_CODE(0x0075b1e0, nfs::sweep19::VehicleFragmentConn_FetchData);
NFS_BIND_CODE(0x0075b130, nfs::world::Update_75b130);
NFS_DIAGNOSTIC_CODE(0x0075b130, nfs::world::Update_75b130);
NFS_BIND_CODE(0x0075ae10, nfs::world::VehicleFragmentConn_UpdateModel_75ae10);
NFS_DIAGNOSTIC_CODE(0x0075ae10, nfs::world::VehicleFragmentConn_UpdateModel_75ae10);
