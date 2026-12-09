#include "game/lua/bindings/script_trigger_placement.h"
#include "core/hook.h"

NFS_BIND_CODE(0x00611570, nfs::lua::ScriptTriggerPlacement::WarpPlayer);
NFS_DIAGNOSTIC_CODE(0x00611570, nfs::lua::ScriptTriggerPlacement::WarpPlayer);
NFS_BIND_CODE(0x0060d820, nfs::lua::ScriptTriggerPlacement::PlaceOnLanes);
NFS_DIAGNOSTIC_CODE(0x0060d820, nfs::lua::ScriptTriggerPlacement::PlaceOnLanes);
