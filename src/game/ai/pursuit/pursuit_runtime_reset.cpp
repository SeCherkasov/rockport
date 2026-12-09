#include "game/time/published_clock_ticks.h"
#include "game/ai/pursuit/aivehiclepursuit.h"
#include "game/math/vectors/vector_constants.h"

#include "core/hook.h"
#include "core/opaque.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai {
namespace {

using ResetWord = unsigned __attribute__((may_alias));

void StoreResetBits(void* field, unsigned bits) {
    *static_cast<volatile ResetWord*>(field) = bits;
}


}  // namespace

// Whole 0x416AF0: base reset, then the pursuit state in native store order.
void AIVehiclePursuit::ResetRuntimeState() {
    base.base.ResetRuntimeState();

    auto& state = *static_cast<volatile AIVehiclePursuit*>(this);
    state.field_760 = 0;
    state.field_761 = 0;
    state.field_762 = 0;
    state.field_763 = 0;
    state.field_778 = 0;
    state.field_779 = 0;

    state.field_77c = ::nfs::math::vectorConstants.ReadZeroVectorBits(0);
    state.field_780 = ::nfs::math::vectorConstants.ReadZeroVectorBits(1);
    // Native holds the last seed across the three intervening stores.
    const unsigned lastSeed = ::nfs::math::vectorConstants.ReadZeroVectorBits(2);
    state.field_77a = 0;
    StoreResetBits(&field_798, 0x42c60000u);
    StoreResetBits(pad_79c, 0x3e800000u);
    state.field_784 = lastSeed;

    // One shared load, then three descending stores of the same raw word.
    const int stamp = *OpaqueAt<const volatile int>(NFS_AT(publishedWorldClockTicks));
    state.sirenSpeechStamp = stamp;
    state.sirenPhaseStamp = stamp;
    state.sirenCooldownStamp = stamp;
    state.field_764 = -1;
    state.field_768 = 0;
}

void NFS_THISCALL AIVehiclePursuit::ResetRuntimeStateNative(
    AIVehiclePursuit* self) {
    self->ResetRuntimeState();
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x00416af0, nfs::ai::AIVehiclePursuit::ResetRuntimeStateNative);
NFS_DIAGNOSTIC_CODE(0x00416af0, nfs::ai::AIVehiclePursuit::ResetRuntimeStateNative);
