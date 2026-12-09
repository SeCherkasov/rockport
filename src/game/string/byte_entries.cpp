#include "game/string/byte_string.h"
#include "core/hook.h"

NFS_BIND_CODE(0x007d1120, ::nfs::str::bytes::Compare);
NFS_DIAGNOSTIC_CODE(0x007d1120, ::nfs::str::bytes::Compare);
NFS_BIND_CODE(0x007c9470, ::nfs::str::bytes::ComparePrefix);
NFS_DIAGNOSTIC_CODE(0x007c9470, ::nfs::str::bytes::ComparePrefix);
NFS_BIND_CODE(0x007e6380, ::nfs::str::bytes::CompareAsciiNoCase);
NFS_DIAGNOSTIC_CODE(0x007e6380, ::nfs::str::bytes::CompareAsciiNoCase);
NFS_BIND_CODE(0x007e7460, ::nfs::str::bytes::CompareAsciiNoCasePrefix);
NFS_DIAGNOSTIC_CODE(0x007e7460, ::nfs::str::bytes::CompareAsciiNoCasePrefix);
NFS_BIND_CODE(0x007c97c0, ::nfs::str::bytes::Find);
NFS_DIAGNOSTIC_CODE(0x007c97c0, ::nfs::str::bytes::Find);
NFS_BIND_CODE(0x007cacc0, ::nfs::str::bytes::AppendBounded);
NFS_DIAGNOSTIC_CODE(0x007cacc0, ::nfs::str::bytes::AppendBounded);
NFS_BIND_CODE(0x007cae00, ::nfs::str::bytes::SpanUntilAny);
NFS_DIAGNOSTIC_CODE(0x007cae00, ::nfs::str::bytes::SpanUntilAny);

NFS_BIND_CODE(0x007d0bd0, ::nfs::str::bytes::Copy);
NFS_DIAGNOSTIC_CODE(0x007d0bd0, ::nfs::str::bytes::Copy);
NFS_BIND_CODE(0x007d0be0, ::nfs::str::bytes::Append);
NFS_DIAGNOSTIC_CODE(0x007d0be0, ::nfs::str::bytes::Append);
NFS_BIND_CODE(0x007d0cd0, ::nfs::str::bytes::Length);
NFS_DIAGNOSTIC_CODE(0x007d0cd0, ::nfs::str::bytes::Length);

NFS_BIND_CODE(0x007d4600, nfs::str::bytes::LengthBounded);
NFS_DIAGNOSTIC_CODE(0x007d4600, nfs::str::bytes::LengthBounded);
NFS_BIND_CODE(0x007db390, nfs::str::bytes::LengthBounded);
NFS_DIAGNOSTIC_CODE(0x007db390, nfs::str::bytes::LengthBounded);

// Same cdecl byte-order/sign contract as the maintained Compare operation.
NFS_BIND_CODE(0x007fc691, nfs::str::bytes::Compare);
NFS_DIAGNOSTIC_CODE(0x007fc691, nfs::str::bytes::Compare);
