#include "game/net/sessions/session_channel_slots.h"
#include "game/net/rooms/lobbycore.h"
#include "game/net/sessions/tier_point_table.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// ResetTableUsingSingleton, EA library unit 01.


namespace nfs::sweep04 {

namespace {
template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<unsigned char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        reinterpret_cast<const unsigned char*>(self) + offset);
}

}  // namespace

// 0x00795060. Fetches the SEH-guarded singleton at 0x00794F80 (already the
// getter for 0x00794790 above; 0x00794F80 is restored in sweep13.cpp as
// ::nfs::net::LobbyCore::Global and is now called by name)
// and, if its [0x38] count is non-zero, walks eighteen slots at self+4,
// reporting every non-null one to 0x00844B00 with an index-derived argument
// (the singleton is re-fetched per iteration, matching the original, which
// re-reads it inside the loop rather than hoisting it). Afterwards clears
// three fixed table regions.
void NFS_THISCALL ResetTableUsingSingleton_795060(void* self) {
    using SingletonFn = void*();
    void* singleton = ::nfs::net::LobbyCore::Global();
    unsigned const count = At<unsigned>(singleton, 0x38u);
    if (count != 0u) {
        unsigned char* slot = static_cast<unsigned char*>(self) + 0x4u;
        for (unsigned i = 0; i < 0x12u; ++i, slot += 4) {
            void* const item = *reinterpret_cast<void**>(slot);
            if (item != nullptr) {
                singleton = ::nfs::net::LobbyCore::Global();
                unsigned const field = At<unsigned>(singleton, 0x38u);
                ::nfs::net::SessionChannelSlots::Drain(
                    reinterpret_cast<void*>(field), static_cast<int>(i + 5u), item);
            }
        }
    }
    __builtin_memset(static_cast<unsigned char*>(self) + 0x4u, 0, 0x21u * 4u);
    // Eight words and one byte behind them: 0x21 bytes, not 0x21 words.
    __builtin_memset(static_cast<unsigned char*>(self) + 0x88u, 0, 0x21u);
    __builtin_memset(static_cast<unsigned char*>(self) + 0xacu, 0, 0x21u * 4u);
    __builtin_memset(::nfs::Opaque(&::nfs::net::SessionTierPoints()), 0,
                     sizeof(::nfs::net::TierPointTable));
}

}  // namespace nfs::sweep04

NFS_BIND_CODE(0x00795060, nfs::sweep04::ResetTableUsingSingleton_795060);
NFS_DIAGNOSTIC_CODE(0x00795060, nfs::sweep04::ResetTableUsingSingleton_795060);
