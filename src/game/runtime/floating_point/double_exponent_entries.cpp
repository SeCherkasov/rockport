#include "game/runtime/floating_point/double_exponent.h"
#include "core/hook.h"

NFS_BIND_CODE(0x007d9d20, nfs::runtime::DoubleExponent::Replace);
NFS_DIAGNOSTIC_CODE(0x007d9d20, nfs::runtime::DoubleExponent::Replace);
NFS_BIND_CODE(0x007d9df0, nfs::runtime::DoubleExponent::ClassifyBits);
NFS_DIAGNOSTIC_CODE(0x007d9df0, nfs::runtime::DoubleExponent::ClassifyBits);
NFS_BIND_CODE(0x007d9e70, nfs::runtime::DoubleExponent::Split);
NFS_DIAGNOSTIC_CODE(0x007d9e70, nfs::runtime::DoubleExponent::Split);
