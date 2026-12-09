#include "game/lua/strings/interned_string.h"
#include "core/hook.h"

NFS_BIND_CODE(0x00613cc0, nfs::lua::InternedStringTable::Resize);
NFS_DIAGNOSTIC_CODE(0x00613cc0, nfs::lua::InternedStringTable::Resize);
NFS_BIND_CODE(0x00613eb0, nfs::lua::InternedString::Intern);
NFS_DIAGNOSTIC_CODE(0x00613eb0, nfs::lua::InternedString::Intern);

NFS_BIND_CODE(0x00613dc0, nfs::lua::InternedString::Allocate);
NFS_DIAGNOSTIC_CODE(0x00613dc0, nfs::lua::InternedString::Allocate);
