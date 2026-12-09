#pragma once

#include "game/frontend/screens/base_screen.h"
#include "game/frontend/widgets/slider_row_list.h"
#include "game/frontend/widgets/two_stage_slider.h"
#include <cstddef>

namespace nfs::frontend {

// UIOLGameRoomCarSelect: the allocation at 563B90 is exactly 1D0 bytes.
// The ring owns its 16-byte nodes; record payloads and the car database are borrowed.
struct __attribute__((may_alias)) OnlineRoomCarSelection {
    struct Link { Link* next; Link* previous; };
    struct CarNode {
        Link link;
        unsigned payload;
        unsigned char flag;
        unsigned char unk_0d[3];
    };

    BaseScreen base;
    Link cars;
    Link* selectedCar;
    unsigned unk_38;
    unsigned selectedPayload;
    void* database;
    SliderRowList choices;
    unsigned categoryMask;
    unsigned position;
    unsigned carCount;
    TwoStageSlider firstStat;
    TwoStageSlider secondStat;
    TwoStageSlider thirdStat;

    OnlineRoomCarSelection* Initialize(void* setup);
    void Destroy();
    OnlineRoomCarSelection* Delete(const volatile unsigned& flags);
    static OnlineRoomCarSelection* Create(void* const volatile& setup);
    void Setup();
    void RebuildCars();
    void AppendBonusCars();
    bool SelectPayload(unsigned payload);
    unsigned SelectPayloadRaw(unsigned payload);
    void PreviousCategory();
    void Advance(const volatile unsigned& forward);
    void RefreshPreview();
    void RefreshCarLabel();
    void RefreshStatistics();
    void HandleArrow(void* const volatile& message);
    void Notify(unsigned message, unsigned first, unsigned second, unsigned third);
    struct StatisticsArguments {
        const char* package;
        TwoStageSlider* first;
        TwoStageSlider* second;
        TwoStageSlider* third;
    };
    static void InitializeStatistics(const volatile StatisticsArguments& arguments);

private:
    struct Lifetime;
    struct Factory;
    static void ConstructBody(void* state);
    static void DestroyBody(void* state);
    static void Unwind(void* state);
    static void ReleaseStage(void* state);
    static void CreateBody(void* state);
    static void ReleaseAllocation(void* state);
    void ClearCars();
    void AppendCar(unsigned payload);
    void StepCategory(bool forward);
    void BuildChoiceRows();
    void SelectInitialPayload();
    void PublishCounters();
    void NotifySelection();
    void Finish();
    void SelectAndClear(const char* package, unsigned group, unsigned entry);
    void Publish(unsigned group, unsigned entry);
};

static_assert(sizeof(OnlineRoomCarSelection::CarNode) == 0x10);
static_assert(sizeof(OnlineRoomCarSelection) == 0x1d0);
static_assert(offsetof(OnlineRoomCarSelection, cars) == 0x2c);
static_assert(offsetof(OnlineRoomCarSelection, selectedCar) == 0x34);
static_assert(offsetof(OnlineRoomCarSelection, selectedPayload) == 0x3c);
static_assert(offsetof(OnlineRoomCarSelection, database) == 0x40);
static_assert(offsetof(OnlineRoomCarSelection, choices) == 0x44);
static_assert(offsetof(OnlineRoomCarSelection, categoryMask) == 0xf8);
static_assert(offsetof(OnlineRoomCarSelection, position) == 0xfc);
static_assert(offsetof(OnlineRoomCarSelection, carCount) == 0x100);
static_assert(offsetof(OnlineRoomCarSelection, firstStat) == 0x104);
static_assert(offsetof(OnlineRoomCarSelection, secondStat) == 0x148);
static_assert(offsetof(OnlineRoomCarSelection, thirdStat) == 0x18c);

} // namespace nfs::frontend
