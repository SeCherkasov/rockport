#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep01 {
}  // namespace nfs::sweep01



// AdjustHeap, zPhysicsBehaviors.obj.

namespace nfs::car {

// A record of the sort at 0x006A6C00: forty-eight bytes with a float key at
// +0x1C. Named rather than anonymous so that it can stand in the signature of
// a replacement.
struct Record48 {
    unsigned char bytes[48];
};

namespace {
inline float Key(const void* record) {
    return *reinterpret_cast<const float*>(
        static_cast<const unsigned char*>(record) + 0x1c);
}

inline void CopyWords(void* to, const void* from, unsigned words) {
    void* destination = to;
    const void* source = from;
    unsigned left = words;
    __asm__ volatile("rep movsl"
                     : "+D"(destination), "+S"(source), "+c"(left)
                     :
                     : "memory");
}

// 0x00695EE0: the held record pushed back up from a hole.
using PushHeapFn = void(void*, int, int, Record48);

}  // namespace

// 0x006A6C00. The hole walked down the heap.
//
// At every step the two children of the hole are compared and the one with the
// smaller key wins -- the order this heap keeps is the falling one, so the
// smaller key is the greater element. The winner moves up into the hole and
// the hole moves down. When the walk stops on a node with only a left child,
// that last child moves up too.
//
// Whether the child taken is the right one or its neighbour is decided by a
// strictly greater key: equality and anything unordered leave the right one
// standing, which is what the original's `test ah,0x41` says.
void AdjustHeap_6a6c00(void* base, int hole, int length, Record48 held) {
    unsigned char* const first = static_cast<unsigned char*>(base);
    const int top = hole;

    int child = 2 * hole + 2;
    while (child < length) {
        if (Key(first + child * 48) > Key(first + (child - 1) * 48)) {
            --child;
        }
        CopyWords(first + hole * 48, first + child * 48, 12u);
        hole = child;
        child = 2 * child + 2;
    }

    if (child == length) {
        CopyWords(first + hole * 48, first + (length - 1) * 48, 12u);
        hole = length - 1;
    }

    ::nfs::CodeAt<PushHeapFn>(0x00695ee0u)(first, hole, top, held);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x006a6c00, nfs::car::AdjustHeap_6a6c00);
NFS_DIAGNOSTIC_CODE(0x006a6c00, nfs::car::AdjustHeap_6a6c00);
