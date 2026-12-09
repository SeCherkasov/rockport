#include "game/attrib/vaults/gameplay_manager.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::sweep27 {
void NFS_THISCALL RemoveRecord_5edd60(void* self, unsigned index) {
    static_cast<attrib::GameplayManager*>(self)->RemoveIcon(index);
}
}

namespace nfs::race {
void NFS_THISCALL RemoveMatching_5eef00(void* self, unsigned kind) {
    static_cast<attrib::GameplayManager*>(self)->RemoveMatchingIcons(kind);
}
void NFS_THISCALL RemoveValue_5eef60(void* self, unsigned value) {
    static_cast<attrib::GameplayManager*>(self)->RemoveIconByValue(value);
}
void NFS_THISCALL RemoveAll_5edf90(void* self) {
    static_cast<attrib::GameplayManager*>(self)->RemoveAllIcons();
}
void* NFS_THISCALL Attach_5e9ec0(void* self, unsigned kind, unsigned position,
                                 unsigned headingBits, unsigned char marked) {
    return static_cast<attrib::GameplayManager*>(self)->CreateIcon(kind,
        reinterpret_cast<const unsigned*>(position), headingBits, marked);
}
bool NFS_THISCALL GManager_GetIsIconVisible(const void* self, unsigned value) {
    return static_cast<const attrib::GameplayManager*>(self)->IsIconVisible(value);
}
void NFS_THISCALL UnspawnIcons_5ea010(void* self) {
    static_cast<attrib::GameplayManager*>(self)->UnspawnIcons();
}
}

NFS_BIND_CODE(0x005edd60, nfs::sweep27::RemoveRecord_5edd60);
NFS_DIAGNOSTIC_CODE(0x005edd60, nfs::sweep27::RemoveRecord_5edd60);
NFS_BIND_CODE(0x005eef00, nfs::race::RemoveMatching_5eef00);
NFS_DIAGNOSTIC_CODE(0x005eef00, nfs::race::RemoveMatching_5eef00);
NFS_BIND_CODE(0x005eef60, nfs::race::RemoveValue_5eef60);
NFS_DIAGNOSTIC_CODE(0x005eef60, nfs::race::RemoveValue_5eef60);
NFS_BIND_CODE(0x005edf90, nfs::race::RemoveAll_5edf90);
NFS_DIAGNOSTIC_CODE(0x005edf90, nfs::race::RemoveAll_5edf90);
NFS_BIND_CODE(0x005e9ec0, nfs::race::Attach_5e9ec0);
NFS_DIAGNOSTIC_CODE(0x005e9ec0, nfs::race::Attach_5e9ec0);
NFS_BIND_CODE(0x005ddb30, nfs::race::GManager_GetIsIconVisible);
NFS_DIAGNOSTIC_CODE(0x005ddb30, nfs::race::GManager_GetIsIconVisible);
NFS_BIND_CODE(0x005ea010, nfs::race::UnspawnIcons_5ea010);
NFS_DIAGNOSTIC_CODE(0x005ea010, nfs::race::UnspawnIcons_5ea010);
