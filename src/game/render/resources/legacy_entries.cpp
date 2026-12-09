#include "game/render/resources/retirement.h"
#include "game/render/lifecycle.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::render {
void ReleaseGlobalNodes_6dd1d0() { ResourceRetirement::Current().RetireGlobalNodes(); }
void DrainThreeHeld_6de100() { ResourceRetirement::Current().DrainHeldFrame(); }
unsigned NFS_THISCALL eSolidPlatInterface_UnloaderPlatChunks(void* self, unsigned) {
    return ResourceRetirement::Current().UnloadGeometry(*static_cast<GeometryResourceHandle*>(self));
}
void DrainRecordsAndPending_6ddca0() { ResourceRetirement::Current().DrainRecordsAndPending(); }
void ShutDownSubsystems_6dfa80() { ShutdownRenderer(); }
void NFS_THISCALL TextureInfoPlatInterface_Close(void* self) {
    ResourceRetirement::Current().RetireTexture(**static_cast<TextureResourceNode**>(self));
}
void DrainOwnedAndHeld_6de040() { ResourceRetirement::Current().DrainOwnedAndHeld(); }
}
namespace nfs::dead {
void DrainThreePending_6ddc50() { render::ResourceRetirement::Current().DrainPendingFrame(); }
}

NFS_BIND_CODE(0x006dd1d0, nfs::render::ReleaseGlobalNodes_6dd1d0);
NFS_DIAGNOSTIC_CODE(0x006dd1d0, nfs::render::ReleaseGlobalNodes_6dd1d0);
NFS_BIND_CODE(0x006de100, nfs::render::DrainThreeHeld_6de100);
NFS_DIAGNOSTIC_CODE(0x006de100, nfs::render::DrainThreeHeld_6de100);
NFS_BIND_CODE(0x006da900, nfs::render::eSolidPlatInterface_UnloaderPlatChunks);
NFS_DIAGNOSTIC_CODE(0x006da900, nfs::render::eSolidPlatInterface_UnloaderPlatChunks);
NFS_BIND_CODE(0x006ddca0, nfs::render::DrainRecordsAndPending_6ddca0);
NFS_DIAGNOSTIC_CODE(0x006ddca0, nfs::render::DrainRecordsAndPending_6ddca0);
NFS_BIND_CODE(0x006dfa80, nfs::render::ShutDownSubsystems_6dfa80);
NFS_DIAGNOSTIC_CODE(0x006dfa80, nfs::render::ShutDownSubsystems_6dfa80);

NFS_BIND_CODE(0x006dadf0, nfs::render::TextureInfoPlatInterface_Close);
NFS_DIAGNOSTIC_CODE(0x006dadf0, nfs::render::TextureInfoPlatInterface_Close);
NFS_BIND_CODE(0x006de040, nfs::render::DrainOwnedAndHeld_6de040);
NFS_DIAGNOSTIC_CODE(0x006de040, nfs::render::DrainOwnedAndHeld_6de040);

NFS_BIND_CODE(0x006ddc50, nfs::dead::DrainThreePending_6ddc50);
NFS_DIAGNOSTIC_CODE(0x006ddc50, nfs::dead::DrainThreePending_6ddc50);
