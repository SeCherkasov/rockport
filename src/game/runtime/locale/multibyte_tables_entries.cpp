#include "game/runtime/locale/multibyte_tables.h"
#include "core/hook.h"

NFS_BIND_CODE(0x007dd840, nfs::runtime::MultibyteTables::ResetSingleByte);
NFS_DIAGNOSTIC_CODE(0x007dd840, nfs::runtime::MultibyteTables::ResetSingleByte);
NFS_BIND_CODE(0x007ddc00, nfs::runtime::MultibyteTables::InitializeDefault);
NFS_DIAGNOSTIC_CODE(0x007ddc00, nfs::runtime::MultibyteTables::InitializeDefault);
