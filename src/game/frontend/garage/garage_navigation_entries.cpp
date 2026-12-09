#include "game/frontend/screens/garage_screen.h"
#include "core/hook.h"

namespace nfs::frontend::garage_navigation {
void NFS_THISCALL StepFilter(GarageScreen* screen, int direction) {
    screen->StepCarFilter(direction);
}
unsigned char NFS_THISCALL HandleWheel(GarageScreen* screen) {
    return screen->HandleMouseWheel();
}
}  // namespace nfs::frontend::garage_navigation

NFS_BIND_CODE(0x007BF970, nfs::frontend::garage_navigation::StepFilter);
NFS_DIAGNOSTIC_CODE(0x007BF970, nfs::frontend::garage_navigation::StepFilter);
NFS_BIND_CODE(0x007BFA20, nfs::frontend::garage_navigation::HandleWheel);
NFS_DIAGNOSTIC_CODE(0x007BFA20, nfs::frontend::garage_navigation::HandleWheel);
