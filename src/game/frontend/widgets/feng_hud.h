#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::frontend {

// FEngHud owns HUD construction at 0x005A6600 and the existing runtime views.
// The caller allocates 0x338 bytes; this declares the observed prefix only.
// Other observed offsets come from 0x00569610, 0x00569640, 0x0057C660,
// 0x0057CA60, 0x0057CDB0, 0x0058CA30, 0x00595D30, 0x005A0910, 0x005A0C20.
// +0x2C0, +0x2C4, +0x2C8, +0x2CC, +0x2D0, +0x2D4, +0x2D8, +0x2DC, +0x2E0,
// +0x2E4, +0x2E8, +0x2EC, +0x2F0, +0x2F8, +0x2FC, +0x300, +0x304, +0x308,
// +0x30C, +0x310, +0x31C, +0x324, +0x328, +0x32C are from the bodies at
// 0x005A6600.
struct __attribute__((may_alias)) FEngHud {
    struct FeatureMask { unsigned low; unsigned high; };

    unsigned long long DetermineFeatures(volatile unsigned& player);
    unsigned long long DetermineFeaturesForPlayer(void* player);
    void PublishFeatures(volatile unsigned* incoming);
    void SetFeatures(unsigned low, unsigned high);
    void HideAll();
    unsigned FadeAll(unsigned char active);
    void __attribute__((noipa)) SetWideScreenMode();
    unsigned ResourceStatus() const;
    void RefreshMiniMapItems();
    unsigned char StateByte() const;
    void SetStateByte(unsigned char value);
    void SetHasTurbo(unsigned char value);
    bool FindInterface(unsigned callback, void** output);
    unsigned long long FindRegisteredInterface(unsigned callback, volatile unsigned* outputArgument);
    void Destroy();
    FEngHud* Delete(unsigned flags);
    void __attribute__((noipa)) JoyDisable();
    void __attribute__((noipa)) JoyEnable();
    unsigned IsVisible() const;
    void HandleInput(void* player);
    void Update(void* player);
    FEngHud* Initialize(unsigned kind, const char* screen, void* owner, unsigned extra);

    static unsigned long long NFS_THISCALL __attribute__((naked, noipa))
        DetermineFeaturesStorage(FEngHud*, void* player);
    static void NFS_THISCALL __attribute__((naked, noipa))
        PublishFeaturesStorage(FEngHud*, unsigned low, unsigned high);
    static unsigned NFS_THISCALL __attribute__((naked, noipa))
        FadeAllStorage(FEngHud*, unsigned active);
    static unsigned NFS_THISCALL __attribute__((naked, noipa))
        FindZoneTriggerStorage(FEngHud*, void** output);
    static unsigned NFS_THISCALL __attribute__((naked, noipa))
        FindRaceOverMessageStorage(FEngHud*, void** output);
    static unsigned NFS_THISCALL __attribute__((naked, noipa)) ResourceStatusStorage(FEngHud*);
    static unsigned NFS_THISCALL __attribute__((naked, noipa)) StateByteStorage(FEngHud*);
    static unsigned NFS_THISCALL __attribute__((naked, noipa)) SetStateByteStorage(FEngHud*, unsigned value);
    static unsigned NFS_THISCALL __attribute__((naked, noipa)) SetHasTurboStorage(FEngHud*, unsigned value);
    static void NFS_THISCALL __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        SetWideScreenModeStorage(FEngHud*);
    static unsigned NFS_THISCALL __attribute__((naked, noipa))
        RefreshMiniMapItemsStorage(FEngHud*);
    static void NFS_THISCALL __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        HideAllStorage(FEngHud*);

    static FEngHud* NFS_THISCALL __attribute__((naked, noipa))
        InitializeStorage(FEngHud*, unsigned kind, const char* screen, void* owner, unsigned extra);
    static void NFS_THISCALL __attribute__((naked, noipa))
        HandleInputStorage(FEngHud*, void* player);
    static void NFS_THISCALL __attribute__((naked, noipa))
        UpdateStorage(FEngHud*, void* player, unsigned unread);
    static unsigned NFS_THISCALL __attribute__((naked, noipa)) IsVisibleStorage(FEngHud*);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        JoyDisableStorage(FEngHud*);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        JoyEnableStorage(FEngHud*);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        DestroyStorage(FEngHud*);
    static FEngHud* NFS_THISCALL __attribute__((naked, noipa)) DeleteStorage(FEngHud*, unsigned flags);

private:
    static unsigned long long __attribute__((noipa, force_align_arg_pointer)) DeterminePresentationBody(FEngHud*, volatile unsigned*);
    static void __attribute__((noipa, force_align_arg_pointer)) PublishPresentationBody(FEngHud*, volatile unsigned*);
    static unsigned __attribute__((noipa, force_align_arg_pointer)) FadePresentationBody(FEngHud*, volatile unsigned*);
    static unsigned long long __attribute__((noipa, force_align_arg_pointer)) FindZoneTriggerBody(FEngHud*, volatile unsigned*);
    static unsigned long long __attribute__((noipa, force_align_arg_pointer)) FindRaceOverMessageBody(FEngHud*, volatile unsigned*);
    static unsigned __attribute__((noipa, force_align_arg_pointer)) ResourceStatusBody(FEngHud*, unsigned);
    static unsigned __attribute__((noipa, force_align_arg_pointer)) StateByteBody(FEngHud*, unsigned);
    static unsigned __attribute__((noipa, force_align_arg_pointer)) SetStateByteBody(FEngHud*, unsigned, volatile unsigned*);
    static unsigned __attribute__((noipa, force_align_arg_pointer)) SetHasTurboBody(FEngHud*, unsigned, volatile unsigned*);
    // Native construction/input/update keep their actual writable argument cells.
    FEngHud* __attribute__((noipa, force_align_arg_pointer)) InitializeBorrowed(volatile unsigned*);
    void __attribute__((noipa, force_align_arg_pointer)) HandleInputBorrowed(volatile unsigned*);
    void __attribute__((noipa, force_align_arg_pointer)) UpdateBorrowed(volatile unsigned*);
    FEngHud* DeleteBorrowed(const volatile unsigned& flags);
    static FEngHud* __attribute__((noipa, force_align_arg_pointer)) InitializeBody(FEngHud*, volatile unsigned*);
    static void __attribute__((noipa, force_align_arg_pointer)) InputBody(FEngHud*, volatile unsigned*);
    static void __attribute__((noipa, force_align_arg_pointer)) UpdateBody(FEngHud*, volatile unsigned*);
    static unsigned __attribute__((noipa, force_align_arg_pointer)) VisibleBody(FEngHud*);
    static FEngHud* __attribute__((noipa, force_align_arg_pointer)) DeleteBody(FEngHud*, const volatile unsigned*);
    using WidgetSlot = void* FEngHud::*;
    struct FeatureSelection;
    bool CanShowFeatures(FeatureSelection&, volatile unsigned& player) const;
    void SelectDrivingFeatures(FeatureSelection&) const;
    void SelectSessionFeatures(FeatureSelection&, volatile unsigned& player);
    void RefreshEdgeGroups();

    struct Destruction;
    void ReleaseWidgets(Destruction&);
    void ReleaseInfrastructure(Destruction&);
    static void DestroyHud(void*);
    static void ReleaseDestructionStage(void*);
    static void UnwindDestruction(void*);

    struct InputWork;
    struct UpdateWork;
    bool ConfigureInput(InputWork&, void* player);
    void DispatchInput(InputWork&, unsigned action, void* player);
    void RouteResultsInput(InputWork&, void* player);
    void MaybeDismissFade(UpdateWork&);
    void UpdateWidget(WidgetSlot slot, void* player, bool masked);
    void UpdateWidgets(void* player, unsigned low, unsigned high);
    static void RunInput(void*);
    static void ReleaseInputEvent(void*);
    static void RunUpdate(void*);
    static void ReleaseUpdateEvent(void*);

    enum class ConstructionStage : int {
        None = -1,
        Registry = 0,
        BoundBase = 1,
        ActionQueue = 2,
        Speedometer = 3,
        RaceInformation = 4,
        LeaderBoard = 5,
        Group_59e260 = 6,
        Group_59e0f0 = 7,
        Group_59dee0 = 8,
        Group_5a0380 = 9,
        Group_59ec70 = 10,
        Group_59dd30 = 11,
        Group_59e620 = 12,
        Group_5a0ef0 = 13,
        ShiftLight = 14,
        Group_5a0060 = 15,
        GaugeCluster = 16,
        Group_59d2a0 = 17,
        Group_59cec0 = 18,
        CtsPanel = 19,
        Group_59fc80 = 20,
        Milestones = 21,
        Group_5a01d0 = 22,
        EventIcons = 23,
        Infractions = 24,
        Radar = 25,
        Minimap = 26,
        Speedbreaker = 27,
        Group_59ca80 = 28,
    };
    struct Construction;
    void InitializeInfrastructure(Construction&);
    void InitializeScreen(Construction&);
    void ConstructCommonWidgets(Construction&);
    void ConstructAlternateWidgets(Construction&);
    void ConstructRaceWidgets(Construction&);
    void ConstructPursuitWidgets(Construction&);
    void ConstructBoostWidgets(Construction&);
    void BindPendingNotice(Construction&);
    void FinishInitialization();
    void* AllocateWidget(Construction&, unsigned bytes, ConstructionStage);
    void PublishWidget(Construction&, WidgetSlot slot, void* widget);
    static void ConstructHud(void*);
    static void ReleaseConstructionStage(void*);
    static void UnwindConstruction(void*);

public:
    unsigned field_0;
    void* field_4;
    unsigned char pad_8[0x10];
    unsigned featureLow;
    unsigned featureHigh;
    int kind;
    const char* screen;
    void* owner;
    void* context;
    unsigned char pad_30[0x268];
    unsigned field_298;
    unsigned char pad_29c[0x20];
    unsigned char stateByte;
    unsigned char hasTurbo;
    unsigned char pad_2be[0x2];
    void* speedometer;
    void* gaugeCluster;
    void* field_2c8;
    void* shiftLight;
    void* ctsPanel;
    void* field_2d4;
    void* field_2d8;
    void* field_2dc;
    void* field_2e0;
    void* field_2e4;
    void* speedbreaker;
    void* field_2ec;
    void* field_2f0;
    unsigned char pad_2f4[0x4];
    void* raceInformation;
    void* leaderBoard;
    void* field_300;
    void* milestoneBoard;
    void* field_308;
    void* field_30c;
    void* field_310;
    void* pendingNotice;
    void* field_318;
    void* radar;
    void* minimap;
    void* field_324;
    void* eventIcons;
    void* infractions;
    union { unsigned char field_330; unsigned char wideScreenMode; };
};

static_assert(offsetof(FEngHud, field_0) == 0x0);
static_assert(offsetof(FEngHud, field_4) == 0x4);
static_assert(offsetof(FEngHud, featureLow) == 0x18);
static_assert(offsetof(FEngHud, featureHigh) == 0x1c);
static_assert(offsetof(FEngHud, kind) == 0x20);
static_assert(offsetof(FEngHud, screen) == 0x24);
static_assert(offsetof(FEngHud, owner) == 0x28);
static_assert(offsetof(FEngHud, context) == 0x2c);
static_assert(offsetof(FEngHud, field_298) == 0x298);
static_assert(offsetof(FEngHud, stateByte) == 0x2bc);
static_assert(offsetof(FEngHud, hasTurbo) == 0x2bd);
static_assert(offsetof(FEngHud, speedometer) == 0x2c0);
static_assert(offsetof(FEngHud, gaugeCluster) == 0x2c4);
static_assert(offsetof(FEngHud, field_2c8) == 0x2c8);
static_assert(offsetof(FEngHud, shiftLight) == 0x2cc);
static_assert(offsetof(FEngHud, ctsPanel) == 0x2d0);
static_assert(offsetof(FEngHud, field_2d4) == 0x2d4);
static_assert(offsetof(FEngHud, field_2d8) == 0x2d8);
static_assert(offsetof(FEngHud, field_2dc) == 0x2dc);
static_assert(offsetof(FEngHud, field_2e0) == 0x2e0);
static_assert(offsetof(FEngHud, field_2e4) == 0x2e4);
static_assert(offsetof(FEngHud, speedbreaker) == 0x2e8);
static_assert(offsetof(FEngHud, field_2ec) == 0x2ec);
static_assert(offsetof(FEngHud, field_2f0) == 0x2f0);
static_assert(offsetof(FEngHud, raceInformation) == 0x2f8);
static_assert(offsetof(FEngHud, leaderBoard) == 0x2fc);
static_assert(offsetof(FEngHud, field_300) == 0x300);
static_assert(offsetof(FEngHud, milestoneBoard) == 0x304);
static_assert(offsetof(FEngHud, field_308) == 0x308);
static_assert(offsetof(FEngHud, field_30c) == 0x30c);
static_assert(offsetof(FEngHud, field_310) == 0x310);
static_assert(offsetof(FEngHud, pendingNotice) == 0x314);
static_assert(offsetof(FEngHud, field_318) == 0x318);
static_assert(offsetof(FEngHud, radar) == 0x31c);
static_assert(offsetof(FEngHud, minimap) == 0x320);
static_assert(offsetof(FEngHud, field_324) == 0x324);
static_assert(offsetof(FEngHud, eventIcons) == 0x328);
static_assert(offsetof(FEngHud, infractions) == 0x32c);
static_assert(offsetof(FEngHud, field_330) == 0x330);
static_assert(offsetof(FEngHud, wideScreenMode) == 0x330);
static_assert(sizeof(FEngHud::FeatureMask) == 8);

}  // namespace nfs::frontend
