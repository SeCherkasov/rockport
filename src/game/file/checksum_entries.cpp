#include "game/file/checksums.h"
#include "core/hook.h"
namespace nfs::file {
unsigned Crc_7f1042(const unsigned char* data, int bytes, unsigned seed) {
    return FileChecksums::Accumulate(data, bytes, seed);
}
}
namespace nfs::sweep53 {
int Crc32_7f0fea(const void* data, int bytes) { return file::FileChecksums::Directory(data, bytes); }
}
NFS_BIND_CODE(0x007f1042, nfs::file::Crc_7f1042);
NFS_DIAGNOSTIC_CODE(0x007f1042, nfs::file::Crc_7f1042);
NFS_BIND_CODE(0x007f0fea, nfs::sweep53::Crc32_7f0fea);
NFS_DIAGNOSTIC_CODE(0x007f0fea, nfs::sweep53::Crc32_7f0fea);
