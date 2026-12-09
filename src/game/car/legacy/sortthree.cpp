#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// SortThree, zPhysicsBehaviors.obj.

namespace nfs::car {
namespace {
inline void CopyWords(void* to, const void* from, unsigned words) {
    void* destination = to;
    const void* source = from;
    unsigned left = words;
    __asm__ volatile("rep movsl"
                     : "+D"(destination), "+S"(source), "+c"(left)
                     :
                     : "memory");
}

// One record: twelve words through a scratch copy, which is exactly the three
// `rep movsd` runs the original writes.
inline void SwapRecords(void* left, void* right) {
    alignas(4) unsigned char scratch[48];
    CopyWords(scratch, left, 12u);
    CopyWords(left, right, 12u);
    CopyWords(right, scratch, 12u);
}

inline float Key(const void* record) {
    return *reinterpret_cast<const float*>(
        static_cast<const unsigned char*>(record) + 0x1c);
}

}  // namespace

// 0x006A6B40. Three records put in falling order of their key: first the
// middle against the front, then the back against the middle, then the middle
// against the front again.
//
// A swap happens only on a strictly greater key. Equality leaves the pair
// alone, and so does a key that is not a number -- the original's
// `test ah,0x41` catches C3 and C0 together, and `>` is false for both.
void SortThree_6a6b40(void* front, void* middle, void* back) {
    if (Key(middle) > Key(front)) {
        SwapRecords(middle, front);
    }
    if (Key(back) > Key(middle)) {
        SwapRecords(back, middle);
    }
    if (Key(middle) > Key(front)) {
        SwapRecords(middle, front);
    }
}

}  // namespace nfs::car

NFS_BIND_CODE(0x006a6b40, nfs::car::SortThree_6a6b40);
NFS_DIAGNOSTIC_CODE(0x006a6b40, nfs::car::SortThree_6a6b40);
