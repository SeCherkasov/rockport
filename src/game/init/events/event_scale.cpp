#include "game/init/events/event_scale.h"
#include "game/math/precision_arithmetic.h"
#include "core/original_data/copy.h"
#include "core/hook.h"

namespace nfs::init {
NFS_COPY_RDATA(0x008A7A68)
const float NFS_COPY_NAME(eventScaleFactor) = 35.294117f;
// Keep the original scalar's external label and subsection on i686.
NFS_COPY_ALIAS(rdata_008A7A68, eventScaleFactor, 0);

#if defined(__i386__)
// Preserve FLD(argument) before FMUL(constant), including an unmasked invalid.
__attribute__((naked)) math::Calculation NFS_STDCALL Scale_628e00(float) {
    asm volatile("flds 4(%esp)\n\tfmuls eventScaleFactor\n\tret $4\n\t");
    __builtin_unreachable();
}
#else
math::Calculation NFS_STDCALL Scale_628e00(float value) {
    return math::WithPrecision([&]<class Real>() -> math::Calculation {
        const volatile float& factor = eventScaleFactor;
        return math::RoundCalculation<Real>(math::Calculation(value) * factor);
    });
}
#endif
}
NFS_BIND_CODE(0x00628e00, nfs::init::Scale_628e00);
NFS_DIAGNOSTIC_CODE(0x00628e00, nfs::init::Scale_628e00);
