#pragma once

#include "core/original.h"
#include "game/car/render/draw_car_render_service.h"

namespace nfs::car {
struct __attribute__((may_alias)) DrawPerformanceCarStorage {
    DrawCarRenderService car;
    void* volatile primaryBinding;
    void* volatile secondaryBinding;

    void FillPacket(CarServicePacket& packet);
    static void NFS_THISCALL Service(DrawPerformanceCarStorage* draw,
                                    CarServicePacket* packet);

private:
    bool CapturePerformanceState(CarServicePacket& packet);
    void PublishPerformanceLevels(CarServicePacket& packet);
};
static_assert(offsetof(DrawPerformanceCarStorage, primaryBinding) == 0xbc);
static_assert(offsetof(DrawPerformanceCarStorage, secondaryBinding) == 0xc0);
static_assert(sizeof(DrawPerformanceCarStorage) == 0xc4);

class DrawPerformanceCarConstruction {
public:
    static void* NFS_THISCALL Initialize(void* storage, void* parameters, unsigned kind);
private:
    static void Construct(void* payload);
    static void ReleaseBase(void* payload);
};

// Each factory borrows its original parameter cell until allocation succeeds.
class DrawCarFactories {
public:
    static void* CreateTraffic(void* parameters);
    static void* CreateKind6(void* parameters);
    static void* CreateKind3(void* parameters);
    static void* CreateIncoming(volatile DrawCarWord& parameters, unsigned kind);
private:
    static void AllocateAndConstruct(void* payload);
    static void ReleaseAllocation(void* payload);
};
}  // namespace nfs::car
