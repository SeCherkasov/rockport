#include "game/lua/state/thread_lifecycle.h"
#include "core/hook.h"

NFS_BIND_CODE(0x00613bb0, nfs::lua::ThreadLifecycle::Create);
NFS_DIAGNOSTIC_CODE(0x00613bb0, nfs::lua::ThreadLifecycle::Create);
NFS_BIND_CODE(0x00615720, nfs::lua::ThreadLifecycle::Close);
NFS_DIAGNOSTIC_CODE(0x00615720, nfs::lua::ThreadLifecycle::Close);
