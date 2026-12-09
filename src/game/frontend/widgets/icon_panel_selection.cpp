#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/time/published_clock_ticks.h"
#include "game/frontend/input/frontend_reference_height.h"
#include "core/hook.h"
#include "game/input/bindings/cursor_state.h"
#include "game/frontend/widgets/icon_panel.h"

#include <bit>
#include "core/original.h"
#include "game/frontend/widescreen.h"
#include "game/input/controller.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void ElementCentre_524ee0(void*, float*, float*);
void PlaceElementOrigin_524cc0(void*, float, float);

namespace {
using RawWord = unsigned __attribute__((may_alias));
using RawFloat = float __attribute__((may_alias));
using RawInt = int __attribute__((may_alias));

unsigned Word(const void* base, unsigned offset) {
    return *reinterpret_cast<const volatile RawWord*>(
        reinterpret_cast<unsigned>(base) + offset);
}
float Constant(unsigned address) {
    return *reinterpret_cast<const volatile RawFloat*>(address);
}
int Integer(unsigned address) {
    return *reinterpret_cast<const volatile RawInt*>(address);
}
float Rounded(long double value) {
    volatile float result = value;
    return result;
}
void* Head(const IconPanel* panel) {
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(panel) + 4u);
}
IconPanelItem* Node(void* link) {
    return link == nullptr ? nullptr : reinterpret_cast<IconPanelItem*>(
        reinterpret_cast<unsigned>(link) - 4u);
}
template<class Fn>
Fn* Slot(void* object, unsigned offset) {
    const unsigned table = Word(object, 0);
    return reinterpret_cast<Fn*>(Word(reinterpret_cast<void*>(table), offset));
}
}  // namespace

bool IconPanel::SetSelection(IconPanelItem* option) {
    auto* const arrivingOption = static_cast<volatile IconPanelItem*>(option);
    if (arrivingOption->disabled != 0) {
        return false;
    }
    auto* const fields = static_cast<volatile IconPanel*>(this);
    auto* const leaving = static_cast<volatile IconPanelItem*>(fields->selected);
    leaving->targetScale = std::bit_cast<float>(0x3f1d2f1bu);
    leaving->duration = std::bit_cast<float>(0x3e4ccccdu);
    const long double leavingTime = Integer(NFS_AT(publishedWallClockTicks));
    leaving->settled = 0;
    leaving->started = Rounded(leavingTime * Constant(NFS_AT(sharedQuarterMillisecond)));
    void* const package = fields->package;
    fields->selected = option;
    void* const image = arrivingOption->image;
    const unsigned button = Word(image, 0x10);
    using Notify = void(void*, unsigned);
    CodeAt<Notify>(0x00515e90u)(package, button);
    auto* const arriving = static_cast<volatile IconPanelItem*>(fields->selected);
    arriving->targetScale = std::bit_cast<float>(0x3f733333u);
    arriving->duration = std::bit_cast<float>(0x3e4ccccdu);
    const long double arrivingTime = Integer(NFS_AT(publishedWallClockTicks));
    arriving->settled = 0;
    arriving->started = Rounded(arrivingTime * Constant(NFS_AT(sharedQuarterMillisecond)));
    return true;
}

bool IconPanel::PickUnderPointer() {
    if (!input::controller::MousePointerEnabled()) {
        return false;
    }
    auto* const fields = static_cast<volatile IconPanel*>(this);
    IconPanelItem* item = Node(fields->firstLink);
    while (item != Node(Head(this))) {
        const long double pointerY = input::CursorState::Published().y;
        void* const image = static_cast<volatile IconPanelItem*>(item)->image;
        const float y = Rounded(pointerY - Constant(NFS_ADDR(::nfs::frontend::FrontendReferenceHalfHeight())));
        const long double pointerX = input::CursorState::Published().x;
        // Keep the accepted port's HUD-width policy at this boundary.
        const float x = Rounded(pointerX - widescreen::HudHalfWidth());
        using HitTest = unsigned char(float, float, void*);
        if (CodeAt<HitTest>(0x0054e760u)(x, y, image) != 0) {
            if (item == fields->selected) {
                return false;
            }
            using Select = void NFS_THISCALL(void*, void*);
            Slot<Select>(this, 0x28)(this, item);
            fields->selectionDirty = 1;
            return true;
        }
        item = Node(static_cast<volatile IconPanelItem*>(item)->next);
    }
    return false;
}

void IconPanel::LayoutOptions() {
    auto* const fields = static_cast<volatile IconPanel*>(this);
    using Count = int NFS_THISCALL(const void*, const void*);
    const float count = Rounded(CodeAt<Count>(0x0045d3a0u)(Head(this), nullptr));
    void* const firstLink = fields->firstLink;
    IconPanelItem* const firstWidth = Node(firstLink);
    void* const widthImage = static_cast<volatile IconPanelItem*>(firstWidth)->image;
    void* const widthShape = reinterpret_cast<void*>(Word(widthImage, 0x2c));
    const unsigned widthWord = Word(widthShape, 0x38);
    IconPanelItem* const firstHeight = Node(firstLink);
    void* const heightImage = static_cast<volatile IconPanelItem*>(firstHeight)->image;
    void* const heightShape = reinterpret_cast<void*>(Word(heightImage, 0x2c));
    const unsigned heightWord = Word(heightShape, 0x3c);
    float centreX = 0;
    float centreY = 0;
    void* const master = fields->masterElement;
    ElementCentre_524ee0(master, &centreX, &centreY);
    const float width = std::bit_cast<float>(widthWord);
    const float height = std::bit_cast<float>(heightWord);
    const long double gapCount = static_cast<long double>(count) -
                                 Constant(NFS_AT(sharedUnitAndBaseInterface));
    void* link = fields->firstLink;
    const long double gaps = gapCount * fields->spacing;
    const float startX = Rounded(centreX -
        (static_cast<long double>(width) * count + gaps) *
            Constant(NFS_AT(sharedGeneralHalf)));
    const float startY = Rounded(centreY -
        (static_cast<long double>(height) * count + gaps) *
            Constant(NFS_AT(sharedGeneralHalf)));
    float index = 0;
    IconPanelItem* item = Node(link);
    while (item != Node(Head(this))) {
        const unsigned char horizontal = fields->horizontal;
        float x;
        float y;
        void* image;
        if (horizontal != 0) {
            const long double halfHeight = static_cast<long double>(height) *
                                           Constant(NFS_AT(sharedGeneralHalf));
            image = static_cast<volatile IconPanelItem*>(item)->image;
            y = Rounded(centreY - halfHeight);
            x = Rounded((static_cast<long double>(width) + fields->spacing) *
                            index + startX);
        } else {
            const long double stride = static_cast<long double>(height) +
                                       fields->spacing;
            image = static_cast<volatile IconPanelItem*>(item)->image;
            y = Rounded(stride * index + startY);
            // The native vertical branch also uses height for this offset.
            x = Rounded(centreX - static_cast<long double>(height) *
                                      Constant(NFS_AT(sharedGeneralHalf)));
        }
        PlaceElementOrigin_524cc0(image, x, y);
        const long double nextIndex = static_cast<long double>(index) +
                                      Constant(NFS_AT(sharedUnitAndBaseInterface));
        link = static_cast<volatile IconPanelItem*>(item)->next;
        index = Rounded(nextIndex);
        item = Node(link);
    }
    void* const option = fields->selected;
    using Select = void NFS_THISCALL(void*, void*);
    Slot<Select>(this, 0x28)(this, option);
}

bool NFS_THISCALL IconPanel::SetSelectionStorage(IconPanel* panel, IconPanelItem* option) {
    return panel->SetSelection(option);
}
bool NFS_THISCALL IconPanel::PickUnderPointerStorage(IconPanel* panel) {
    return panel->PickUnderPointer();
}
void NFS_THISCALL IconPanel::LayoutOptionsStorage(IconPanel* panel) {
    panel->LayoutOptions();
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00573330, nfs::frontend::IconPanel::SetSelectionStorage);
NFS_DIAGNOSTIC_CODE(0x00573330, nfs::frontend::IconPanel::SetSelectionStorage);

NFS_BIND_CODE(0x00587190, nfs::frontend::IconPanel::PickUnderPointerStorage);
NFS_DIAGNOSTIC_CODE(0x00587190, nfs::frontend::IconPanel::PickUnderPointerStorage);

NFS_BIND_CODE(0x00587210, nfs::frontend::IconPanel::LayoutOptionsStorage);
NFS_DIAGNOSTIC_CODE(0x00587210, nfs::frontend::IconPanel::LayoutOptionsStorage);
