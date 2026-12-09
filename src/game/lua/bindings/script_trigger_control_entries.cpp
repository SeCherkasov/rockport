#include "game/lua/bindings/script_trigger_control.h"
#include "core/hook.h"

NFS_BIND_CODE(0x00604d10, nfs::lua::ScriptTriggerControl::Reset);
NFS_DIAGNOSTIC_CODE(0x00604d10, nfs::lua::ScriptTriggerControl::Reset);
NFS_BIND_CODE(0x00604d20, nfs::lua::ScriptTriggerControl::ShowIcon);
NFS_DIAGNOSTIC_CODE(0x00604d20, nfs::lua::ScriptTriggerControl::ShowIcon);
NFS_BIND_CODE(0x00604d30, nfs::lua::ScriptTriggerControl::HideIcon);
NFS_DIAGNOSTIC_CODE(0x00604d30, nfs::lua::ScriptTriggerControl::HideIcon);
NFS_BIND_CODE(0x00611670, nfs::lua::ScriptTriggerControl::SetPlayerStartPosition);
NFS_DIAGNOSTIC_CODE(0x00611670, nfs::lua::ScriptTriggerControl::SetPlayerStartPosition);
