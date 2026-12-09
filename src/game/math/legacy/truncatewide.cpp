#if defined(__x86_64__)
#include "game/math/scalar/integer_conversion.h"
namespace nfs::math {
// The truncating instruction preserves the original integer-indefinite result.
long long TruncateWide_469250(float value) { return IntegerConversion::ToInt64(static_cast<Calculation>(value)); }
}
#else
#include "core/hook.h"

namespace nfs::math {

// 0x00469250, 9 bytes. `fld DWORD PTR [esp+0x4]; jmp 0x007C4B80`: the float
// argument handed to _ftol, whose answer is the whole 64-bit fistp result in
// edx:eax, truncated toward zero. A 64-bit C conversion is the same
// operation, including the integer indefinite for out-of-range values.
// Nothing in the image calls it. cdecl, bare `ret` (the one in _ftol).
long long TruncateWide_469250(float value) {
    return static_cast<long long>(value);
}

}  // namespace nfs::math

NFS_BIND_CODE(0x00469250, nfs::math::TruncateWide_469250);
NFS_DIAGNOSTIC_CODE(0x00469250, nfs::math::TruncateWide_469250);

#endif
