#pragma once
#include "game/frontend/garage/heat_rating.h"
namespace nfs::frontend {
struct GarageCostPart {
    GarageHeatPart heat;
    volatile unsigned kind;
    volatile unsigned category;
    volatile unsigned score;
};
struct GarageCostCarrier {
    GarageCostCarrier* volatile next;
    GarageCostCarrier* volatile previous;
    GarageCostPart* volatile selected;
    GarageCostPart* volatile saved;
    volatile unsigned char marked;
};
struct GarageCostRuntime {
    virtual ~GarageCostRuntime() = default;
    virtual unsigned char BackRoom() = 0;
    virtual unsigned char CareerFlags() = 0;
    virtual unsigned char AllowHeat() = 0;
    virtual volatile unsigned& Balance() = 0;
    virtual volatile float* CareerHeat() = 0;
    virtual void ReleaseCategory(unsigned) = 0;
    virtual void ReleasePart(unsigned) = 0;
    virtual void CommitLevel(unsigned category, unsigned kind) = 0;
    virtual void StorePart(GarageCostPart&) = 0;
    virtual void PublishPart(unsigned, void*) = 0;
    virtual void ClearCarriers() = 0;
    virtual void RefreshGarage() = 0;
};
struct GarageCartNumeric {
    GarageCostCarrier& head;
    GarageCostRuntime& runtime;
    GarageHeatRating& rating;
    int PendingCost(int mode);
    void Settle(GarageCostCarrier&, GarageCostPart& held);
    void ApplyPendingParts();
};
} // namespace nfs::frontend
#if defined(__i386__)
namespace nfs::frontend { GarageCostRuntime& LegacyGarageCostRuntime(); }
#endif
