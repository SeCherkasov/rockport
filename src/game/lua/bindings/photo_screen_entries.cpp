#include "game/lua/bindings/photo_screen.h"
#include "core/hook.h"

NFS_BIND_CODE(0x00605700, nfs::lua::ScriptPhotoScreen::OpenPhoto);
NFS_DIAGNOSTIC_CODE(0x00605700, nfs::lua::ScriptPhotoScreen::OpenPhoto);
NFS_BIND_CODE(0x00605730, nfs::lua::ScriptPhotoScreen::ShowSpeedTrap);
NFS_DIAGNOSTIC_CODE(0x00605730, nfs::lua::ScriptPhotoScreen::ShowSpeedTrap);
