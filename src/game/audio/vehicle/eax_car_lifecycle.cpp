#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "game/audio/vehicle/eax_car.h"
#include "game/audio/vehicle/eax_car_factory_descriptor.h"
#include "game/audio/vehicle/wheel_surface_handle.h"
#include "game/audio/legacy/audiomem.h"

#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/audio/original_data/objects.h"

namespace nfs::audio {
void NFS_THISCALL Clear_4d9250(void* self);
void Free_4b8760(void* block);
namespace {
struct Lifetime {
    EaxCar* car;
    volatile int stage;
};

void RestoreBase(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    lifetime.stage = -1;
    static_cast<volatile EaxCar*>(lifetime.car)->vtable =
        reinterpret_cast<void*>(NFS_AT_INT(soundObjectBaseDispatch));
}

void ClearBase(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    static_cast<volatile EaxCar*>(lifetime.car)->vtable =
        reinterpret_cast<void*>(NFS_AT_INT(rdata_008985D0, 0x44));
    Clear_4d9250(lifetime.car);
}

void ReleaseCredit(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    const int stage = lifetime.stage;
    lifetime.stage = stage - 1;
    if (stage == 6) {
        RestoreBase(payload);
    } else if (stage == 5) {
        lifetime.car->engineReference.Release();
    } else if (stage == 4) {
        lifetime.car->turboAudio.Release();
    } else if (stage == 3) {
        lifetime.car->sampleSelection.Release();
    } else if (stage == 2) {
        lifetime.car->engineAudio.Release();
    } else if (stage == 1) {
        lifetime.car->attributes.Release();
    } else {
        // Constructor state 0 / destructor state 0: native 4e53b0.
        // Its own cleanup restores 8967fc even when clearing the lists fails.
        platform::RunWithRuntimeCleanup(ClearBase, RestoreBase, payload);
    }
}

void UnwindCredits(void* payload) {
    if (static_cast<Lifetime*>(payload)->stage >= 0) {
        platform::RunWithRuntimeCleanup(ReleaseCredit, UnwindCredits, payload);
    }
}

void ConstructCar(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    auto* const car = lifetime.car;
    auto* const stores = static_cast<volatile EaxCar*>(car);
    stores->unk_04 = 0;
    stores->unk_08 = 0;
    stores->controlFactory = nullptr;
    stores->factoryOwner = nullptr;
    stores->unk_14 = 0;
    stores->links = nullptr;
    stores->controls = nullptr;
    stores->controlCount = 0;
    stores->remapState = 0;
    stores->record = nullptr;
    stores->unk_3c = 0;
    stores->unk_40 = 0;
    lifetime.stage = 0;  // 4eb65a: completed list base, before the first handle.
    stores->vtable = reinterpret_cast<void*>(NFS_AT_INT(rdata_00899090));
    stores->unk_44 = 0;
    handles::InitializeWithFallback(car->attributes, nullptr, 0xa8);

    lifetime.stage = 1;
    stores->unk_5c = 0;
    stores->unk_78 = 0;
    stores->unk_7c = 0;
    stores->unk_80 = 0;
    stores->unk_c8 = 0;
    handles::InitializeWithFallback(car->engineAudio, nullptr, 0xa8);
    lifetime.stage = 2;
    handles::InitializeWithFallback(car->sampleSelection, nullptr, 0x58);
    lifetime.stage = 3;
    handles::InitializeWithFallback(car->turboAudio, nullptr, 0x20);
    lifetime.stage = 4;
    handles::InitializeWithFallback(car->engineReference, nullptr, 0x10);

    stores->kind = 2;
    stores->unk_ac = 2;
    stores->unk_44 = 0;
    stores->unk_78 = 0;
    stores->unk_7c = 0;
    stores->unk_c8 = 0;
    stores->unk_5c = 0;
    stores->unk_74 = 0;
    stores->unk_b4 = 0;
    stores->unk_b8 = 0;
    stores->unk_bc = 0;
    stores->unk_c0 = 0;
    lifetime.stage = -1;
}

void DestroyCar(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    auto* const car = lifetime.car;
    static_cast<volatile EaxCar*>(car)->vtable =
        reinterpret_cast<void*>(NFS_AT_INT(rdata_00899090));
    lifetime.stage = 5;
    Clear_4d9250(car);
    lifetime.stage = 4;
    car->engineReference.Release();
    lifetime.stage = 3;
    car->turboAudio.Release();
    lifetime.stage = 2;
    car->sampleSelection.Release();
    lifetime.stage = 1;
    car->engineAudio.Release();
    lifetime.stage = 0;
    car->attributes.Release();
    static_cast<volatile EaxCar*>(car)->vtable =
        reinterpret_cast<void*>(NFS_AT_INT(rdata_008985D0, 0x44));
    lifetime.stage = 6;  // 4eb7a5: only final base-table restoration remains.
    Clear_4d9250(car);
    RestoreBase(payload);
}

struct Creation {
    EaxCar* car;
    volatile bool armed;
};
void InitializeAllocation(void* payload) {
    auto& creation = *static_cast<Creation*>(payload);
    creation.car->Initialize();
    creation.armed = false;
}
void ReleaseFailedAllocation(void* payload) {
    auto& creation = *static_cast<Creation*>(payload);
    if (creation.armed) {
        creation.armed = false;
        // Native 86d360 uses 4b8760, not the deleting destructor's pool free.
        Free_4b8760(creation.car);
    }
}
}  // namespace

EaxCar* EaxCar::Initialize() {
    Lifetime lifetime{this, -1};
    platform::RunWithRuntimeCleanup(ConstructCar, UnwindCredits, &lifetime);
    return this;
}

void EaxCar::Destroy() {
    Lifetime lifetime{this, -1};
    platform::RunWithRuntimeCleanup(DestroyCar, UnwindCredits, &lifetime);
}

EaxCar* EaxCar::Delete(unsigned flags) {
    Destroy();
    if ((flags & 1u) != 0) {
        Free(this);
    }
    return this;
}

EaxCar* EaxCar::Create() {
    const auto& descriptor = static_cast<const volatile EaxCarFactoryDescriptor&>(GetEaxCarFactoryDescriptor());
    const char* const label = descriptor.className;
    auto* const car = static_cast<EaxCar*>(Alloc(0x120, label, 0));
    if (car == nullptr) {
        return nullptr;
    }
    Creation creation{car, true};
    platform::RunWithRuntimeCleanup(InitializeAllocation, ReleaseFailedAllocation, &creation);
    return car;
}
}  // namespace nfs::audio
