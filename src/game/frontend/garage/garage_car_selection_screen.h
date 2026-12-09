#pragma once

#include "core/original.h"
#include "game/frontend/screens/base_screen.h"
#include "game/frontend/widgets/array_scroller.h"
#include "game/frontend/widgets/two_stage_slider.h"

namespace nfs::frontend {

// Native outer table 8B8028 and inline scroller table 8B801C.
// Factory 571680 proves the complete 0x1b8-byte allocation.
struct __attribute__((may_alias)) GarageCarSelectionScreen {
    BaseScreen base;
    ArrayScroller cars;
    TwoStageSlider acceleration;
    TwoStageSlider topSpeed;
    TwoStageSlider handling;
    void* previewRecord;
    int previewTick;
    unsigned char selectionRequested;
    unsigned char unk_1b5[3];

    GarageCarSelectionScreen* Initialize(void* setup);
    void Destroy();
    GarageCarSelectionScreen* Delete(const volatile unsigned& flags);
    static GarageCarSelectionScreen* Create(void* const volatile& setup);
    void BuildIcons();
    void RebuildCars();
    void PublishSelection();
    void RefreshBoard();
    static void NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
        PublishPerformance(GarageCarSelectionScreen*);
    void HandleMessage(const volatile unsigned* arguments);
    int FilterAction(unsigned key, int value);

private:
    struct Lifetime;
    struct PerformanceUpdate;
    static void BlendSelectedPerformance(void*);
    static void ReleasePerformanceHandle(void*);
    static void PublishPerformanceMeter(TwoStageSlider*, const volatile unsigned*);
    static void __attribute__((naked, noipa)) NFS_THISCALL ClampPerformanceBits(TwoStageSlider*, unsigned);
    struct Allocation;
    struct RowConstruction;
    static void ConstructBody(void*);
    static void ReleaseOne(void*);
    static void ReleaseRemaining(void*);
    static void AllocateBody(void*);
    static void ReleaseAllocation(void*);
    static void ConstructRow(void*);
    static void ReleaseRow(void*);
    void* MakeRow(void* record, bool empty);
    void BindPerformanceBars();
    void ResetGaragePreview();
    void ShowDefaultRide();
    void PreviewSelectedRide();
    void LeaveGarage();
    void ConfirmSale();
    void SellSelectedCar();
    void OpenSelectedCar();
    void PublishCounts();
};
static_assert(sizeof(GarageCarSelectionScreen) == 0x1b8);
static_assert(offsetof(GarageCarSelectionScreen, cars) == 0x2c);
static_assert(offsetof(GarageCarSelectionScreen, acceleration) == 0xe0);
static_assert(offsetof(GarageCarSelectionScreen, topSpeed) == 0x124);
static_assert(offsetof(GarageCarSelectionScreen, handling) == 0x168);
static_assert(offsetof(GarageCarSelectionScreen, previewRecord) == 0x1ac);
static_assert(offsetof(GarageCarSelectionScreen, previewTick) == 0x1b0);
static_assert(offsetof(GarageCarSelectionScreen, selectionRequested) == 0x1b4);

} // namespace nfs::frontend
