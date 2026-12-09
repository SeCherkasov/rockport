#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/race/status/race_status.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::race {
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
template<class T> const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) + offset);
}
float Constant(unsigned address) { return *reinterpret_cast<const float*>(address); }
}
void RaceStatus::ReadCatchUpInput() {
    const void* const device = At<const void*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10);
    const float reading =
        static_cast<float>(At<short>(device, 0xb8)) * Constant(NFS_AT_INT(sharedSigned16NormalizationScale));

    if (!(reading > Constant(NFS_AT_INT(earlySharedFloatNegativeOne)))) {
        catchUp.input = Constant(NFS_AT_INT(earlySharedFloatNegativeOne));
        return;
    }
    if (Constant(NFS_AT_INT(sharedUnitAndBaseInterface)) < reading) {
        catchUp.input = Constant(NFS_AT_INT(sharedUnitAndBaseInterface));
        return;
    }
    catchUp.input = reading;
}
}  // namespace nfs::race
