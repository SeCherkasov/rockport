#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// UpperBoundByWeight, zWorld2.obj.

namespace nfs::stl {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) + offset);
}

}  // namespace

// 0x0077CB70. `std::upper_bound` over 0x28-byte elements ordered by the float
// at +0x24. The key is read out of the probe element again on every step,
// exactly as the original re-loads it at 0x0077CB96; the comparison takes C0
// and C2 and leaves on parity, so an incomparable pair walks right along with
// a greater one.
void UpperBoundByWeight_77cb70(char** out, char* first, char* last, const void* probe) {
    int count = static_cast<int>((last - first) / 0x28);
    while (count > 0) {
        const int half = count / 2;
        char* const middle = first + half * 0x28;
        if (At<const float>(probe, 0x24) < At<const float>(middle, 0x24)) {
            count = half;
        } else {
            first = middle + 0x28;
            count -= half + 1;
        }
    }
    *out = first;
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x0077cb70, nfs::stl::UpperBoundByWeight_77cb70);
NFS_DIAGNOSTIC_CODE(0x0077cb70, nfs::stl::UpperBoundByWeight_77cb70);
