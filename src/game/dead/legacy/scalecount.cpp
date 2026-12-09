#include "core/hook.h"
#include "core/original.h"
#include "game/init/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::dead {

namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x00654000. Ticks scaled by the constant at 0x008A8AE4. `fild` produces the
// value at the register stack's full width and `fmul` leaves it there, so the
// answer is wide: declaring `float` would ask GCC for a rounding the original
// never performs.
long double ScaleCount_654000(int count) {
    return static_cast<long double>(count) * Global<const float>(NFS_AT(rdata_008A8AE4));
}

}  // namespace nfs::dead

NFS_BIND_CODE(0x00654000, nfs::dead::ScaleCount_654000);
NFS_DIAGNOSTIC_CODE(0x00654000, nfs::dead::ScaleCount_654000);
