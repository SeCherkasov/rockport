#include "game/race/placements/gameplay_marker.h"
#include "game/race/placements/gameplay_trigger.h"

#include "core/hook.h"
#include "game/memory/pools/fast_mem_object_lifetime.h"
#include "core/original.h"

namespace nfs::attrib {
void* NFS_THISCALL ConstructAttachPlacement_5e8600(void* self, const void* description) {
    return static_cast<race::GameplayMarker*>(self)->Initialize(
        static_cast<const unsigned*>(description));
}
void* NFS_THISCALL ConstructRotatedPlacement_601790(void* self, const unsigned* description) {
    return static_cast<race::GameplayTrigger*>(self)->Initialize(description);
}
}
namespace nfs::race {
void NFS_THISCALL Destroy_5ef2d0(void* self) {
    static_cast<GameplayTrigger*>(self)->Destroy();
}
void NFS_THISCALL ReleaseEmitters_5db520(void* self) {
    static_cast<GameplayTrigger*>(self)->ReleaseEmitters();
}
}

NFS_BIND_CODE(0x005e8600, nfs::attrib::ConstructAttachPlacement_5e8600);
NFS_DIAGNOSTIC_CODE(0x005e8600, nfs::attrib::ConstructAttachPlacement_5e8600);
NFS_BIND_CODE(0x00601790, nfs::attrib::ConstructRotatedPlacement_601790);
NFS_DIAGNOSTIC_CODE(0x00601790, nfs::attrib::ConstructRotatedPlacement_601790);
NFS_BIND_CODE(0x005e87c0, nfs::memory::FastMemObjectLifetime<nfs::race::GameplayMarker>::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x005e87c0, nfs::memory::FastMemObjectLifetime<nfs::race::GameplayMarker>::DeleteEntry);
NFS_BIND_CODE(0x005ef2d0, nfs::race::Destroy_5ef2d0);
NFS_DIAGNOSTIC_CODE(0x005ef2d0, nfs::race::Destroy_5ef2d0);
// The 0xCC object size differs from the 0xD0 arena stride.
NFS_BIND_CODE(0x005f1750, nfs::memory::FastMemObjectLifetime<nfs::race::GameplayTrigger>::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x005f1750, nfs::memory::FastMemObjectLifetime<nfs::race::GameplayTrigger>::DeleteEntry);
NFS_BIND_CODE(0x005db520, nfs::race::ReleaseEmitters_5db520);
NFS_DIAGNOSTIC_CODE(0x005db520, nfs::race::ReleaseEmitters_5db520);

namespace nfs::race {
void NFS_THISCALL GTrigger_HideIcon(void* self) {
    static_cast<race::GameplayTrigger*>(self)->HideIcon();
}
}
NFS_BIND_CODE(0x005e2d30, nfs::race::GTrigger_HideIcon);
NFS_DIAGNOSTIC_CODE(0x005e2d30, nfs::race::GTrigger_HideIcon);

namespace nfs::race {
void NFS_THISCALL RaiseTwoBits_5e2d10(void* self) {
    static_cast<race::GameplayTrigger*>(self)->ShowIcon();
}
}
NFS_BIND_CODE(0x005e2d10, nfs::race::RaiseTwoBits_5e2d10);
NFS_DIAGNOSTIC_CODE(0x005e2d10, nfs::race::RaiseTwoBits_5e2d10);

namespace nfs::race {
void NFS_THISCALL AddActivationReference_5e8540(void* self) {
    static_cast<race::GameplayTrigger*>(self)->AddActivationReference();
}
}
NFS_BIND_CODE(0x005e8540, nfs::race::AddActivationReference_5e8540);
NFS_DIAGNOSTIC_CODE(0x005e8540, nfs::race::AddActivationReference_5e8540);

namespace nfs::race {
void NFS_THISCALL RemoveActivationReference_5e85a0(void* self) {
    static_cast<race::GameplayTrigger*>(self)->RemoveActivationReference();
}
}
NFS_BIND_CODE(0x005e85a0, nfs::race::RemoveActivationReference_5e85a0);
NFS_DIAGNOSTIC_CODE(0x005e85a0, nfs::race::RemoveActivationReference_5e85a0);

namespace nfs::race {
void NFS_THISCALL DropTrigger_5e80f0(void* self) {
    static_cast<race::GameplayTrigger*>(self)->Deactivate();
}
}
NFS_BIND_CODE(0x005e80f0, nfs::race::DropTrigger_5e80f0);
NFS_DIAGNOSTIC_CODE(0x005e80f0, nfs::race::DropTrigger_5e80f0);

namespace nfs::race {
void NFS_THISCALL EnableEmitters_5db570(void* self, unsigned char enable) {
    static_cast<race::GameplayTrigger*>(self)->EnableEmitters(enable);
}
}
NFS_BIND_CODE(0x005db570, nfs::race::EnableEmitters_5db570);
NFS_DIAGNOSTIC_CODE(0x005db570, nfs::race::EnableEmitters_5db570);

namespace nfs::race {
void NFS_THISCALL Refresh_5e2c60(void* self) {
    static_cast<race::GameplayTrigger*>(self)->RefreshEmitters();
}
}
NFS_BIND_CODE(0x005e2c60, nfs::race::Refresh_5e2c60);
NFS_DIAGNOSTIC_CODE(0x005e2c60, nfs::race::Refresh_5e2c60);

namespace nfs::race {
void NFS_THISCALL MarkAsOutside_5ed690(void* self, unsigned vehicle) {
    static_cast<race::GameplayTrigger*>(self)->MarkAsOutside(vehicle);
}
}
NFS_BIND_CODE(0x005ed690, nfs::race::MarkAsOutside_5ed690);
NFS_DIAGNOSTIC_CODE(0x005ed690, nfs::race::MarkAsOutside_5ed690);

namespace nfs::race {
void NFS_THISCALL MarkAsInside_5f5b50(void* self, unsigned vehicle) {
    static_cast<race::GameplayTrigger*>(self)->MarkAsInside(vehicle);
}
}
NFS_BIND_CODE(0x005f5b50, nfs::race::MarkAsInside_5f5b50);
NFS_DIAGNOSTIC_CODE(0x005f5b50, nfs::race::MarkAsInside_5f5b50);

namespace nfs::race {
void NFS_THISCALL NotifySimableTrigger_5f6a30(void* self, void* simable, unsigned kind) {
    static_cast<race::GameplayTrigger*>(self)->NotifySimable(simable, kind);
}
}
NFS_BIND_CODE(0x005f6a30, nfs::race::NotifySimableTrigger_5f6a30);
NFS_DIAGNOSTIC_CODE(0x005f6a30, nfs::race::NotifySimableTrigger_5f6a30);

namespace nfs::sweep27 {
void NFS_THISCALL PlaceLabels_5e2b10(void* self) {
    static_cast<race::GameplayTrigger*>(self)->PlaceEmitters();
}
}
NFS_BIND_CODE(0x005e2b10, nfs::sweep27::PlaceLabels_5e2b10);
NFS_DIAGNOSTIC_CODE(0x005e2b10, nfs::sweep27::PlaceLabels_5e2b10);

namespace nfs::dead {
void NFS_THISCALL Enable_5e2c90(void* self, unsigned char enable) {
    static_cast<race::GameplayTrigger*>(self)->SetEnabled(enable);
}
}
NFS_BIND_CODE(0x005e2c90, nfs::dead::Enable_5e2c90);
NFS_DIAGNOSTIC_CODE(0x005e2c90, nfs::dead::Enable_5e2c90);

namespace nfs::race {
GameplayObjectKind NFS_THISCALL GameplayMarker::KindEntry(GameplayObject*) {
    return kKind;
}
}  // namespace nfs::race

NFS_BIND_CODE(0x005e2d60, nfs::race::GameplayMarker::KindEntry);
NFS_DIAGNOSTIC_CODE(0x005e2d60, nfs::race::GameplayMarker::KindEntry);
