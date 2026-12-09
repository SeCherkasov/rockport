#include "game/world/original_data/world_object_slots.h"
#include "game/frontend/legacy/frontendrenderingcar.h"
#include "game/frontend/legacy/rideinfo.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
}  // namespace

// 0x00760D50. The two external initializers precede display-state stores
// and publication in the existing intrusive chain. Allocation stays with callers.
__attribute__((force_align_arg_pointer))
FrontEndRenderingCar* NFS_THISCALL FrontEndRenderingCar::Construct(
    FrontEndRenderingCar* self, void* subject, int marker) {
    RideInfo::Initialize(reinterpret_cast<RideInfo*>(
        reinterpret_cast<unsigned char*>(self) + 0x08), ~0u, 0, 0, 0);
    self->field_318 = 0;
    FrontEndRenderingCar::ReinitializeFrom(self, subject);
    self->InitializeDisplayState(marker);
    self->PublishInChain();
    return self;
}

void FrontEndRenderingCar::InitializeDisplayState(int marker) {
    field_31c = marker;
    field_320 = 0;
    field_324 = 0;
    field_328 = 0;
    field_334 = 0.0f;
    field_338 = 0.0f;
    field_33c = 0.0f;
    field_340 = 0.0f;
    field_348 = 0.0f;
    field_34c = 0.0f;
    field_350 = 0.0f;
    field_354 = 0.0f;
    field_35c = 0.0f;
    field_360 = 0.0f;
    field_364 = 0.0f;
    field_368 = 0.0f;
    field_330 = 1.0f;
    field_344 = 1.0f;
    field_358 = 1.0f;
    field_36c = 1.0f;
    field_370 = 1.0f;
    field_374 = 0.0f;
    field_378 = 0.0f;
    field_37c = 0.0f;
    field_380 = 0.0f;
    field_384 = 1.0f;
    field_388 = 0.0f;
    field_38c = 0.0f;
    field_390 = 0.0f;
    field_394 = 0.0f;
    field_398 = 1.0f;
    field_39c = 0.0f;
    field_3a0 = 0.0f;
    field_3a4 = 0.0f;
    field_3a8 = 0.0f;
    field_3ac = 1.0f;
    field_3b0 = 1.0f;
    field_3b4 = 0.0f;
    field_3b8 = 0.0f;
    field_3bc = 0.0f;
    field_3c0 = 0.0f;
    field_3c4 = 1.0f;
    field_3c8 = 0.0f;
    field_3cc = 0.0f;
    field_3d0 = 0.0f;
    field_3d4 = 0.0f;
    field_3d8 = 1.0f;
    field_3dc = 0.0f;
    field_3e0 = 0.0f;
    field_3e4 = 0.0f;
    field_3e8 = 0.0f;
    field_3ec = 1.0f;
    field_3f0 = 1.0f;
    field_3f4 = 0.0f;
    field_3f8 = 0.0f;
    field_3fc = 0.0f;
    field_400 = 0.0f;
    field_404 = 1.0f;
    field_408 = 0.0f;
    field_40c = 0.0f;
    field_410 = 0.0f;
    field_414 = 0.0f;
    field_418 = 1.0f;
    field_41c = 0.0f;
    field_420 = 0.0f;
    field_424 = 0.0f;
    field_428 = 0.0f;
    field_42c = 1.0f;
    field_430 = 1.0f;
    field_434 = 0.0f;
    field_438 = 0.0f;
    field_43c = 0.0f;
    field_440 = 0.0f;
    field_444 = 1.0f;
    field_448 = 0.0f;
    field_44c = 0.0f;
    field_450 = 0.0f;
    field_454 = 0.0f;
    field_458 = 1.0f;
    field_45c = 0.0f;
    field_460 = 0.0f;
    field_464 = 0.0f;
    field_468 = 0.0f;
    field_46c = 1.0f;
    field_470 = 1.0f;
    field_474 = 0.0f;
    field_478 = 0.0f;
    field_47c = 0.0f;
    field_480 = 0.0f;
    field_484 = 1.0f;
    field_488 = 0.0f;
    field_48c = 0.0f;
    field_490 = 0.0f;
    field_494 = 0.0f;
    field_498 = 1.0f;
    field_49c = 0.0f;
    field_4a0 = 0.0f;
    field_4a4 = 0.0f;
    field_4a8 = 0.0f;
    field_4ac = 1.0f;
    field_4b0 = 1.0f;
    field_4b4 = 0.0f;
    field_4b8 = 0.0f;
    field_4bc = 0.0f;
    field_4c0 = 0.0f;
    field_4c4 = 1.0f;
    field_4c8 = 0.0f;
    field_4cc = 0.0f;
    field_4d0 = 0.0f;
    field_4d4 = 0.0f;
    field_4d8 = 1.0f;
    field_4dc = 0.0f;
    field_4e0 = 0.0f;
    field_4e4 = 0.0f;
    field_4e8 = 0.0f;
    field_4ec = 1.0f;
    field_4f0 = 1.0f;
    field_4f4 = 0.0f;
    field_4f8 = 0.0f;
    field_4fc = 0.0f;
    field_500 = 0.0f;
    field_504 = 1.0f;
    field_508 = 0.0f;
    field_50c = 0.0f;
    field_510 = 0.0f;
    field_514 = 0.0f;
    field_518 = 1.0f;
    field_51c = 0.0f;
    field_520 = 0.0f;
    field_524 = 0.0f;
    field_528 = 0.0f;
    field_52c = 1.0f;
    field_530 = 1.0f;
    field_534 = 0.0f;
    field_538 = 0.0f;
    field_53c = 0.0f;
    field_540 = 0.0f;
    field_544 = 1.0f;
    field_548 = 0.0f;
    field_54c = 0.0f;
    field_550 = 0.0f;
    field_554 = 0.0f;
    field_558 = 1.0f;
    field_55c = 0.0f;
    field_560 = 0.0f;
    field_56c = 1.0f;
    field_564 = 0.0f;
    field_568 = 0.0f;
    field_570 = 0.0f;
    field_574 = 1;
    field_578 = 1;
    field_57c = 0;
    field_580 = 0;
    field_584 = 0;
}

void FrontEndRenderingCar::PublishInChain() {
    void* const head = NFS_OBJ(frontendRenderingCarRing, .previous);
    At<void*>(head, 0x00) = this;
    NFS_OBJ(frontendRenderingCarRing, .previous) = this;
    this->field_4 = head;
    this->field_0 = NFS_AT(frontendRenderingCarRing);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00760d50, nfs::frontend::FrontEndRenderingCar::Construct);
NFS_DIAGNOSTIC_CODE(0x00760d50, nfs::frontend::FrontEndRenderingCar::Construct);
