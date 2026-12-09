#if defined(__x86_64__)
#include "game/math/legacy/rawmath.h"
#include "game/math/native_transcendentals.h"
namespace nfs::math {
Calculation SquareRootRaw(float value) {
    return ::nfs::math::WithPrecision([&]<class Real>() -> Calculation {
        return static_cast<Real>(::nfs::SquareRoot(value));
    });
}
}
#else
#include "core/hook.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"
#include "core/original_data/shared/objects.h"

// Two functions that are a single x87 instruction each, and are worth having
// exactly because of it: between them they carry two hundred and twenty call
// sites, and both are small enough that a wrong transcription would be visible
// only as a number quietly off in the last bits.

namespace nfs::math {

// fld [esp+4]; fsqrt; ret.
//
// Written as inline assembly and not as sqrtf: the library function checks its
// argument, sets errno on a negative one and may take a different path for
// subnormals. The original does none of that — a negative argument comes back
// as the indefinite NaN the hardware produces, and that is the answer callers
// see.
long double SquareRootRaw(float value) {
    long double result;
    __asm__("fsqrt" : "=t"(result) : "0"(value));
    return result;
}


}  // namespace nfs::math

NFS_BIND_CODE(0x004010d0, nfs::math::SquareRootRaw);
NFS_DIAGNOSTIC_CODE(0x004010d0, nfs::math::SquareRootRaw);
NFS_BIND_CODE(0x004020c0, nfs::math::SquareRootRaw);
NFS_DIAGNOSTIC_CODE(0x004020c0, nfs::math::SquareRootRaw);
NFS_BIND_CODE(0x004692d0, nfs::math::SquareRootRaw);
NFS_DIAGNOSTIC_CODE(0x004692d0, nfs::math::SquareRootRaw);
NFS_BIND_CODE(0x0048d210, nfs::math::SquareRootRaw);
NFS_DIAGNOSTIC_CODE(0x0048d210, nfs::math::SquareRootRaw);
NFS_BIND_CODE(0x0048d710, nfs::math::SquareRootRaw);
NFS_DIAGNOSTIC_CODE(0x0048d710, nfs::math::SquareRootRaw);
NFS_BIND_CODE(0x005b0f70, nfs::math::SquareRootRaw);
NFS_DIAGNOSTIC_CODE(0x005b0f70, nfs::math::SquareRootRaw);
NFS_BIND_CODE(0x005c5e80, nfs::math::SquareRootRaw);
NFS_DIAGNOSTIC_CODE(0x005c5e80, nfs::math::SquareRootRaw);

#endif
