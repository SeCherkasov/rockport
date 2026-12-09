#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// ReadOrSumColumn, zGameplay.obj.

namespace nfs::frontend {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) + offset);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

}  // namespace

// 0x005DC280. One reading of the sixteen-wide table at +0x19BC, or the sum of
// column `column` down to row `last` -- the sum stopping, and answering zero,
// at the first row whose reading is not above zero.
long double NFS_THISCALL ReadOrSumColumn(void* self, int last, int column,
                                         bool accumulate) {
    if (!accumulate) {
        return At<float>(self, 0x19bcu + (last * 0x10 + column) * 4u);
    }
    if (last < 0) {
        return Constant(NFS_AT(sharedFloatZero));
    }
    long double total = Constant(NFS_AT(sharedFloatZero));
    const char* cell =
        reinterpret_cast<const char*>(self) + 0x19bcu + column * 4u;
    for (int row = 0; row <= last; ++row) {
        const float reading = *reinterpret_cast<const float*>(cell);
        if (!(reading > Constant(NFS_AT(sharedFloatZero)))) {
            return Constant(NFS_AT(sharedFloatZero));
        }
        total += reading;
        cell += 0x40;
    }
    return total;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005dc280, nfs::frontend::ReadOrSumColumn);
NFS_DIAGNOSTIC_CODE(0x005dc280, nfs::frontend::ReadOrSumColumn);
