#include "game/runtime/floating_point/double_sign.h"
#include "core/hook.h"

NFS_BIND_CODE(0x007c9cb0, nfs::runtime::DoubleSign::Copy);
NFS_DIAGNOSTIC_CODE(0x007c9cb0, nfs::runtime::DoubleSign::Copy);
NFS_BIND_CODE(0x007c9ce0, nfs::runtime::DoubleSign::Flip);
NFS_DIAGNOSTIC_CODE(0x007c9ce0, nfs::runtime::DoubleSign::Flip);
