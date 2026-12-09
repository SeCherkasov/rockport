#pragma once
#include "game/frontend/garage/customization_parts_screen.h"
#include "game/frontend/widgets/two_stage_slider.h"

namespace nfs::frontend {
struct __attribute__((may_alias)) UpgradeOptionLink {
    UpgradeOptionLink* next;
    UpgradeOptionLink* previous;
};

struct __attribute__((may_alias)) PerformanceUpgradeOption {
    unsigned table;
    UpgradeOptionLink link;
    void* record;
    unsigned index;
    int level;
    int kind;
    unsigned char special;
    unsigned char unk_1d[3];
    unsigned state;
    unsigned unk_24;
    unsigned char junkman;
    unsigned char unk_29[3];
};

// Factory571AA0 establishes the complete 0x2A0 allocation.
struct __attribute__((may_alias)) PerformanceUpgradeScreen {
    CustomizationPartsScreen parts;
    void* detailText[3];
    void* detailIcon[3];
    TwoStageSlider acceleration;
    TwoStageSlider handling;
    TwoStageSlider topSpeed;
    PerformanceUpgradeScreen* Initialize(const void* setup);
    void Destroy();
    PerformanceUpgradeScreen* Delete(const volatile unsigned& flags);
    static PerformanceUpgradeScreen* Create(const void* const volatile& setup);
    void Setup();
    void RefreshHeader();
    int MapSlot(int value) const;
    void HandleMessage(const volatile unsigned* arguments);
private:
    struct Lifetime;
    struct Allocation;
    struct CandidateRows;
    struct TunedValues;
    struct DetailImage;
    static void ConstructBody(void*);
    static void ReleaseStages(void*);
    static void AllocateBody(void*);
    static void ReleaseAllocation(void*);
    static void ReadTunedBody(void*);
    static void ReleaseTuned(void*);
    static void PopulateRows(void*);
    static void ReleaseCandidates(void*);
    static void PublishImageBody(void*);
    static void ReleaseImage(void*);
    void BindDetailWidgets();
    void InitializeGauges();
    static void ReadTunedValues(float*);
    int SelectUpgradeKind();
    void GatherCandidateRows(CandidateRows&);
    void AppendCandidateRows(CandidateRows&);
    void AppendJunkmanOption(int kind);
    void SelectInstalledUpgrade(int kind);
    void SelectRow(int row);
    void RefreshGauges();
    void HideDetailRows(int first);
    void PublishDetailRows(int kind, int value, int count);
    void PublishDetailImage(int kind, int value, int row);
    void PublishLevelCaption(int kind, int level);
};

static_assert(sizeof(UpgradeOptionLink) == 8);
static_assert(sizeof(PerformanceUpgradeOption) == 0x2c);
static_assert(offsetof(PerformanceUpgradeOption, level) == 0x14);
static_assert(offsetof(PerformanceUpgradeOption, state) == 0x20);
static_assert(sizeof(PerformanceUpgradeScreen) == 0x2a0);
static_assert(offsetof(PerformanceUpgradeScreen, detailText) == 0x1bc);
static_assert(offsetof(PerformanceUpgradeScreen, detailIcon) == 0x1c8);
static_assert(offsetof(PerformanceUpgradeScreen, acceleration) == 0x1d4);
static_assert(offsetof(PerformanceUpgradeScreen, handling) == 0x218);
static_assert(offsetof(PerformanceUpgradeScreen, topSpeed) == 0x25c);
} // namespace nfs::frontend
