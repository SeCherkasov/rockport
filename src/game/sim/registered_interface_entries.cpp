#include "game/sim/registered_interface.h"
#include "core/hook.h"
#include "game/memory/release_transport.h"

namespace nfs::sim {
unsigned char NFS_THISCALL RegisteredInterface::FindBodyAliasNative(void* self, void** out) {
    return static_cast<RegisteredInterface*>(self)->FindAndPublish(Kind::Body, out);
}

void* NFS_THISCALL ConstructObjectInterface(void* self, void* registry) {
    return RegisteredInterface::InitializeObject(self, registry);
}
void* NFS_THISCALL ConstructTaskInterface(void* self, void* registry) {
    return RegisteredInterface::InitializeTasks(self, registry);
}
void* NFS_THISCALL ReleaseObjectInterface(void* self) {
    return static_cast<RegisteredInterface*>(self)->Release();
}
void* NFS_THISCALL ReleaseTaskInterface(void* self) {
    return static_cast<RegisteredInterface*>(self)->Release();
}
// All physical aliases share the borrowed-link release operation and its
// full raw old-end reply. Deleting callbacks keep the separate void adapter.
void* NFS_THISCALL ReleaseRegisteredInterface(void* self) {
    return static_cast<RegisteredInterface*>(self)->Release();
}

// The release can run a registry callback before the delete flag is read.
// Keep the incoming flag slot and return the original interface pointer.
template <unsigned Entry>
__attribute__((naked, noipa)) RegisteredInterface* NFS_THISCALL
DeleteRegisteredInterface(RegisteredInterface*, unsigned) {
    asm volatile(
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "mov %%ecx,%%esi\n\tcall %P[destroy]\n\t"
        "testb $1,8(%%esp)\n\tjz 1f\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[release]\n\t"
        "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "1: mov %%esi,%%eax\n\tpop %%esi\n\t"
        ".cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret $4"
        :: [destroy] "i"(&RegisteredInterface::ReleaseStorage),
           [release] "i"(&memory::runtime::ReleaseUnspecified)
        : "memory", "cc");
}
}  // namespace nfs::sim
NFS_BIND_CODE(0x006e8170, nfs::sim::ConstructObjectInterface);
NFS_DIAGNOSTIC_CODE(0x006e8170, nfs::sim::ConstructObjectInterface);
NFS_BIND_CODE(0x006e81e0, nfs::sim::ConstructTaskInterface);
NFS_DIAGNOSTIC_CODE(0x006e81e0, nfs::sim::ConstructTaskInterface);
NFS_BIND_CODE(0x0068a6c0, nfs::sim::ReleaseObjectInterface);
NFS_DIAGNOSTIC_CODE(0x0068a6c0, nfs::sim::ReleaseObjectInterface);
NFS_BIND_CODE(0x006e81d0, nfs::sim::ReleaseTaskInterface);
NFS_DIAGNOSTIC_CODE(0x006e81d0, nfs::sim::ReleaseTaskInterface);

NFS_BIND_CODE(0x00468400, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x00468400, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x00565050, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x00565050, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x005650c0, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x005650c0, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x00565130, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x00565130, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x005651a0, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x005651a0, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x00565210, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x00565210, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x00565280, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x00565280, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x005652f0, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x005652f0, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x00565360, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x00565360, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x005653d0, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x005653d0, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x00565440, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x00565440, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x005654b0, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x005654b0, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x00565520, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x00565520, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x00565590, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x00565590, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x00565600, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x00565600, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x00565670, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x00565670, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x005656e0, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x005656e0, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x00565750, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x00565750, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x005657c0, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x005657c0, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x00565820, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x00565820, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x00565890, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x00565890, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x00565900, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x00565900, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x00565960, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x00565960, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x005659d0, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x005659d0, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x00565a40, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x00565a40, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x00565ab0, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x00565ab0, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x005dadc0, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x005dadc0, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x00621e20, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x00621e20, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x00627890, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x00627890, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x00667cd0, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x00667cd0, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x00667d40, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x00667d40, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x00667da0, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x00667da0, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x00668100, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x00668100, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x006683a0, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x006683a0, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x0068a770, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x0068a770, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x0068a7d0, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x0068a7d0, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x0068a840, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x0068a840, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x0068a8b0, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x0068a8b0, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x0068a920, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x0068a920, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x0068a980, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x0068a980, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x0068a9f0, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x0068a9f0, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x0068aa50, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x0068aa50, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x0068aab0, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x0068aab0, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x0068ab10, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x0068ab10, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x0068ab70, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x0068ab70, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x0068abd0, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x0068abd0, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x0068b210, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x0068b210, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x0068b270, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x0068b270, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x0068b6f0, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x0068b6f0, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x0068b750, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x0068b750, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x0068c9c0, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x0068c9c0, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x0068ce00, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x0068ce00, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x0068ce60, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x0068ce60, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x00694090, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x00694090, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x006940f0, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x006940f0, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x006e8100, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x006e8100, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x00401f40, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x00401f40, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x00403710, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x00403710, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x00403780, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x00403780, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x004037f0, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x004037f0, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x00403860, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x00403860, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x004038f0, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x004038f0, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x00403960, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x00403960, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x00404070, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x00404070, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x00405250, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x00405250, nfs::sim::ReleaseRegisteredInterface);
NFS_BIND_CODE(0x00445680, nfs::sim::ReleaseRegisteredInterface);
NFS_DIAGNOSTIC_CODE(0x00445680, nfs::sim::ReleaseRegisteredInterface);

NFS_BIND_CODE(0x00401f50, nfs::sim::RegisteredInterface::SharesRegistry);
NFS_DIAGNOSTIC_CODE(0x00401f50, nfs::sim::RegisteredInterface::SharesRegistry);

NFS_BIND_CODE(0x0040e1e0, nfs::sim::RegisteredInterface::FindNative<nfs::sim::RegisteredInterface::Kind::Damageable>);
NFS_DIAGNOSTIC_CODE(0x0040e1e0, nfs::sim::RegisteredInterface::FindNative<nfs::sim::RegisteredInterface::Kind::Damageable>);
NFS_BIND_CODE(0x0040e440, nfs::sim::RegisteredInterface::FindNative<nfs::sim::RegisteredInterface::Kind::Transmission>);
NFS_DIAGNOSTIC_CODE(0x0040e440, nfs::sim::RegisteredInterface::FindNative<nfs::sim::RegisteredInterface::Kind::Transmission>);
NFS_BIND_CODE(0x0040e4a0, nfs::sim::RegisteredInterface::FindNative<nfs::sim::RegisteredInterface::Kind::Engine>);
NFS_DIAGNOSTIC_CODE(0x0040e4a0, nfs::sim::RegisteredInterface::FindNative<nfs::sim::RegisteredInterface::Kind::Engine>);
NFS_BIND_CODE(0x0040e4e0, nfs::sim::RegisteredInterface::FindNative<nfs::sim::RegisteredInterface::Kind::Suspension>);
NFS_DIAGNOSTIC_CODE(0x0040e4e0, nfs::sim::RegisteredInterface::FindNative<nfs::sim::RegisteredInterface::Kind::Suspension>);
NFS_BIND_CODE(0x005e17e0, nfs::sim::RegisteredInterface::FindNative<nfs::sim::RegisteredInterface::Kind::Audible>);
NFS_DIAGNOSTIC_CODE(0x005e17e0, nfs::sim::RegisteredInterface::FindNative<nfs::sim::RegisteredInterface::Kind::Audible>);
NFS_BIND_CODE(0x0040e020, nfs::sim::RegisteredInterface::FindNative<nfs::sim::RegisteredInterface::Kind::VehicleAI>);
NFS_DIAGNOSTIC_CODE(0x0040e020, nfs::sim::RegisteredInterface::FindNative<nfs::sim::RegisteredInterface::Kind::VehicleAI>);
NFS_BIND_CODE(0x0040e080, nfs::sim::RegisteredInterface::FindNative<nfs::sim::RegisteredInterface::Kind::TrafficAI>);
NFS_DIAGNOSTIC_CODE(0x0040e080, nfs::sim::RegisteredInterface::FindNative<nfs::sim::RegisteredInterface::Kind::TrafficAI>);
NFS_BIND_CODE(0x0040e0a0, nfs::sim::RegisteredInterface::FindNative<nfs::sim::RegisteredInterface::Kind::ArticulatedVehicle>);
NFS_DIAGNOSTIC_CODE(0x0040e0a0, nfs::sim::RegisteredInterface::FindNative<nfs::sim::RegisteredInterface::Kind::ArticulatedVehicle>);
NFS_BIND_CODE(0x0040e0c0, nfs::sim::RegisteredInterface::FindNative<nfs::sim::RegisteredInterface::Kind::Simable>);
NFS_DIAGNOSTIC_CODE(0x0040e0c0, nfs::sim::RegisteredInterface::FindNative<nfs::sim::RegisteredInterface::Kind::Simable>);
NFS_BIND_CODE(0x0040e100, nfs::sim::RegisteredInterface::FindNative<nfs::sim::RegisteredInterface::Kind::PursuitAI>);
NFS_DIAGNOSTIC_CODE(0x0040e100, nfs::sim::RegisteredInterface::FindNative<nfs::sim::RegisteredInterface::Kind::PursuitAI>);
NFS_BIND_CODE(0x0040e120, nfs::sim::RegisteredInterface::FindNative<nfs::sim::RegisteredInterface::Kind::Pursuit>);
NFS_DIAGNOSTIC_CODE(0x0040e120, nfs::sim::RegisteredInterface::FindNative<nfs::sim::RegisteredInterface::Kind::Pursuit>);
NFS_BIND_CODE(0x0040e140, nfs::sim::RegisteredInterface::FindNative<nfs::sim::RegisteredInterface::Kind::RoadBlock>);
NFS_DIAGNOSTIC_CODE(0x0040e140, nfs::sim::RegisteredInterface::FindNative<nfs::sim::RegisteredInterface::Kind::RoadBlock>);
NFS_BIND_CODE(0x0040e180, nfs::sim::RegisteredInterface::FindNative<nfs::sim::RegisteredInterface::Kind::Perpetrator>);
NFS_DIAGNOSTIC_CODE(0x0040e180, nfs::sim::RegisteredInterface::FindNative<nfs::sim::RegisteredInterface::Kind::Perpetrator>);
NFS_BIND_CODE(0x0040e1a0, nfs::sim::RegisteredInterface::FindNative<nfs::sim::RegisteredInterface::Kind::Renderable>);
NFS_DIAGNOSTIC_CODE(0x0040e1a0, nfs::sim::RegisteredInterface::FindNative<nfs::sim::RegisteredInterface::Kind::Renderable>);
NFS_BIND_CODE(0x0040e1c0, nfs::sim::RegisteredInterface::FindNative<nfs::sim::RegisteredInterface::Kind::Attachable>);
NFS_DIAGNOSTIC_CODE(0x0040e1c0, nfs::sim::RegisteredInterface::FindNative<nfs::sim::RegisteredInterface::Kind::Attachable>);
NFS_BIND_CODE(0x0040e280, nfs::sim::RegisteredInterface::FindNative<nfs::sim::RegisteredInterface::Kind::Reputation>);
NFS_DIAGNOSTIC_CODE(0x0040e280, nfs::sim::RegisteredInterface::FindNative<nfs::sim::RegisteredInterface::Kind::Reputation>);
NFS_BIND_CODE(0x0040e2e0, nfs::sim::RegisteredInterface::FindNative<nfs::sim::RegisteredInterface::Kind::Activity>);
NFS_DIAGNOSTIC_CODE(0x0040e2e0, nfs::sim::RegisteredInterface::FindNative<nfs::sim::RegisteredInterface::Kind::Activity>);
NFS_BIND_CODE(0x0040e390, nfs::sim::RegisteredInterface::FindNative<nfs::sim::RegisteredInterface::Kind::Body>);
NFS_DIAGNOSTIC_CODE(0x0040e390, nfs::sim::RegisteredInterface::FindNative<nfs::sim::RegisteredInterface::Kind::Body>);
NFS_BIND_CODE(0x0040e3b0, nfs::sim::RegisteredInterface::FindNative<nfs::sim::RegisteredInterface::Kind::Input>);
NFS_DIAGNOSTIC_CODE(0x0040e3b0, nfs::sim::RegisteredInterface::FindNative<nfs::sim::RegisteredInterface::Kind::Input>);
NFS_BIND_CODE(0x0040e3d0, nfs::sim::RegisteredInterface::FindNative<nfs::sim::RegisteredInterface::Kind::RigidBody>);
NFS_DIAGNOSTIC_CODE(0x0040e3d0, nfs::sim::RegisteredInterface::FindNative<nfs::sim::RegisteredInterface::Kind::RigidBody>);
NFS_BIND_CODE(0x0040e4c0, nfs::sim::RegisteredInterface::FindNative<nfs::sim::RegisteredInterface::Kind::AIHelicopter>);
NFS_DIAGNOSTIC_CODE(0x0040e4c0, nfs::sim::RegisteredInterface::FindNative<nfs::sim::RegisteredInterface::Kind::AIHelicopter>);
NFS_BIND_CODE(0x0040e500, nfs::sim::RegisteredInterface::FindNative<nfs::sim::RegisteredInterface::Kind::CollisionBody>);
NFS_DIAGNOSTIC_CODE(0x0040e500, nfs::sim::RegisteredInterface::FindNative<nfs::sim::RegisteredInterface::Kind::CollisionBody>);
NFS_BIND_CODE(0x0040e520, nfs::sim::RegisteredInterface::FindNative<nfs::sim::RegisteredInterface::Kind::Cheater>);
NFS_DIAGNOSTIC_CODE(0x0040e520, nfs::sim::RegisteredInterface::FindNative<nfs::sim::RegisteredInterface::Kind::Cheater>);
NFS_BIND_CODE(0x0040e560, nfs::sim::RegisteredInterface::FindNative<nfs::sim::RegisteredInterface::Kind::RBVehicle>);
NFS_DIAGNOSTIC_CODE(0x0040e560, nfs::sim::RegisteredInterface::FindNative<nfs::sim::RegisteredInterface::Kind::RBVehicle>);
NFS_BIND_CODE(0x0040e5a0, nfs::sim::RegisteredInterface::FindNative<nfs::sim::RegisteredInterface::Kind::InputPlayer>);
NFS_DIAGNOSTIC_CODE(0x0040e5a0, nfs::sim::RegisteredInterface::FindNative<nfs::sim::RegisteredInterface::Kind::InputPlayer>);
NFS_BIND_CODE(0x0040e5c0, nfs::sim::RegisteredInterface::FindNative<nfs::sim::RegisteredInterface::Kind::SimpleChopper>);
NFS_DIAGNOSTIC_CODE(0x0040e5c0, nfs::sim::RegisteredInterface::FindNative<nfs::sim::RegisteredInterface::Kind::SimpleChopper>);
NFS_BIND_CODE(0x0040e620, nfs::sim::RegisteredInterface::FindBodyAliasNative);
NFS_DIAGNOSTIC_CODE(0x0040e620, nfs::sim::RegisteredInterface::FindBodyAliasNative);

NFS_BIND_CODE(0x00403750, nfs::sim::DeleteRegisteredInterface<0x00403750>);
NFS_DIAGNOSTIC_CODE(0x00403750, nfs::sim::DeleteRegisteredInterface<0x00403750>);
NFS_BIND_CODE(0x004037c0, nfs::sim::DeleteRegisteredInterface<0x004037c0>);
NFS_DIAGNOSTIC_CODE(0x004037c0, nfs::sim::DeleteRegisteredInterface<0x004037c0>);
NFS_BIND_CODE(0x00403830, nfs::sim::DeleteRegisteredInterface<0x00403830>);
NFS_DIAGNOSTIC_CODE(0x00403830, nfs::sim::DeleteRegisteredInterface<0x00403830>);
NFS_BIND_CODE(0x004038a0, nfs::sim::DeleteRegisteredInterface<0x004038a0>);
NFS_DIAGNOSTIC_CODE(0x004038a0, nfs::sim::DeleteRegisteredInterface<0x004038a0>);
NFS_BIND_CODE(0x00403930, nfs::sim::DeleteRegisteredInterface<0x00403930>);
NFS_DIAGNOSTIC_CODE(0x00403930, nfs::sim::DeleteRegisteredInterface<0x00403930>);
NFS_BIND_CODE(0x004039a0, nfs::sim::DeleteRegisteredInterface<0x004039a0>);
NFS_DIAGNOSTIC_CODE(0x004039a0, nfs::sim::DeleteRegisteredInterface<0x004039a0>);
NFS_BIND_CODE(0x004040b0, nfs::sim::DeleteRegisteredInterface<0x004040b0>);
NFS_DIAGNOSTIC_CODE(0x004040b0, nfs::sim::DeleteRegisteredInterface<0x004040b0>);
NFS_BIND_CODE(0x00405290, nfs::sim::DeleteRegisteredInterface<0x00405290>);
NFS_DIAGNOSTIC_CODE(0x00405290, nfs::sim::DeleteRegisteredInterface<0x00405290>);
NFS_BIND_CODE(0x004456c0, nfs::sim::DeleteRegisteredInterface<0x004456c0>);
NFS_DIAGNOSTIC_CODE(0x004456c0, nfs::sim::DeleteRegisteredInterface<0x004456c0>);
NFS_BIND_CODE(0x00468440, nfs::sim::DeleteRegisteredInterface<0x00468440>);
NFS_DIAGNOSTIC_CODE(0x00468440, nfs::sim::DeleteRegisteredInterface<0x00468440>);
NFS_BIND_CODE(0x00565090, nfs::sim::DeleteRegisteredInterface<0x00565090>);
NFS_DIAGNOSTIC_CODE(0x00565090, nfs::sim::DeleteRegisteredInterface<0x00565090>);
NFS_BIND_CODE(0x00565100, nfs::sim::DeleteRegisteredInterface<0x00565100>);
NFS_DIAGNOSTIC_CODE(0x00565100, nfs::sim::DeleteRegisteredInterface<0x00565100>);
NFS_BIND_CODE(0x00565170, nfs::sim::DeleteRegisteredInterface<0x00565170>);
NFS_DIAGNOSTIC_CODE(0x00565170, nfs::sim::DeleteRegisteredInterface<0x00565170>);
NFS_BIND_CODE(0x005651e0, nfs::sim::DeleteRegisteredInterface<0x005651e0>);
NFS_DIAGNOSTIC_CODE(0x005651e0, nfs::sim::DeleteRegisteredInterface<0x005651e0>);
NFS_BIND_CODE(0x00565250, nfs::sim::DeleteRegisteredInterface<0x00565250>);
NFS_DIAGNOSTIC_CODE(0x00565250, nfs::sim::DeleteRegisteredInterface<0x00565250>);
NFS_BIND_CODE(0x005652c0, nfs::sim::DeleteRegisteredInterface<0x005652c0>);
NFS_DIAGNOSTIC_CODE(0x005652c0, nfs::sim::DeleteRegisteredInterface<0x005652c0>);
NFS_BIND_CODE(0x00565330, nfs::sim::DeleteRegisteredInterface<0x00565330>);
NFS_DIAGNOSTIC_CODE(0x00565330, nfs::sim::DeleteRegisteredInterface<0x00565330>);
NFS_BIND_CODE(0x005653a0, nfs::sim::DeleteRegisteredInterface<0x005653a0>);
NFS_DIAGNOSTIC_CODE(0x005653a0, nfs::sim::DeleteRegisteredInterface<0x005653a0>);
NFS_BIND_CODE(0x00565410, nfs::sim::DeleteRegisteredInterface<0x00565410>);
NFS_DIAGNOSTIC_CODE(0x00565410, nfs::sim::DeleteRegisteredInterface<0x00565410>);
NFS_BIND_CODE(0x00565480, nfs::sim::DeleteRegisteredInterface<0x00565480>);
NFS_DIAGNOSTIC_CODE(0x00565480, nfs::sim::DeleteRegisteredInterface<0x00565480>);
NFS_BIND_CODE(0x005654f0, nfs::sim::DeleteRegisteredInterface<0x005654f0>);
NFS_DIAGNOSTIC_CODE(0x005654f0, nfs::sim::DeleteRegisteredInterface<0x005654f0>);
NFS_BIND_CODE(0x00565560, nfs::sim::DeleteRegisteredInterface<0x00565560>);
NFS_DIAGNOSTIC_CODE(0x00565560, nfs::sim::DeleteRegisteredInterface<0x00565560>);
NFS_BIND_CODE(0x005655d0, nfs::sim::DeleteRegisteredInterface<0x005655d0>);
NFS_DIAGNOSTIC_CODE(0x005655d0, nfs::sim::DeleteRegisteredInterface<0x005655d0>);
NFS_BIND_CODE(0x00565640, nfs::sim::DeleteRegisteredInterface<0x00565640>);
NFS_DIAGNOSTIC_CODE(0x00565640, nfs::sim::DeleteRegisteredInterface<0x00565640>);
NFS_BIND_CODE(0x005656b0, nfs::sim::DeleteRegisteredInterface<0x005656b0>);
NFS_DIAGNOSTIC_CODE(0x005656b0, nfs::sim::DeleteRegisteredInterface<0x005656b0>);
NFS_BIND_CODE(0x00565720, nfs::sim::DeleteRegisteredInterface<0x00565720>);
NFS_DIAGNOSTIC_CODE(0x00565720, nfs::sim::DeleteRegisteredInterface<0x00565720>);
NFS_BIND_CODE(0x00565790, nfs::sim::DeleteRegisteredInterface<0x00565790>);
NFS_DIAGNOSTIC_CODE(0x00565790, nfs::sim::DeleteRegisteredInterface<0x00565790>);
NFS_BIND_CODE(0x00565800, nfs::sim::DeleteRegisteredInterface<0x00565800>);
NFS_DIAGNOSTIC_CODE(0x00565800, nfs::sim::DeleteRegisteredInterface<0x00565800>);
NFS_BIND_CODE(0x00565860, nfs::sim::DeleteRegisteredInterface<0x00565860>);
NFS_DIAGNOSTIC_CODE(0x00565860, nfs::sim::DeleteRegisteredInterface<0x00565860>);
NFS_BIND_CODE(0x005658d0, nfs::sim::DeleteRegisteredInterface<0x005658d0>);
NFS_DIAGNOSTIC_CODE(0x005658d0, nfs::sim::DeleteRegisteredInterface<0x005658d0>);
NFS_BIND_CODE(0x00565940, nfs::sim::DeleteRegisteredInterface<0x00565940>);
NFS_DIAGNOSTIC_CODE(0x00565940, nfs::sim::DeleteRegisteredInterface<0x00565940>);
NFS_BIND_CODE(0x005659a0, nfs::sim::DeleteRegisteredInterface<0x005659a0>);
NFS_DIAGNOSTIC_CODE(0x005659a0, nfs::sim::DeleteRegisteredInterface<0x005659a0>);
NFS_BIND_CODE(0x00565a10, nfs::sim::DeleteRegisteredInterface<0x00565a10>);
NFS_DIAGNOSTIC_CODE(0x00565a10, nfs::sim::DeleteRegisteredInterface<0x00565a10>);
NFS_BIND_CODE(0x00565a80, nfs::sim::DeleteRegisteredInterface<0x00565a80>);
NFS_DIAGNOSTIC_CODE(0x00565a80, nfs::sim::DeleteRegisteredInterface<0x00565a80>);
NFS_BIND_CODE(0x00565af0, nfs::sim::DeleteRegisteredInterface<0x00565af0>);
NFS_DIAGNOSTIC_CODE(0x00565af0, nfs::sim::DeleteRegisteredInterface<0x00565af0>);
NFS_BIND_CODE(0x005dae00, nfs::sim::DeleteRegisteredInterface<0x005dae00>);
NFS_DIAGNOSTIC_CODE(0x005dae00, nfs::sim::DeleteRegisteredInterface<0x005dae00>);
NFS_BIND_CODE(0x00621e60, nfs::sim::DeleteRegisteredInterface<0x00621e60>);
NFS_DIAGNOSTIC_CODE(0x00621e60, nfs::sim::DeleteRegisteredInterface<0x00621e60>);
NFS_BIND_CODE(0x006278d0, nfs::sim::DeleteRegisteredInterface<0x006278d0>);
NFS_DIAGNOSTIC_CODE(0x006278d0, nfs::sim::DeleteRegisteredInterface<0x006278d0>);
NFS_BIND_CODE(0x00667d10, nfs::sim::DeleteRegisteredInterface<0x00667d10>);
NFS_DIAGNOSTIC_CODE(0x00667d10, nfs::sim::DeleteRegisteredInterface<0x00667d10>);
NFS_BIND_CODE(0x00667d80, nfs::sim::DeleteRegisteredInterface<0x00667d80>);
NFS_DIAGNOSTIC_CODE(0x00667d80, nfs::sim::DeleteRegisteredInterface<0x00667d80>);
NFS_BIND_CODE(0x00667de0, nfs::sim::DeleteRegisteredInterface<0x00667de0>);
NFS_DIAGNOSTIC_CODE(0x00667de0, nfs::sim::DeleteRegisteredInterface<0x00667de0>);
NFS_BIND_CODE(0x00668140, nfs::sim::DeleteRegisteredInterface<0x00668140>);
NFS_DIAGNOSTIC_CODE(0x00668140, nfs::sim::DeleteRegisteredInterface<0x00668140>);
NFS_BIND_CODE(0x006683e0, nfs::sim::DeleteRegisteredInterface<0x006683e0>);
NFS_DIAGNOSTIC_CODE(0x006683e0, nfs::sim::DeleteRegisteredInterface<0x006683e0>);
NFS_BIND_CODE(0x0068a7b0, nfs::sim::DeleteRegisteredInterface<0x0068a7b0>);
NFS_DIAGNOSTIC_CODE(0x0068a7b0, nfs::sim::DeleteRegisteredInterface<0x0068a7b0>);
NFS_BIND_CODE(0x0068a810, nfs::sim::DeleteRegisteredInterface<0x0068a810>);
NFS_DIAGNOSTIC_CODE(0x0068a810, nfs::sim::DeleteRegisteredInterface<0x0068a810>);
NFS_BIND_CODE(0x0068a880, nfs::sim::DeleteRegisteredInterface<0x0068a880>);
NFS_DIAGNOSTIC_CODE(0x0068a880, nfs::sim::DeleteRegisteredInterface<0x0068a880>);
NFS_BIND_CODE(0x0068a8f0, nfs::sim::DeleteRegisteredInterface<0x0068a8f0>);
NFS_DIAGNOSTIC_CODE(0x0068a8f0, nfs::sim::DeleteRegisteredInterface<0x0068a8f0>);
NFS_BIND_CODE(0x0068a960, nfs::sim::DeleteRegisteredInterface<0x0068a960>);
NFS_DIAGNOSTIC_CODE(0x0068a960, nfs::sim::DeleteRegisteredInterface<0x0068a960>);
NFS_BIND_CODE(0x0068a9c0, nfs::sim::DeleteRegisteredInterface<0x0068a9c0>);
NFS_DIAGNOSTIC_CODE(0x0068a9c0, nfs::sim::DeleteRegisteredInterface<0x0068a9c0>);
NFS_BIND_CODE(0x0068aa30, nfs::sim::DeleteRegisteredInterface<0x0068aa30>);
NFS_DIAGNOSTIC_CODE(0x0068aa30, nfs::sim::DeleteRegisteredInterface<0x0068aa30>);
NFS_BIND_CODE(0x0068aa90, nfs::sim::DeleteRegisteredInterface<0x0068aa90>);
NFS_DIAGNOSTIC_CODE(0x0068aa90, nfs::sim::DeleteRegisteredInterface<0x0068aa90>);
NFS_BIND_CODE(0x0068aaf0, nfs::sim::DeleteRegisteredInterface<0x0068aaf0>);
NFS_DIAGNOSTIC_CODE(0x0068aaf0, nfs::sim::DeleteRegisteredInterface<0x0068aaf0>);
NFS_BIND_CODE(0x0068ab50, nfs::sim::DeleteRegisteredInterface<0x0068ab50>);
NFS_DIAGNOSTIC_CODE(0x0068ab50, nfs::sim::DeleteRegisteredInterface<0x0068ab50>);
NFS_BIND_CODE(0x0068abb0, nfs::sim::DeleteRegisteredInterface<0x0068abb0>);
NFS_DIAGNOSTIC_CODE(0x0068abb0, nfs::sim::DeleteRegisteredInterface<0x0068abb0>);
NFS_BIND_CODE(0x0068ac10, nfs::sim::DeleteRegisteredInterface<0x0068ac10>);
NFS_DIAGNOSTIC_CODE(0x0068ac10, nfs::sim::DeleteRegisteredInterface<0x0068ac10>);
NFS_BIND_CODE(0x0068b250, nfs::sim::DeleteRegisteredInterface<0x0068b250>);
NFS_DIAGNOSTIC_CODE(0x0068b250, nfs::sim::DeleteRegisteredInterface<0x0068b250>);
NFS_BIND_CODE(0x0068b2b0, nfs::sim::DeleteRegisteredInterface<0x0068b2b0>);
NFS_DIAGNOSTIC_CODE(0x0068b2b0, nfs::sim::DeleteRegisteredInterface<0x0068b2b0>);
NFS_BIND_CODE(0x0068b730, nfs::sim::DeleteRegisteredInterface<0x0068b730>);
NFS_DIAGNOSTIC_CODE(0x0068b730, nfs::sim::DeleteRegisteredInterface<0x0068b730>);
NFS_BIND_CODE(0x0068b790, nfs::sim::DeleteRegisteredInterface<0x0068b790>);
NFS_DIAGNOSTIC_CODE(0x0068b790, nfs::sim::DeleteRegisteredInterface<0x0068b790>);
NFS_BIND_CODE(0x0068ca00, nfs::sim::DeleteRegisteredInterface<0x0068ca00>);
NFS_DIAGNOSTIC_CODE(0x0068ca00, nfs::sim::DeleteRegisteredInterface<0x0068ca00>);
NFS_BIND_CODE(0x0068ce40, nfs::sim::DeleteRegisteredInterface<0x0068ce40>);
NFS_DIAGNOSTIC_CODE(0x0068ce40, nfs::sim::DeleteRegisteredInterface<0x0068ce40>);
NFS_BIND_CODE(0x0068cea0, nfs::sim::DeleteRegisteredInterface<0x0068cea0>);
NFS_DIAGNOSTIC_CODE(0x0068cea0, nfs::sim::DeleteRegisteredInterface<0x0068cea0>);
NFS_BIND_CODE(0x006940d0, nfs::sim::DeleteRegisteredInterface<0x006940d0>);
NFS_DIAGNOSTIC_CODE(0x006940d0, nfs::sim::DeleteRegisteredInterface<0x006940d0>);
NFS_BIND_CODE(0x00694130, nfs::sim::DeleteRegisteredInterface<0x00694130>);
NFS_DIAGNOSTIC_CODE(0x00694130, nfs::sim::DeleteRegisteredInterface<0x00694130>);
NFS_BIND_CODE(0x006e8140, nfs::sim::DeleteRegisteredInterface<0x006e8140>);
NFS_DIAGNOSTIC_CODE(0x006e8140, nfs::sim::DeleteRegisteredInterface<0x006e8140>);
NFS_BIND_CODE(0x006e81a0, nfs::sim::DeleteRegisteredInterface<0x006e81a0>);
NFS_DIAGNOSTIC_CODE(0x006e81a0, nfs::sim::DeleteRegisteredInterface<0x006e81a0>);
NFS_BIND_CODE(0x006e8210, nfs::sim::DeleteRegisteredInterface<0x006e8210>);
NFS_DIAGNOSTIC_CODE(0x006e8210, nfs::sim::DeleteRegisteredInterface<0x006e8210>);
