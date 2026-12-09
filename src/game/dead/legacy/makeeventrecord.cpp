#include "core/hook.h"

namespace nfs::dead {

// 0x004613B0. Two wide strings laid one after the other into the destination.
void ConcatWide(unsigned short* destination, const unsigned short* head,
                const unsigned short* tail) {
    unsigned length = 0;
    while (*head != 0) destination[length++] = *head++;
    while (*tail != 0) destination[length++] = *tail++;
    destination[length] = 0;
}

}  // namespace nfs::dead

NFS_BIND_CODE(0x004613b0, nfs::dead::ConcatWide);
NFS_DIAGNOSTIC_CODE(0x004613b0, nfs::dead::ConcatWide);
