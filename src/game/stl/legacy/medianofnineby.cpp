#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::car {
}  // namespace nfs::car



// MedianOfNineBy, zPhysics.obj.

namespace nfs::stl {
namespace {
// 0x00676A60: three records of twenty-four bytes put in order by a callback.
using SortThreeByFn = void(void*, void*, void*, void*);

}  // namespace

// 0x0067B060. The ninther over twenty-four byte records, ordered by the
// callback in the fourth argument.
//
// Below forty-one records the three given pointers are ordered directly.
// Above it the range is cut into eight and three groups of three are ordered
// -- around the front, around the middle and around the back -- and then the
// three middles of those groups are ordered against each other.
void MedianOfNineBy_67b060(void* first, void* middle, void* last,
                           void* compare) {
    unsigned char* const front = static_cast<unsigned char*>(first);
    unsigned char* const centre = static_cast<unsigned char*>(middle);
    unsigned char* const back = static_cast<unsigned char*>(last);

    const int count = static_cast<int>(back - front) / 24;
    if (count <= 0x28) {
        ::nfs::CodeAt<SortThreeByFn>(0x00676a60u)(front, centre, back, compare);
        return;
    }

    const int step = (count + 1) / 8;
    const int one = step * 24;
    const int two = step * 48;

    ::nfs::CodeAt<SortThreeByFn>(0x00676a60u)(front, front + one, front + two,
                                              compare);
    ::nfs::CodeAt<SortThreeByFn>(0x00676a60u)(centre - one, centre, centre + one,
                                              compare);
    ::nfs::CodeAt<SortThreeByFn>(0x00676a60u)(back - two, back - one, back,
                                              compare);
    ::nfs::CodeAt<SortThreeByFn>(0x00676a60u)(front + one, centre, back - one,
                                              compare);
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x0067b060, nfs::stl::MedianOfNineBy_67b060);
NFS_DIAGNOSTIC_CODE(0x0067b060, nfs::stl::MedianOfNineBy_67b060);
