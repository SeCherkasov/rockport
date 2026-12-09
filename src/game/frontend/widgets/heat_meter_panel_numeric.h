#pragma once
#include "game/frontend/widgets/heat_level_numeric.h"
#include "game/frontend/garage/heat_rating.h"

namespace nfs::frontend {
struct GarageHeatRecord {
    GarageHeatPart part;
    volatile unsigned state;
    volatile unsigned price;
};
struct GaragePanelPublication : HeatLevelPublication {
    virtual void Visibility(void* object, bool visible) = 0;
    virtual void Select(const char* package, unsigned group, unsigned script) = 0;
    virtual bool HasTag(const char* package, unsigned group, unsigned tag) = 0;
    virtual void Caption(const char* package, unsigned object, unsigned hash) = 0;
    virtual int Integer(const char* package, unsigned object, unsigned value) = 0;
    virtual void Text(const char* package, unsigned object, const char* text) = 0;
};
struct GaragePanelRuntime {
    virtual ~GaragePanelRuntime() = default;
    virtual unsigned CategoryLabel(int category) = 0;
    virtual int CategoryCost(unsigned category) = 0;
    virtual GarageHeatRecord* Selected() = 0;
    virtual unsigned Balance() = 0;
    virtual int PendingCost(unsigned category) = 0;
    virtual const char* Localized(unsigned key) = 0;
    virtual unsigned Language() = 0;
};
struct GarageHeatMeterPanel {
    const char* volatile packageName;
    volatile unsigned labelHash;
    volatile unsigned char heldStatePublished;
    volatile unsigned char heldStateEnabled;
    HeatLevelMeterState meter;
    GarageHeatRating& rating;
    GaragePanelRuntime& runtime;
    GaragePanelPublication& publication;
    void Initialize(const char* package);
    void Update(GarageHeatRecord* record, int category, int cost);
    void UpdateArguments(GarageHeatRecord* const&, const int&, const int&);
    void RefreshLabel();
    void SelectRecordState(unsigned state);
    int PublishRecordState(GarageHeatRecord*, unsigned held, unsigned first, unsigned second);
    int PublishRecordStateArguments(GarageHeatRecord*, const unsigned&, const unsigned&, const unsigned&);
private:
    void PointGroupAt(const char* package, unsigned node, unsigned tag);
};
#if defined(__x86_64__)
using HeatMeterPanel = GarageHeatMeterPanel;
#endif
} // namespace nfs::frontend
