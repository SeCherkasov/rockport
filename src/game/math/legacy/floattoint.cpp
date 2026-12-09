#if defined(__x86_64__)
#include "game/math/scalar/integer_conversion.h"
namespace nfs::math {
int ToInt_469310(float value) { return IntegerConversion::ToInt32FromFloat(value); }
}
#else
#include "game/math/scalar/integer_conversion.h"
#include "core/hook.h"
#include "core/x87.h"

namespace nfs::math {

// 0x00469310, 9 bytes. `fld dword [esp+4]; jmp 0x007C4B80`: the float
// argument through the CRT's _ftol, which chops toward zero whatever the
// rounding mode. cdecl, one word; the answer is _ftol's eax. No caller in
// the image.
int ToInt_469310(float value) {
    return ::nfs::math::IntegerConversion::ToInt32(static_cast<long double>(value));
}

}  // namespace nfs::math

NFS_BIND_CODE(0x00469310, nfs::math::ToInt_469310);
NFS_DIAGNOSTIC_CODE(0x00469310, nfs::math::ToInt_469310);

#endif
