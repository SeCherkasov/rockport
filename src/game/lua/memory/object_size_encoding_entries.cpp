#include "game/lua/memory/object_size_encoding.h"
#include "core/hook.h"

NFS_BIND_CODE(0x006074a0, nfs::lua::ObjectSizeEncoding::Pack);
NFS_DIAGNOSTIC_CODE(0x006074a0, nfs::lua::ObjectSizeEncoding::Pack);
NFS_BIND_CODE(0x006074c0, nfs::lua::ObjectSizeEncoding::FloorLog2);
NFS_DIAGNOSTIC_CODE(0x006074c0, nfs::lua::ObjectSizeEncoding::FloorLog2);
