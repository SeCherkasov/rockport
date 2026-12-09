#include "game/file/filesystem/file_driver.h"
#include "core/hook.h"

namespace nfs::file {

// Default driver table 8C1FB4: Open, Close, Read, Seek and Size.
int NFS_THISCALL FileDriver::RefuseOpen(FileDriver*, const char*, unsigned, int*) {
    return -1;
}

void NFS_THISCALL FileDriver::IgnoreClose(FileDriver*, int) {}

unsigned NFS_THISCALL FileDriver::ZeroTransfer(
    FileDriver*, int, void*, unsigned, void*, int) {
    return 0;
}

unsigned long long NFS_THISCALL FileDriver::ZeroSeek(
    FileDriver*, int, unsigned, unsigned, int, void*, int) {
    return 0;
}

unsigned long long NFS_THISCALL FileDriver::ZeroSize(FileDriver*, int) {
    return 0;
}

} // namespace nfs::file

NFS_BIND_CODE(0x007ee2e4, nfs::file::FileDriver::RefuseOpen);
NFS_DIAGNOSTIC_CODE(0x007ee2e4, nfs::file::FileDriver::RefuseOpen);
NFS_BIND_ENTRY(0x007ee2ea, nfs::file::FileDriver::IgnoreClose);
NFS_BIND_CODE(0x007ee2ed, nfs::file::FileDriver::ZeroTransfer);
NFS_DIAGNOSTIC_CODE(0x007ee2ed, nfs::file::FileDriver::ZeroTransfer);
NFS_BIND_CODE(0x007ee2f2, nfs::file::FileDriver::ZeroSeek);
NFS_DIAGNOSTIC_CODE(0x007ee2f2, nfs::file::FileDriver::ZeroSeek);
NFS_BIND_CODE(0x007ee2f9, nfs::file::FileDriver::ZeroSize);
NFS_DIAGNOSTIC_CODE(0x007ee2f9, nfs::file::FileDriver::ZeroSize);
