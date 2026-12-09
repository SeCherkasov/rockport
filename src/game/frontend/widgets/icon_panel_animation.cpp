#include "game/time/published_clock_ticks.h"
#include "core/hook.h"
#include "game/frontend/widgets/icon_panel.h"

#include <bit>
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
namespace {
using RawFloat = float __attribute__((may_alias));
using RawWord = unsigned __attribute__((may_alias));
using RawInt = int __attribute__((may_alias));

float Constant(unsigned address) {
    return *reinterpret_cast<const volatile RawFloat*>(address);
}
int Clock() {
    return *reinterpret_cast<const volatile RawInt*>(NFS_AT(publishedWallClockTicks));
}
float Rounded(long double value) {
    volatile float result = value;
    return result;
}
IconPanelItem* Node(void* link) {
    return link == nullptr ? nullptr : reinterpret_cast<IconPanelItem*>(
        reinterpret_cast<unsigned>(link) - 4u);
}
void* Head(const IconPanel* panel) {
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(panel) + 4u);
}
}  // namespace

void IconPanel::AdvanceItemExtents(float* across, float* down) {
    AdvanceItemExtentArguments(across, down);
}

void IconPanel::AdvanceItemExtentArguments(float*& acrossArgument,
                                          float* const& downArgument) {
    float* const down = static_cast<float* const volatile&>(downArgument);
    float* const across = static_cast<float* const volatile&>(acrossArgument);
    // Native S4 becomes a float scratch cell after both output pointers are held.
    auto& scratch = *reinterpret_cast<volatile RawFloat*>(&acrossArgument);
    auto* const totalWidth = reinterpret_cast<volatile RawFloat*>(across);
    auto* const totalHeight = reinterpret_cast<volatile RawFloat*>(down);
    auto* const fields = static_cast<volatile IconPanel*>(this);
    fields->selectionDirty = 0;
    *totalWidth = 0;
    *totalHeight = 0;
    IconPanelItem* item = Node(fields->firstLink);
    while (item != Node(Head(this))) {
        auto* const row = static_cast<volatile IconPanelItem*>(item);
        const unsigned char settled = row->settled;
        scratch = 1.0f;
        if (settled == 0) {
            const long double target = row->targetScale;
            const long double difference = target - row->initialScale;
            const long double time = Clock();
            const long double phase =
                (time * Constant(NFS_AT(sharedQuarterMillisecond)) - row->started) /
                row->duration;
            scratch = phase * difference + row->initialScale;
            // Unordered difference takes the completion path, as the native
            // FNSTSW masks do. Each target comparison reads the row again.
            bool growing;
            if (difference >= Constant(NFS_AT(sharedFloatZero))) {
                growing = scratch < row->targetScale;
            } else {
                growing = difference < Constant(NFS_AT(sharedFloatZero)) &&
                          scratch > row->targetScale;
            }
            using SetPair = void(void*, unsigned, unsigned);
            if (growing) {
                const long double heightValue = scratch;
                void* const image = row->image;
                const float height = Rounded(heightValue * row->height);
                const long double widthValue = scratch;
                const float width = Rounded(widthValue * row->width);
                CodeAt<SetPair>(0x005155e0u)(
                    image, std::bit_cast<unsigned>(width),
                    std::bit_cast<unsigned>(height));
                fields->selectionDirty = 1;
            } else {
                const long double heightBase = row->height;
                void* const image = row->image;
                const float height = Rounded(heightBase * row->targetScale);
                const long double widthBase = row->width;
                const float width = Rounded(widthBase * row->targetScale);
                CodeAt<SetPair>(0x005155e0u)(
                    image, std::bit_cast<unsigned>(width),
                    std::bit_cast<unsigned>(height));
                const unsigned scratchWord =
                    *reinterpret_cast<const volatile RawWord*>(&acrossArgument);
                *reinterpret_cast<volatile RawWord*>(&row->initialScale) = scratchWord;
                row->settled = 1;
            }
        }
        const long double widthValue = scratch;
        const long double widthProduct = widthValue * row->width;
        const long double previousWidth = *totalWidth;
        *totalWidth = Rounded(widthProduct + previousWidth);
        const long double heightValue = scratch;
        const long double heightProduct = heightValue * row->height;
        const long double previousHeight = *totalHeight;
        *totalHeight = Rounded(heightProduct + previousHeight);
        if (item != Node(fields->lastLink)) {
            const long double widthGap = fields->spacing;
            *totalWidth = Rounded(widthGap + *totalWidth);
            const long double heightGap = fields->spacing;
            *totalHeight = Rounded(heightGap + *totalHeight);
        }
        item = Node(row->next);
    }
}

void IconPanel::AdvanceAnimation() {
    float scratch[2] = {0, 0};
    AdvanceItemExtents(&scratch[1], &scratch[0]);
}

void NFS_THISCALL IconPanel::AdvanceItemExtentsStorage(IconPanel* panel,
    float* across, float* down) {
    panel->AdvanceItemExtentArguments(across, down);
}
void NFS_THISCALL IconPanel::AdvanceAnimationStorage(IconPanel* panel) {
    panel->AdvanceAnimation();
}
void NFS_THISCALL IconPanel::UpdateStorage(IconPanel* panel) {
    panel->AdvanceAnimation();
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00587500, nfs::frontend::IconPanel::AdvanceItemExtentsStorage);
NFS_DIAGNOSTIC_CODE(0x00587500, nfs::frontend::IconPanel::AdvanceItemExtentsStorage);

NFS_BIND_CODE(0x00592b90, nfs::frontend::IconPanel::AdvanceAnimationStorage);
NFS_DIAGNOSTIC_CODE(0x00592b90, nfs::frontend::IconPanel::AdvanceAnimationStorage);

NFS_BIND_CODE(0x0059b870, nfs::frontend::IconPanel::UpdateStorage);
NFS_DIAGNOSTIC_CODE(0x0059b870, nfs::frontend::IconPanel::UpdateStorage);
