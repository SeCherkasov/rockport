#include <string.h>
#include "core/hook.h"
#include "core/original.h"

namespace nfs::stl {

// 0x006EBC90. Fill [first, last) with the same sixteen bytes.
void FillRecords_6ebc90(unsigned* first, unsigned* last,
                        const unsigned* value) {
    while (first != last) {
        first[0] = value[0];
        first[1] = value[1];
        first[2] = value[2];
        first[3] = value[3];
        first += 4;
    }
}

// 0x006EC1E0. Copy the 0x10-byte records of [first, last) backwards, ending at
// the destination's own end. The comparison is made on the stepped pointer,
// so an empty range copies nothing and a range of one copies once.
void CopyRecordsBackward_6ec1e0(unsigned* first, unsigned* last,
                                unsigned* destinationLast) {
    while (first != last) {
        last -= 4;
        destinationLast -= 4;
        destinationLast[0] = last[0];
        destinationLast[1] = last[1];
        destinationLast[2] = last[2];
        destinationLast[3] = last[3];
    }
}

// 0x006F06E0. The same fill by count instead of by end. A null destination
// skips its store and is stepped all the same, so the walk is by address.
void FillRecordsByCount_6f06e0(unsigned destination, unsigned count,
                               const unsigned* value) {
    while (count != 0u) {
        if (destination != 0u) {
            unsigned* const slot = reinterpret_cast<unsigned*>(destination);
            slot[0] = value[0];
            slot[1] = value[1];
            slot[2] = value[2];
            slot[3] = value[3];
        }
        destination += 0x10u;
        --count;
    }
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x006ebc90, nfs::stl::FillRecords_6ebc90);
NFS_DIAGNOSTIC_CODE(0x006ebc90, nfs::stl::FillRecords_6ebc90);
NFS_BIND_CODE(0x006ec1e0, nfs::stl::CopyRecordsBackward_6ec1e0);
NFS_DIAGNOSTIC_CODE(0x006ec1e0, nfs::stl::CopyRecordsBackward_6ec1e0);
NFS_BIND_CODE(0x006f06e0, nfs::stl::FillRecordsByCount_6f06e0);
NFS_DIAGNOSTIC_CODE(0x006f06e0, nfs::stl::FillRecordsByCount_6f06e0);
