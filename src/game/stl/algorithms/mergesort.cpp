#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// MergeSort, zBWare.obj.

namespace nfs::stl {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x0045D490, 339 bytes: thiscall on a list sentinel (next +0x0, prev +0x4),
// `ret 0x4`: a cdecl comparison answering an int. Merge-sorts the list in
// place, bottom up, in runs that double each pass.
//
// The nodes are first closed into a ring without the sentinel. Each pass
// walks the ring from its current first node, which is also where a walk
// stops: two runs of the current size are merged, the node of the first run
// being taken when the comparison of (first-run node, second-run node) is
// above zero -- the reverse of the usual sense, kept as it is -- and the
// second-run node otherwise; a run that is used up gives way to the other.
// A pass that merged only once ends it, and the ring is hung back on the
// sentinel.
void NFS_THISCALL MergeSort_45d490(void* self, int (*order)(void*, void*)) {
    void* first = At<void*>(self, 0x0);
    if (first == self)
        return;
    At<void*>(first, 0x4) = At<void*>(self, 0x4);
    At<void*>(At<void*>(self, 0x4), 0x0) = first;
    int size = 1;
    void* tail;
    for (;;) {
        void* p = first;
        void* const stop = first;
        void* list = nullptr;
        tail = nullptr;
        int merges = 0;
        while (p != nullptr) {
            ++merges;
            void* q = p;
            int psize = 0;
            for (int i = 0; i < size; ++i) {
                q = At<void*>(q, 0x0);
                ++psize;
                if (q == stop) {
                    q = nullptr;
                    break;
                }
                if (q == nullptr)
                    break;
            }
            int qsize = size;
            for (;;) {
                void* taken;
                if (psize <= 0) {
                    if (qsize <= 0 || q == nullptr)
                        break;
                    taken = q;
                    q = At<void*>(q, 0x0);
                    --qsize;
                    if (q == stop)
                        q = nullptr;
                } else if (qsize != 0 && q != nullptr && order(p, q) <= 0) {
                    taken = q;
                    q = At<void*>(q, 0x0);
                    --qsize;
                    if (q == stop)
                        q = nullptr;
                } else {
                    taken = p;
                    p = At<void*>(p, 0x0);
                    --psize;
                    if (p == stop)
                        p = nullptr;
                }
                if (tail != nullptr) {
                    At<void*>(tail, 0x0) = taken;
                    At<void*>(taken, 0x4) = tail;
                } else {
                    At<void*>(taken, 0x4) = nullptr;
                    list = taken;
                }
                tail = taken;
            }
            p = q;
        }
        At<void*>(tail, 0x0) = list;
        At<void*>(list, 0x4) = tail;
        first = list;
        if (merges <= 1)
            break;
        size *= 2;
    }
    At<void*>(first, 0x4) = self;
    At<void*>(self, 0x0) = first;
    At<void*>(self, 0x4) = tail;
    At<void*>(tail, 0x0) = self;
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x0045d490, nfs::stl::MergeSort_45d490);
NFS_DIAGNOSTIC_CODE(0x0045d490, nfs::stl::MergeSort_45d490);
