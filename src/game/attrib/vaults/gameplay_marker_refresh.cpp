#include "game/attrib/vaults/gameplay_manager.h"
#include "game/race/placements/gameplay_trigger.h"
#include "game/race/icons/world_icon.h"

#include "core/hook.h"

namespace nfs::race { void NFS_THISCALL Advance_5e1780(void*); }

namespace nfs::attrib {
namespace {
// The existing ring cursor provider borrows both words, including the filter.
struct MarkerCursor {
    race::GameplayObject* entry;
    unsigned mask;
};
static_assert(sizeof(MarkerCursor) == 8);
static_assert(offsetof(MarkerCursor, mask) == 4);

unsigned MarkerFlags(const race::GameplayObject* marker) {
    typedef unsigned short Aliased __attribute__((may_alias));
    // The native filter includes both the flags byte and the adjacent byte.
    return *reinterpret_cast<const volatile Aliased*>(&marker->flags);
}
}

unsigned NFS_THISCALL GameplayManager::RefreshMarkers(GameplayManager* manager) {
    auto& storage = *static_cast<volatile GameplayManager*>(manager);
    MarkerCursor cursor{race::GameplayObjectRegistry::MarkerHead(),
                        0xffffffffu};
    race::GameplayObject* marker = cursor.entry;
    if (marker != nullptr) {
        if (MarkerFlags(marker) == 0) {
            race::Advance_5e1780(&cursor);
            marker = cursor.entry;
        }
        while (marker != nullptr) {
            // RefreshEmitters holds active after placement and reads each group
            // immediately before its emission callback, as the native loop does.
            reinterpret_cast<race::GameplayTrigger*>(marker)->RefreshEmitters();
            marker = static_cast<volatile race::GameplayObject*>(marker)->next;
            race::GameplayObject* const head =
                race::GameplayObjectRegistry::MarkerHead();
            if (marker == head) break;
            for (;;) {
                const unsigned flags = MarkerFlags(marker);
                const unsigned mask = static_cast<volatile MarkerCursor*>(&cursor)->mask;
                if ((flags & mask) != 0) break;
                marker = static_cast<volatile race::GameplayObject*>(marker)->next;
                if (marker == head) break;
            }
            if (marker == head) break;
        }
    }

    unsigned index = 0;
    unsigned count = storage.field_2bc;
    while (index < count) {
        void* const* const icons = storage.field_2c4;
        auto* const icon = static_cast<race::WorldIcon*>(icons[index]);
        icon->ReleaseView();
        // The callback may replace the table or count. EAX is this last count,
        // including the empty-table path, rather than a canonical status value.
        count = storage.field_2bc;
        ++index;
    }
    return count;
}
}  // namespace nfs::attrib

NFS_BIND_CODE(0x005ebd90, nfs::attrib::GameplayManager::RefreshMarkers);
NFS_DIAGNOSTIC_CODE(0x005ebd90, nfs::attrib::GameplayManager::RefreshMarkers);
