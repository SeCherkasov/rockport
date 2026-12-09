#include "game/frontend/widgets/feng_hud.h"
#include "core/original.h"
#include "core/hook.h"

namespace nfs::frontend {
void NFS_THISCALL RemaskChildren_5793f0(void*, unsigned, unsigned);
void FEngHud::PublishFeatures(volatile unsigned* incoming) {
    const FeatureMask enabled{incoming[0], incoming[1]};
    auto* const fields = static_cast<volatile FEngHud*>(this);
    const unsigned oldHigh = fields->featureHigh;
    const unsigned oldLow = fields->featureLow;
    const unsigned changedHigh = enabled.high ^ oldHigh;
    void* const first = fields->speedometer;
    const unsigned changedLow = enabled.low ^ oldLow;
    // Native57CDD4 reuses actual S8 for changedHigh. The two high-word
    // watchers read that writable cell again after earlier callbacks.
    incoming[1] = changedHigh;
    if (first != nullptr && (changedLow & 0x08000000u) != 0)
        RemaskChildren_5793f0(first, enabled.low, enabled.high);
    struct Watcher { WidgetSlot widget; FeatureMask changes; };
    constexpr Watcher watchers[] = {
        {&FEngHud::gaugeCluster, {2, 0}}, {&FEngHud::field_2c8, {2, 0}}, {&FEngHud::shiftLight, {0x20000000, 0}},
        {&FEngHud::field_2dc, {0x20000, 0}}, {&FEngHud::field_2e0, {0x40, 0}}, {&FEngHud::field_2e4, {0x800, 0}},
        {&FEngHud::speedbreaker, {0x40000, 0}}, {&FEngHud::field_2d8, {0x4000, 0}}, {&FEngHud::minimap, {0x10000, 0}},
        {&FEngHud::field_324, {0x200, 0}}, {&FEngHud::eventIcons, {0x400000, 0}}, {&FEngHud::raceInformation, {0x4000000, 0}},
        {&FEngHud::leaderBoard, {0x18, 0}}, {&FEngHud::field_300, {0x100000, 0}}, {&FEngHud::milestoneBoard, {0, 4}},
        {&FEngHud::field_308, {0x800000, 0}}, {&FEngHud::field_30c, {0x2000000, 0}},
        {&FEngHud::ctsPanel, {0x1000, 0}}, {&FEngHud::field_2d4, {0x1000, 0}}, {&FEngHud::field_310, {0x20, 0}},
        {&FEngHud::field_2ec, {4, 0}}, {&FEngHud::field_2f0, {0x1000000, 0}}, {&FEngHud::radar, {0x200000, 0}},
        {&FEngHud::field_318, {0x400, 0}}, {&FEngHud::infractions, {0, 2}}
    };
    for (const auto& watcher : watchers) {
        void* const widget = fields->*watcher.widget;
        if (widget == nullptr) continue;
        const unsigned changed = watcher.changes.high != 0
            ? (incoming[1] & watcher.changes.high) : (changedLow & watcher.changes.low);
        if (changed != 0) RemaskChildren_5793f0(widget, enabled.low, enabled.high);
    }
    // Every callback sees the old owner fields. Publish the pair only last.
    fields->featureLow = enabled.low;
    fields->featureHigh = enabled.high;
}
void FEngHud::SetFeatures(unsigned low, unsigned high) {
    volatile unsigned incoming[2] = {low, high};
    PublishFeatures(incoming);
}
void FEngHud::HideAll() { SetFeatures(0, 0); }
}

namespace nfs::frontend {
void __attribute__((noipa, force_align_arg_pointer))
FEngHud::PublishPresentationBody(FEngHud* self, volatile unsigned* incoming) { self->PublishFeatures(incoming); }
#define HUD_CELL_BODY(body, cleanup) \
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t" \
                 ".cfi_adjust_cfa_offset 4\n\tpushl %%ecx\n\t" \
                 ".cfi_adjust_cfa_offset 4\n\tcall %c0\n\t" \
                 "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $" #cleanup \
                 : : "i"(&body) : "eax", "memory")
void NFS_THISCALL __attribute__((naked, noipa)) FEngHud::PublishFeaturesStorage(FEngHud*, unsigned, unsigned) { HUD_CELL_BODY(FEngHud::PublishPresentationBody, 8); }
#undef HUD_CELL_BODY
void NFS_THISCALL FEngHud::HideAllStorage(FEngHud* self) { self->HideAll(); }
}
NFS_BIND_CODE(0x0057cdb0, nfs::frontend::FEngHud::PublishFeaturesStorage);
NFS_DIAGNOSTIC_CODE(0x0057cdb0, nfs::frontend::FEngHud::PublishFeaturesStorage);
NFS_BIND_CODE(0x005a0c50, nfs::frontend::FEngHud::HideAllStorage);
NFS_DIAGNOSTIC_CODE(0x005a0c50, nfs::frontend::FEngHud::HideAllStorage);
