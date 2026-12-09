#include "core/hook.h"
#include "core/original.h"

namespace nfs::shape2 {

// fill [first,last) with copies of a Count-word block
template <unsigned Count>
void FillBlocks(unsigned* first, unsigned* last, const unsigned* from) {
    while (first != last) {
        for (unsigned i = 0; i < Count; ++i) {
            first[i] = from[i];
        }
        first += Count;
    }
}

}  // namespace nfs::shape2

namespace {

NFS_BIND_CODE(0x0040e7e0, nfs::shape2::FillBlocks<0x8u>);
NFS_DIAGNOSTIC_CODE(0x0040e7e0, nfs::shape2::FillBlocks<0x8u>);
NFS_BIND_CODE(0x00703610, nfs::shape2::FillBlocks<0xbu>);
NFS_DIAGNOSTIC_CODE(0x00703610, nfs::shape2::FillBlocks<0xbu>);
NFS_BIND_CODE(0x0076bbd0, nfs::shape2::FillBlocks<0xau>);
NFS_DIAGNOSTIC_CODE(0x0076bbd0, nfs::shape2::FillBlocks<0xau>);
NFS_BIND_CODE(0x0076bc70, nfs::shape2::FillBlocks<0xcu>);
NFS_DIAGNOSTIC_CODE(0x0076bc70, nfs::shape2::FillBlocks<0xcu>);

}  // namespace
