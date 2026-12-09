#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/frontend/widgets/icon_panel.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void ElementExtent_515520(void*, float*, float*);
void ElementOrigin_514fd0(void*, float*, float*);
void PlaceElementOrigin_524cc0(void*, float, float);
namespace {
IconPanelItem* ItemOf(void* link) {
    return link != nullptr ? reinterpret_cast<IconPanelItem*>(
        reinterpret_cast<unsigned>(link) - 4u) : nullptr;
}
void AdvanceCursor(volatile float& cursor, const float& extent,
                   const volatile float& gap) {
    // Both additions stay extended until the native cursor's binary32 store.
    asm volatile("flds %1\n\tfadds %2\n\tfadds %0\n\tfstps %0"
        : "+m"(cursor) : "m"(extent), "m"(gap) : "st", "memory");
}
}
IconPanelItem* IconPanel::BeginBoxLayout(volatile float* dimensions, const float* centre) {
    void* first;
    const float& half = *reinterpret_cast<const float*>(NFS_AT(sharedGeneralHalf));
    // Capture the ring between the width load and the first cursor store.
    // Width/height are the caller's actual original S4/S8 cells.
    asm volatile(
        "flds (%%edx)\n\tfmuls %[half]\n\tmovl 4(%[self]),%[first]\n\t"
        "fsubrs (%[centre])\n\tfstps (%%edx)\n\t"
        "flds 4(%%edx)\n\tfmuls %[half]\n\tfsubrs 4(%[centre])\n\tfstps 4(%%edx)"
        : [first] "=&r"(first)
        : [self] "r"(this), "d"(dimensions), [centre] "r"(centre), [half] "m"(half)
        : "st", "memory");
    return ItemOf(first);
}
unsigned IconPanel::ArrangeBoxItems(IconPanelItem* item, volatile float* cursor) {
    const unsigned ring = reinterpret_cast<unsigned>(this) + 4u;
    const unsigned sentinel = ring != 0 ? ring - 4u : 0;
    auto* const panel = static_cast<volatile IconPanel*>(this);
    while (reinterpret_cast<unsigned>(item) != sentinel) {
        // Axis and image are fresh for every row. Placement may change either
        // the following extent target or the list links; read those afterwards.
        const unsigned char across = panel->horizontal;
        auto* const row = static_cast<volatile IconPanelItem*>(item);
        void* const image = row->image;
        float ownX, ownY;
        ElementOrigin_514fd0(image, &ownX, &ownY);
        if (across != 0) {
            PlaceElementOrigin_524cc0(image, cursor[0], ownY);
            float width, height;
            ElementExtent_515520(row->image, &width, &height);
            AdvanceCursor(cursor[0], width, panel->spacing);
        } else {
            PlaceElementOrigin_524cc0(image, ownX, cursor[1]);
            float width, height;
            ElementExtent_515520(row->image, &width, &height);
            AdvanceCursor(cursor[1], height, panel->spacing);
        }
        item = ItemOf(row->next);
    }
    return sentinel;
}
}  // namespace nfs::frontend
