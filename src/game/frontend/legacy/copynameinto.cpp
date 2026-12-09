#include "core/hook.h"
#include "core/original.h"

namespace nfs::str {

char* CopyN(char* dst, const char* src, unsigned count);

}  // namespace nfs::str

namespace nfs::shape18 {

// A fixed number of characters copied into a field of the object. Both the
// field and the count are the copy's own.
template <unsigned Offset, unsigned Count>
void NFS_THISCALL CopyNameInto(void* self, const char* source) {
    ::nfs::str::CopyN(
        reinterpret_cast<char*>(static_cast<unsigned char*>(self) + Offset),
        source, Count);
}

}  // namespace nfs::shape18

namespace {

NFS_BIND_CODE(0x0050e6c0, nfs::shape18::CopyNameInto<0x4cu, 0x9bu>);
NFS_DIAGNOSTIC_CODE(0x0050e6c0, nfs::shape18::CopyNameInto<0x4cu, 0x9bu>);
NFS_BIND_CODE(0x00574e30, nfs::shape18::CopyNameInto<0xe8u, 0x9bu>);
NFS_DIAGNOSTIC_CODE(0x00574e30, nfs::shape18::CopyNameInto<0xe8u, 0x9bu>);

}  // namespace
