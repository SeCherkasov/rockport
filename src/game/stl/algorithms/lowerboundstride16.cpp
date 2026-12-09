#include "core/hook.h"
#include "game/sim/listener_storage.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"

namespace nfs::sweep02 {

// These compatibility entries borrow the original result/range/key cells.
// Their optional fifth comparator word is unread and remains caller-owned.
// The unrelated stride-four upper bound below retains its existing body.
__attribute__((naked)) void* LowerBoundStride16(void*, void*, void*, const void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret"
                 :: "i"(&sim::ListenerRecordRange::LowerSourceArguments));
}

__attribute__((naked)) void* UpperBoundStride16(void*, void*, void*, const void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret"
                 :: "i"(&sim::ListenerRecordRange::UpperSourceArguments));
}

__attribute__((naked)) void* LowerBoundStride4(void*, void*, void*, const void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret"
                 :: "i"(&sim::ListenerRecordRange::LowerKeyArguments));
}

void* UpperBoundStride4(void* result, void* first, void* last,
                         const void* wanted) {
    int key = *static_cast<const int*>(wanted);
    int* begin = static_cast<int*>(first);
    int* end = static_cast<int*>(last);
    int count = static_cast<int>(end - begin);
    while (count > 0) {
        int half = count >> 1;
        int* mid = begin + half;
        if (key < *mid) {
            count = half;
        } else {
            begin = mid + 1;
            count -= half + 1;
        }
    }
    *static_cast<void**>(result) = begin;
    return result;
}

}  // namespace nfs::sweep02

NFS_BIND_CODE(0x006f6a30, nfs::sweep02::LowerBoundStride16);
NFS_DIAGNOSTIC_CODE(0x006f6a30, nfs::sweep02::LowerBoundStride16);
NFS_BIND_CODE(0x006f6ae0, nfs::sweep02::UpperBoundStride16);
NFS_DIAGNOSTIC_CODE(0x006f6ae0, nfs::sweep02::UpperBoundStride16);
NFS_BIND_CODE(0x006f6a90, nfs::sweep02::LowerBoundStride4);
NFS_DIAGNOSTIC_CODE(0x006f6a90, nfs::sweep02::LowerBoundStride4);
NFS_BIND_CODE(0x006f6b40, nfs::sweep02::UpperBoundStride4);
NFS_DIAGNOSTIC_CODE(0x006f6b40, nfs::sweep02::UpperBoundStride4);
