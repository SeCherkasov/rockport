#pragma once

#include "core/original.h"
#include "game/car/render/draw_car_render_service.h"

namespace nfs::car {
// DrawRaceCar extends the accepted DrawCar prefix with the two performance
// bindings and a race interface. Construction borrows, rather than owns, them.
struct __attribute__((may_alias)) DrawRaceCarStorage {
    DrawCarRenderService car;
    unsigned char performanceBindings[8];
    void* volatile raceSource;
};
static_assert(offsetof(DrawRaceCarStorage, raceSource) == 0xc4);
static_assert(sizeof(DrawRaceCarStorage) == 0xc8);

class DrawRaceCarConstruction {
public:
    static void* NFS_THISCALL Initialize(void* storage, void* parameters, unsigned kind);
    static void* Create(void* parameters);
    static void* CreateIncoming(volatile DrawCarWord& incoming);
private:
    static void Construct(void* payload);
    static void ReleaseBase(void* payload);
    static void AllocateAndConstruct(void* payload);
    static void ReleaseAllocation(void* payload);
};
}  // namespace nfs::car
