#pragma once
#include "game/frontend/garage/selection_timing.h"
#include "game/frontend/widgets/heat_meter_panel_numeric.h"
#include "game/frontend/widgets/widget_numeric.h"
#include "game/car/powertrain/powertrain_rating_services.h"
#include "game/attrib/vehicle/tuning_readback_numeric.h"

namespace nfs::frontend {
struct SelectionPart {
    void* object;
    GarageHeatRecord* heatRecord;
    volatile unsigned key;
};
struct SelectionPartsRow {
    SelectionPart* volatile part;
    volatile unsigned option;
};
struct SelectionPartsScreen;
struct SelectionPartsServices {
    virtual ~SelectionPartsServices() = default;
    virtual void RefreshMenu() = 0;
    virtual unsigned Count() = 0;
    virtual unsigned char BackRoom() = 0;
    virtual SelectionPart* Current() = 0;
    virtual bool HasInstalled(SelectionPart*) = 0;
    virtual void* Installed(unsigned key) = 0;
    virtual int Mode() = 0;
    virtual int Cost(int mode, unsigned key, void* installed) = 0;
    virtual unsigned Index(SelectionPartsRow*) = 0;
    virtual void RefreshSelection() = 0;
    virtual void BaseMessage(unsigned, void*, void*, void*) = 0;
};
struct SelectionPartsScreen {
    volatile unsigned windowCount;
    volatile unsigned category;
    volatile unsigned closeTick;
    volatile unsigned char closePending;
    SelectionPartsRow* volatile selected;
    const volatile unsigned& profileFlags;
    const volatile unsigned char& forceCost;
    const volatile float& costScale;
    const SelectionClock& clock;
    GarageHeatMeterPanel& details;
    SelectionPartsServices& services;
    void Rebuild();
    void HandlePreviewTick();
    void HandleTimingMessage(unsigned, void* const&, void* const&, void* const&);
};
struct SelectionPaintServices {
    virtual ~SelectionPaintServices() = default;
    virtual void PublishTitle() = 0;
    virtual SelectionPart* Current() = 0;
    virtual unsigned Slot() = 0;
    virtual void PublishPart(unsigned slot, void* record) = 0;
};
struct SelectionPaintScreen {
    SelectionPartsScreen& parts;
    SelectionPaintServices& services;
    void RefreshHeader();
    void PublishPreviewWhenDue();
};
struct SelectionGarageRow {
    volatile unsigned handle;
    volatile unsigned char blocked;
    void* object;
};
struct SelectionGarageServices {
    virtual ~SelectionGarageServices() = default;
    virtual bool PreviewReady() = 0;
    virtual void QueueReady() = 0;
    virtual void InitializeRide() = 0;
    virtual void Preview(unsigned handle, int player) = 0;
    // Integer database/controller/dialog routing after the numerical gate.
    virtual void Accept(unsigned controller) = 0;
};
struct SelectionGarageScreen {
    SelectionGarageRow* volatile selected;
    volatile unsigned selectionTick;
    volatile unsigned char readyPending;
    volatile int player;
    const SelectionClock& clock;
    SelectionGarageServices& services;
    void UpdateCarPreview();
    void AcceptCar(unsigned controller);
};
struct SelectionRideServices {
    virtual ~SelectionRideServices() = default;
    virtual void InitializeRide() = 0;
    virtual void BuildAndShow(void* record) = 0;
};
struct SelectionRideScreen {
    volatile int previewTick;
    void* volatile previewRecord;
    const SelectionClock& clock;
    SelectionRideServices& services;
    void PreviewSelectedRide();
};
struct SelectionHudServices {
    virtual ~SelectionHudServices() = default;
    virtual void HideEmpty() = 0;
    virtual void PublishOptionalLabel(SelectionPart*) = 0;
    virtual void RefreshTachometer() = 0;
    virtual void RefreshColors() = 0;
    virtual void PublishPart(unsigned index, void* record) = 0;
    virtual void PublishTitle(SelectionPart*) = 0;
};
struct SelectionHudScreen {
    SelectionPartsScreen& parts;
    SelectionHudServices& services;
    volatile int tachometerCeiling;
    void Refresh();
    void PublishTachometerCeiling(math::Calculation redline);
    void PublishTachometerCeiling(const car::PowertrainCollection& vehicle,
                                 const car::PowertrainRatingServices&);
};
void PublishSelectionPerformanceMeter(TwoStageSlider&, const volatile unsigned* share);
struct SelectionPerformanceRecord {
    volatile unsigned collection;
    volatile unsigned char wideIndex;
};
struct SelectionPerformanceServices {
    virtual ~SelectionPerformanceServices() = default;
    virtual unsigned Highlighted() = 0;
    virtual SelectionPerformanceRecord* Record(unsigned key) = 0;
    virtual void* BindPhysics(unsigned collection) = 0;
    virtual void ApplyCustomization(unsigned char index, void* handle) = 0;
    virtual void Release(void* handle) = 0;
};
void PublishSelectionPerformance(SelectionPerformanceServices&, attrib::TuningReadbackSource&,
    const attrib::TuningReadbackData&, TwoStageSlider& acceleration,
    TwoStageSlider& topSpeed, TwoStageSlider& handling);
math::Calculation ReadSelectionRedline(const car::PowertrainCollection&,
                                      const car::PowertrainRatingServices&);
int SelectionTachometerCeiling(math::Calculation redline);
struct SelectionTachometerServices {
    virtual ~SelectionTachometerServices() = default;
    virtual void* IndexOwner() = 0;
    virtual int Index(void*, unsigned key) = 0;
    virtual bool Turbo() = 0;
};
struct SelectionTachometerArt {
    const char* indexName;
    const char* linesFormat;
    const char* fillFormat;
    const char* needleFormat;
    const char* turboLinesFormat;
    const char* turboNeedleFormat;
};
void RefreshSelectionTachometer(const char* const volatile& package, int ceiling,
    const SelectionTachometerArt&, SelectionTachometerServices&, GaragePanelPublication&);
void RefreshSelectionTachometerByRedline(const char* const volatile& package,
    const car::PowertrainCollection&, const car::PowertrainRatingServices&,
    const SelectionTachometerArt&, SelectionTachometerServices&, GaragePanelPublication&);
} // namespace nfs::frontend
