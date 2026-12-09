#include "game/time/published_clock_ticks.h"
#include "core/hook.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/widgets/icon_panel_item.h"

#include <bit>
#include "game/frontend/types/fe_color_channels.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void ElementExtent_515520(void*, float*, float*);

void IconPanelItem::AdoptImage(void* record) {
    if (record == nullptr) {
        return;
    }
    auto* const fields = static_cast<volatile IconPanelItem*>(this);
    fields->image = record;
    ElementExtent_515520(record, &width, &height);
    unsigned words[4];
    const auto* const channels = static_cast<const FEColorChannels*>(
        ::nfs::frontend::FEObject::CopyColorChannels(
            words,
            reinterpret_cast<::nfs::frontend::FEObject*>(record)));
    fields->color = channels->PackClamped();
}

void IconPanelItem::BeginScaleAnimation(float target, float interval) {
    BeginScaleAnimationWords(std::bit_cast<unsigned>(target),
                             std::bit_cast<unsigned>(interval));
}

void IconPanelItem::BeginScaleAnimationWords(unsigned target, unsigned interval) {
    auto* const fields = static_cast<volatile IconPanelItem*>(this);
    fields->targetScaleWord = target;
    fields->durationWord = interval;
    const long double time = *reinterpret_cast<const volatile int*>(
        NFS_AT(publishedWallClockTicks));
    fields->settled = 0;
    const long double scale = *reinterpret_cast<const volatile float*>(
        NFS_AT(sharedQuarterMillisecond));
    fields->started = static_cast<float>(time * scale);
}

void NFS_THISCALL IconPanelItem::AdoptImageStorage(
    IconPanelItem* item, void* record) {
    void* const heldRecord = *static_cast<void* const volatile*>(&record);
    item->AdoptImage(heldRecord);
}

void NFS_THISCALL IconPanelItem::BeginScaleAnimationStorage(
    IconPanelItem* item, unsigned target, unsigned interval) {
    const unsigned heldTarget = *static_cast<const volatile unsigned*>(&target);
    const unsigned heldInterval = *static_cast<const volatile unsigned*>(&interval);
    item->BeginScaleAnimationWords(heldTarget, heldInterval);
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x00573270, nfs::frontend::IconPanelItem::AdoptImageStorage);
NFS_DIAGNOSTIC_CODE(0x00573270, nfs::frontend::IconPanelItem::AdoptImageStorage);
NFS_BIND_CODE(0x005732b0, nfs::frontend::IconPanelItem::BeginScaleAnimationStorage);
NFS_DIAGNOSTIC_CODE(0x005732b0, nfs::frontend::IconPanelItem::BeginScaleAnimationStorage);
