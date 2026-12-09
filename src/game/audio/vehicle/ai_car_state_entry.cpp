#include "game/sim/object_index_storage.h"
#include "game/audio/legacy/cstate_base.h"
#include "game/audio/legacy/cstatemgr_aicar.h"
#include <bit>
#include "core/hook.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
void* NFS_THISCALL CSTATEMGR_Base_CreateState(void*, unsigned, unsigned);

void NFS_THISCALL CSTATEMGR_AICar::EnterWorld(CSTATEMGR_AICar* self, unsigned) {
    // Both counts are captured before kind selection or any state callback.
    unsigned count = *reinterpret_cast<const volatile unsigned*>(
        ::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::CountOffset(3u)));
    count += *reinterpret_cast<const volatile unsigned*>(
        ::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::CountOffset(7u)));
    // Native ADD wraps, then CMP/JL interprets the result as signed.
    if (std::bit_cast<int>(count) >= 4)
        count = 4;
    const unsigned kind = *reinterpret_cast<const volatile unsigned char*>(
        NFS_AT(bss_009142E7)) != 0 ? 0x92u : 0x91u;

    if (std::bit_cast<int>(count) > 0) {
        do {
            void* const state = CSTATEMGR_Base_CreateState(self, 0u, kind);
            using Open = void NFS_THISCALL(void*, unsigned);
            void* const table = *reinterpret_cast<void* const volatile*>(state);
            auto* const open = *reinterpret_cast<Open* const volatile*>(
                static_cast<unsigned char*>(table) + 4);
            open(state, kind);
            // Only bits6/7 of the native 32-bit control mask are selected.
            for (int control = 0; control != 32; ++control) {
                if (((1u << control) & 0xc0u) != 0)
                    CSTATE_Base::AddControl(static_cast<CSTATE_Base*>(state), control);
            }
        } while (--count != 0);
    }
    static_cast<volatile CSTATEMGR_AICar*>(self)->field_18 = 1;
}
} // namespace nfs::audio

NFS_BIND_CODE(0x004f3000, nfs::audio::CSTATEMGR_AICar::EnterWorld);
NFS_DIAGNOSTIC_CODE(0x004f3000, nfs::audio::CSTATEMGR_AICar::EnterWorld);
