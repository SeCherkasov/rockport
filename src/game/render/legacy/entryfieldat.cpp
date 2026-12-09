#include "game/math/scalar/integer_conversion.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Bodies of zEcstasy.obj that have no file of their own yet.

namespace nfs::render {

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

// 0x004FD030. The second word of the entry standing at the given index in the
// run the object at +0x14 holds at +0x74, eight bytes to the entry, and
// nothing once the index has reached the count at +0x18. The comparison is
// signed.
unsigned NFS_THISCALL EntryFieldAt_4fd030(const void* self, int index) {
    if (index >= At<int>(self, 0x18)) {
        return 0u;
    }
    const void* const run = At<const void*>(At<const void*>(self, 0x14), 0x74);
    return At<unsigned>(run, static_cast<unsigned>(index) * 8u + 0x4u);
}
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace


// 0x004FD2C0, 65 bytes. Fractional phase: with kind 0 the constant at
// 0x00890968 is answered. Otherwise x is value * scale, where with kind 2
// the value is first cut to a whole number of periods (value / period,
// truncated by _ftol 0x007C4B80); the answer is x less its truncation
// (`fisub`), left wide in st(0). Stdcall, `ret 0x10`.
long double NFS_STDCALL Phase_4fd2c0(float value, float scale, int kind,
                                     float period) {
    if (kind == 0) {
        return NFS_OBJ(sharedFloatZero);
    }
    long double x;
    if (kind == 2) {
        x = static_cast<long double>(::nfs::math::IntegerConversion::ToInt32(
                static_cast<long double>(value) / period)) * scale;
    } else {
        x = static_cast<long double>(value) * scale;
    }
    return x - ::nfs::math::IntegerConversion::ToInt32(x);
}

}  // namespace nfs::render

NFS_BIND_CODE(0x004fd030, nfs::render::EntryFieldAt_4fd030);
NFS_DIAGNOSTIC_CODE(0x004fd030, nfs::render::EntryFieldAt_4fd030);
NFS_BIND_CODE(0x004fd2c0, nfs::render::Phase_4fd2c0);
NFS_DIAGNOSTIC_CODE(0x004fd2c0, nfs::render::Phase_4fd2c0);
