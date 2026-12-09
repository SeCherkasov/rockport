#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/widgets/ui_widget_menu_item.h"
#include "game/frontend/widgets/fe_toggle_widget.h"
#include "game/frontend/widgets/icon_panel_item.h"

#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
// The original FEWidget setters are shared with IconPanelItem, where
// the same two slots store a key and an image pointer instead.
unsigned NFS_THISCALL StoreWidgetXWord(void* self, unsigned word) {
    constexpr auto offset = offsetof(UIWidgetMenuItem, xWord);
    static_assert(offset == offsetof(FEToggleWidget, originXWord));
    static_assert(offset == offsetof(IconPanelItem, key));
    __builtin_memcpy(static_cast<unsigned char*>(self) + offset, &word, sizeof word);
    return word;
}

unsigned NFS_THISCALL StoreWidgetYWord(void* self, unsigned word) {
    constexpr auto offset = offsetof(UIWidgetMenuItem, yWord);
    static_assert(offset == offsetof(FEToggleWidget, originYWord));
    static_assert(offset == offsetof(IconPanelItem, image));
    __builtin_memcpy(static_cast<unsigned char*>(self) + offset, &word, sizeof word);
    return word;
}

void PlaceElementCentre_525050(void*, float, float);
void PlaceElementOrigin_524cc0(void*, float, float);
namespace {
template <class T> volatile T& At(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset);
}
float Half() {
    return *reinterpret_cast<const volatile float*>(NFS_AT(sharedGeneralHalf));
}
float Rounded(long double value) {
    volatile float result = static_cast<float>(value);
    return result;
}
// Untouched coordinates are transported as DWORDs, including their NaN bits.
void PlaceCentre(void* element, unsigned x, float y) {
    using Words = void(void*, unsigned, float);
    reinterpret_cast<Words*>(&PlaceElementCentre_525050)(element, x, y);
}
}

void UIWidgetMenuItem::Layout() {
    auto* const fields = static_cast<volatile UIWidgetMenuItem*>(this);
    const long double textHeight = fields->nameHeight;
    void* const label = fields->name;
    const long double halfHeight = textHeight * Half();
    const float height = Rounded(halfHeight + fields->y);
    if (label != nullptr) {
        const unsigned flags = At<unsigned>(label, 0x6c);
        if ((flags & 1u) != 0) {
            PlaceCentre(label, fields->xWord, height);
        } else {
            long double width = fields->nameWidth;
            if ((flags & 2u) == 0) width *= Half();
            const float x = Rounded(width + fields->x);
            PlaceElementCentre_525050(label, x, height);
        }
    }
    void* const value = fields->data;
    if (value != nullptr) {
        const unsigned flags = At<unsigned>(value, 0x6c);
        if ((flags & 1u) != 0) {
            const long double width = fields->dataWidth;
            const long double halfWidth = width * Half();
            const float x = Rounded(halfWidth + fields->dataOriginX);
            PlaceElementCentre_525050(value, x, height);
        } else if ((flags & 2u) != 0) {
            CodeAt<unsigned(void*, float)>(0x00564bc0u)(value, height);
            const long double origin = fields->dataOriginX;
            void* const moved = fields->data;
            const long double x = origin + fields->dataWidth;
            auto* const position = At<unsigned char*>(moved, 0x2c) + 0x1c;
            using Word __attribute__((may_alias)) = unsigned;
            const auto* const words = reinterpret_cast<const volatile Word*>(position);
            unsigned target[3];
            target[0] = words[0];
            const unsigned y = words[1];
            target[1] = y;
            const unsigned z = words[2];
            target[0] = __builtin_bit_cast(unsigned, Rounded(x));
            target[2] = z;
            using Move = void NFS_THISCALL(void*, const unsigned*, int);
            ::nfs::frontend::FEObject::PublishVector3Storage<0x1c, 2>(static_cast<::nfs::frontend::FEObject*>(moved), reinterpret_cast<const float*>(target), 0);
        } else {
            PlaceCentre(value, fields->dataOriginXWord, height);
        }
    }
    void* const currentBacking = fields->backing;
    if (currentBacking != nullptr) {
        const long double originY = fields->y;
        const float y = Rounded(originY - fields->backingOffsetY);
        const long double originX = fields->x;
        const float x = Rounded(originX - fields->backingOffsetX);
        PlaceElementOrigin_524cc0(currentBacking, x, y);
    }
}
void NFS_THISCALL UIWidgetMenuItem::LayoutStorage(UIWidgetMenuItem* item) {
    item->Layout();
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x00589200, nfs::frontend::UIWidgetMenuItem::LayoutStorage);
NFS_DIAGNOSTIC_CODE(0x00589200, nfs::frontend::UIWidgetMenuItem::LayoutStorage);
NFS_BIND_CODE(0x0051a450, nfs::frontend::StoreWidgetXWord);
NFS_DIAGNOSTIC_CODE(0x0051a450, nfs::frontend::StoreWidgetXWord);
NFS_BIND_CODE(0x0051a460, nfs::frontend::StoreWidgetYWord);
NFS_DIAGNOSTIC_CODE(0x0051a460, nfs::frontend::StoreWidgetYWord);
