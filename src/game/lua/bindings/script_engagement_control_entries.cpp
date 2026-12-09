#include "game/lua/bindings/script_engagement_control.h"
#include "core/hook.h"

NFS_BIND_CODE(0x00604e40, nfs::lua::ScriptEngagementControl::IsActiveMenuGate);
NFS_DIAGNOSTIC_CODE(0x00604e40, nfs::lua::ScriptEngagementControl::IsActiveMenuGate);
NFS_BIND_CODE(0x00605640, nfs::lua::ScriptEngagementControl::AllowEvents);
NFS_DIAGNOSTIC_CODE(0x00605640, nfs::lua::ScriptEngagementControl::AllowEvents);
NFS_BIND_CODE(0x00605650, nfs::lua::ScriptEngagementControl::AllowMenuGates);
NFS_DIAGNOSTIC_CODE(0x00605650, nfs::lua::ScriptEngagementControl::AllowMenuGates);
NFS_BIND_CODE(0x00605660, nfs::lua::ScriptEngagementControl::AllowSafehouse);
NFS_DIAGNOSTIC_CODE(0x00605660, nfs::lua::ScriptEngagementControl::AllowSafehouse);
NFS_BIND_CODE(0x00612030, nfs::lua::ScriptEngagementControl::PerformZoneMenuAction);
NFS_DIAGNOSTIC_CODE(0x00612030, nfs::lua::ScriptEngagementControl::PerformZoneMenuAction);
