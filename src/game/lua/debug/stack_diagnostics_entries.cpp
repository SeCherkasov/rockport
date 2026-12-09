#include "game/lua/debug/stack_diagnostics.h"
#include "core/hook.h"

NFS_BIND_CODE(0x006182f0, nfs::lua::StackDiagnostics::Describe);
NFS_DIAGNOSTIC_CODE(0x006182f0, nfs::lua::StackDiagnostics::Describe);
NFS_BIND_CODE(0x006158a0, nfs::lua::StackDiagnostics::Where);
NFS_DIAGNOSTIC_CODE(0x006158a0, nfs::lua::StackDiagnostics::Where);
NFS_BIND_CODE(0x0061b960, nfs::lua::StackDiagnostics::DescribeAndReturnNull);
NFS_DIAGNOSTIC_CODE(0x0061b960, nfs::lua::StackDiagnostics::DescribeAndReturnNull);
