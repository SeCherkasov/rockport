#include "game/attrib/behavior_component.h"

#include "core/hook.h"
#include "game/memory/legacy/memory.h"

namespace nfs::attrib {

Behavior* NFS_THISCALL Behavior::DeletePooled(Behavior* self, unsigned flags) {
    return ReleasePooled(self, *reinterpret_cast<const volatile unsigned char*>(&flags));
}

Behavior* Behavior::ReleasePooled(Behavior* self, const volatile unsigned char& flags) {
    ReleaseBaseEntry(self);
    // Native reads the incoming low byte after destruction, before the null gate.
    if ((flags & 1u) != 0 && self != nullptr) {
        memory::FastMemFree(memory::kFastMem, self, 0x48u, nullptr);
    }
    return self;
}

BehaviorComponent* NFS_THISCALL BehaviorComponent::DeletePooled(
    BehaviorComponent* self, unsigned flags) {
    return ReleasePooled(self, *reinterpret_cast<const volatile unsigned char*>(&flags));
}

BehaviorComponent* BehaviorComponent::ReleasePooled(
    BehaviorComponent* self, const volatile unsigned char& flags) {
    Behavior::ReleaseBaseEntry(self);
    if ((flags & 1u) != 0 && self != nullptr) {
        memory::FastMemFree(memory::kFastMem, self, 0x4cu, nullptr);
    }
    return self;
}


// Deletion reads the low byte of the original flags slot after the destructor.
__attribute__((naked, noipa)) Behavior* NFS_THISCALL DeleteBehaviorFromInterface(void*, unsigned) {
    asm volatile("subl $0x08, %%ecx\n\tjmp %P0"
                 : : "i"(&Behavior::DeletePooled) : "memory");
}

__attribute__((naked, noipa)) BehaviorComponent* NFS_THISCALL DeleteBehaviorComponentFromInterface(void*, unsigned) {
    asm volatile("subl $0x08, %%ecx\n\tjmp %P0"
                 : : "i"(&BehaviorComponent::DeletePooled) : "memory");
}
}  // namespace nfs::attrib

NFS_BIND_CODE(0x00410570, nfs::attrib::Behavior::DeletePooled);
NFS_DIAGNOSTIC_CODE(0x00410570, nfs::attrib::Behavior::DeletePooled);
NFS_BIND_CODE(0x00677500, nfs::attrib::BehaviorComponent::DeletePooled);
NFS_DIAGNOSTIC_CODE(0x00677500, nfs::attrib::BehaviorComponent::DeletePooled);

NFS_BIND_CODE(0x00410560, nfs::attrib::DeleteBehaviorFromInterface);
NFS_DIAGNOSTIC_CODE(0x00410560, nfs::attrib::DeleteBehaviorFromInterface);
NFS_BIND_CODE(0x006774f0, nfs::attrib::DeleteBehaviorComponentFromInterface);
NFS_DIAGNOSTIC_CODE(0x006774f0, nfs::attrib::DeleteBehaviorComponentFromInterface);
