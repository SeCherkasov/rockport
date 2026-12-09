#include "game/lua/bindings/player_ai_control.h"
#include "core/hook.h"

NFS_BIND_CODE(0x006123b0, nfs::lua::PlayerAIControl::Force);
NFS_DIAGNOSTIC_CODE(0x006123b0, nfs::lua::PlayerAIControl::Force);
NFS_BIND_CODE(0x00612420, nfs::lua::PlayerAIControl::Clear);
NFS_DIAGNOSTIC_CODE(0x00612420, nfs::lua::PlayerAIControl::Clear);
