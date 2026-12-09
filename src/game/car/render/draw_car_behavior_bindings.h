#pragma once

#include "game/car/render/draw_car_render_service.h"

namespace nfs::car {
// The id can change during a registry callback; each native test borrows it anew.
struct __attribute__((may_alias)) DrawCarBehaviorMessage {
    volatile DrawCarWord id;
};
static_assert(sizeof(DrawCarBehaviorMessage) == 4);

class DrawCarBehaviorBindings {
public:
    static void NFS_THISCALL RefreshCar(void* storage, const DrawCarBehaviorMessage* message);
    static void NFS_THISCALL RefreshPerformance(void* storage, const DrawCarBehaviorMessage* message);
    static void NFS_THISCALL RefreshRace(void* storage, const DrawCarBehaviorMessage* message);
private:
    static void BindWheelInterfaces(DrawCarRenderService& car);
    static void BindMotionInterface(DrawCarRenderService& car);
    static void BindEquipmentInterfaces(DrawCarRenderService& car);
    static void BindPerformanceInterfaces(void* storage);
};
}  // namespace nfs::car
