#include "game/lua/memory/closure.h"
#include "core/hook.h"

// The canonical physical entries consume the original cdecl argument cells.
// These addresses formerly reached the same entries through redundant JMPs.
NFS_BIND_CODE(0x0060b990, nfs::lua::LuaClosure::Create);
NFS_DIAGNOSTIC_CODE(0x0060b990, nfs::lua::LuaClosure::Create);
NFS_BIND_CODE(0x0060b190, nfs::lua::NativeClosure::PushUpvalues);
NFS_DIAGNOSTIC_CODE(0x0060b190, nfs::lua::NativeClosure::PushUpvalues);

// Identical cdecl allocation/push packets formerly reached through single JMPs.
NFS_BIND_CODE(0x00615230, nfs::lua::NativeClosure::Create);
NFS_DIAGNOSTIC_CODE(0x00615230, nfs::lua::NativeClosure::Create);
NFS_BIND_CODE(0x00618e90, nfs::lua::NativeClosure::Push);
NFS_DIAGNOSTIC_CODE(0x00618e90, nfs::lua::NativeClosure::Push);
