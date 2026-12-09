#include "game/frontend/garage/garage_car_preview.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend {
// The screen operation at 7a9490 remains separate from preview ownership.
void NFS_THISCALL Release_7a9490(void* self) {
    auto* const bytes = static_cast<unsigned char*>(self);
    *reinterpret_cast<unsigned*>(bytes + 0x54) = 1;
    auto* const preview = *reinterpret_cast<GarageCarPreviewSession**>(bytes + 0x2c);
    preview->UnloadPending();
}
} // namespace nfs::frontend

NFS_BIND_CODE(0x007a9490, nfs::frontend::Release_7a9490);
NFS_DIAGNOSTIC_CODE(0x007a9490, nfs::frontend::Release_7a9490);
