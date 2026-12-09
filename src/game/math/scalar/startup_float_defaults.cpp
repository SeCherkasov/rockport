#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/math/scalar/startup_float_defaults.h"

#include "core/opaque.h"
#include "core/original.h"
#include "game/runtime/exit_registry.h"
#include "game/audio/curves/envelope_profiles.h"
#include "game/input/original_data/objects.h"
#include "game/runtime/original_data/objects.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::math {
namespace {

bool IsNearZero(const double& value) {
    const float& limit = *OpaqueAt<const float>(NFS_AT(sharedAudioAndMathFloat1eMinus6));
    unsigned char below;
    // The startup callbacks use a quiet status-word read after ordered FCOMP.
    // A below result is the odd-parity case of TEST AH,5; NaNs skip the store.
    asm volatile("fldl %1\n\tfabs\n\tfcomps %2\n\tfnstsw %%ax\n\t"
                 "testb $5, %%ah\n\tsetnp %0"
                 : "=q"(below) : "m"(value), "m"(limit) : "eax", "cc", "st", "memory");
    return below != 0;
}

// Each original startup slot registers its own exit callback, even though
// all three callbacks return immediately.
[[gnu::no_icf]] void FinishFloatDefault4500() {}
[[gnu::no_icf]] void FinishFloatDefault100() {}
[[gnu::no_icf]] void FinishAudioRedlineBound() {}

}  // namespace

// 0x00885640: table slot at 0x008EA268; its exit callback was 0x0088E150.
void StartupFloatDefaults::InitializeFloatDefault4500() {
    if (IsNearZero(*OpaqueAt<const double>(NFS_AT(rdata_00897A30)))) {
        *OpaqueAt<volatile float>(NFS_AT(data_008EEAC0)) = 4500.0f;
    }
    runtime::ExitRegistry::RegisterAtExit(FinishFloatDefault4500);
}

// 0x00885670: table slot at 0x008EA26C; its exit callback was 0x0088E160.
void StartupFloatDefaults::InitializeFloatDefault100() {
    if (IsNearZero(*OpaqueAt<const double>(NFS_AT(rdata_00897A38)))) {
        *OpaqueAt<volatile float>(NFS_AT(data_008EEADC)) = 100.0f;
    }
    runtime::ExitRegistry::RegisterAtExit(FinishFloatDefault100);
}

// 0x008858A0: table slot at 0x008EA450; its exit callback was 0x0088E120.
void StartupFloatDefaults::InitializeAudioRedlineBound() {
    if (IsNearZero(*OpaqueAt<const double>(NFS_AT(rdata_00897A40)))) {
        static_cast<volatile audio::RangeCurve&>(audio::EngineRedlineCurve()).inputEnd = 0x1.400004p+2f;
    }
    runtime::ExitRegistry::RegisterAtExit(FinishAudioRedlineBound);
}

}  // namespace nfs::math
