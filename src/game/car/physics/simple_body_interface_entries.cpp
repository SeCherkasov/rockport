#include "game/car/physics/simple_body_interfaces.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/legacy/behavior.h"
#include "game/car/physics/body_vector_words.h"
#include "game/car/physics/simplerigidbody.h"

#include <cstdint>

namespace nfs::car {
unsigned NFS_THISCALL SetSimpleBodyPosition(SimpleBodyMotionInterface* motion,
                                              const unsigned* position) {
    return WriteBodyVectorWords(ReadCurrentBodyState(motion->recordHolder).position, position);
}

unsigned NFS_THISCALL SetSimpleBodyVelocity(SimpleBodyMotionInterface* motion,
                                              const unsigned* velocity) {
    return WriteBodyVectorWords(ReadCurrentBodyState(motion->recordHolder).linearVelocity, velocity);
}

unsigned NFS_THISCALL SetSimpleBodyAngularVelocity(SimpleBodyMotionInterface* motion,
                                                     const unsigned* velocity) {
    return WriteBodyVectorWords(ReadCurrentBodyState(motion->recordHolder).angularVelocity, velocity);
}

void* NFS_THISCALL GetSimpleMotionOwner(const SimpleBodyMotionInterface* motion) {
    static_assert(offsetof(SimpleRigidBody, firstInterfaceTable) ==
                  offsetof(attrib::Behavior, sourceInterface) + 0x14);
    const auto address = reinterpret_cast<std::uintptr_t>(motion) -
                         offsetof(SimpleRigidBody, firstInterfaceTable);
    return reinterpret_cast<const attrib::Behavior*>(address)->sourceInterface;
}

void* NFS_THISCALL Forward_6b61e0(void* self) {
    return static_cast<SimpleBodyMotionInterface*>(self)->ForwardedInterface();
}
unsigned NFS_THISCALL FlagClear0_6b6280(void* self) {
    return static_cast<SimpleBodyStatusInterface*>(self)->IsFlag0Clear();
}
unsigned NFS_THISCALL FlagClear1_6b62a0(void* self) {
    return static_cast<SimpleBodyStatusInterface*>(self)->IsFlag1Clear();
}
unsigned NFS_THISCALL FlagSet8_6b62c0(void* self) {
    return static_cast<SimpleBodyStatusInterface*>(self)->IsFlag8Set();
}
void* NFS_THISCALL Entry_6b62e0(void* self) {
    return static_cast<SimpleBodyStatusInterface*>(self)->ParallelEntry();
}
void* NFS_THISCALL Entry_6b6300(void* self) {
    return static_cast<SimpleBodyStatusInterface*>(self)->ParallelEntry();
}
unsigned NFS_THISCALL Index_6b6320(void* self) {
    return static_cast<SimpleBodyMotionInterface*>(self)->SlotIndex();
}
}  // namespace nfs::car

NFS_BIND_CODE(0x0068bad0, nfs::car::GetSimpleMotionOwner);
NFS_DIAGNOSTIC_CODE(0x0068bad0, nfs::car::GetSimpleMotionOwner);
NFS_BIND_CODE(0x006b61e0, nfs::car::Forward_6b61e0);
NFS_DIAGNOSTIC_CODE(0x006b61e0, nfs::car::Forward_6b61e0);
NFS_BIND_CODE(0x006b6280, nfs::car::FlagClear0_6b6280);
NFS_DIAGNOSTIC_CODE(0x006b6280, nfs::car::FlagClear0_6b6280);
NFS_BIND_CODE(0x006b62a0, nfs::car::FlagClear1_6b62a0);
NFS_DIAGNOSTIC_CODE(0x006b62a0, nfs::car::FlagClear1_6b62a0);
NFS_BIND_CODE(0x006b62c0, nfs::car::FlagSet8_6b62c0);
NFS_DIAGNOSTIC_CODE(0x006b62c0, nfs::car::FlagSet8_6b62c0);
NFS_BIND_CODE(0x006b62e0, nfs::car::Entry_6b62e0);
NFS_DIAGNOSTIC_CODE(0x006b62e0, nfs::car::Entry_6b62e0);
NFS_BIND_CODE(0x006b6300, nfs::car::Entry_6b6300);
NFS_DIAGNOSTIC_CODE(0x006b6300, nfs::car::Entry_6b6300);
NFS_BIND_CODE(0x006b6320, nfs::car::Index_6b6320);
NFS_DIAGNOSTIC_CODE(0x006b6320, nfs::car::Index_6b6320);

NFS_BIND_CODE(0x006b6400, nfs::car::SetSimpleBodyPosition);
NFS_DIAGNOSTIC_CODE(0x006b6400, nfs::car::SetSimpleBodyPosition);
NFS_BIND_CODE(0x006b6420, nfs::car::SetSimpleBodyVelocity);
NFS_DIAGNOSTIC_CODE(0x006b6420, nfs::car::SetSimpleBodyVelocity);
NFS_BIND_CODE(0x006b6440, nfs::car::SetSimpleBodyAngularVelocity);
NFS_DIAGNOSTIC_CODE(0x006b6440, nfs::car::SetSimpleBodyAngularVelocity);
