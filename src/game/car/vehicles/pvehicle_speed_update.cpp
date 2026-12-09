#include "game/car/vehicles/pvehicle.h"
#include "game/car/vehicles/vehicle_speed.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::car {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x00669230. Thiscall, no stack words, bare `ret`. Without a body from
// the interface at +0x2C (slot 0x54) or a part at +0xEC, the words
// +0x134..+0x13C, +0x12C, +0x11C and +0x120 are zeroed. Otherwise the
// body's slot 0x24 vector is copied to +0x134 and handed back through slot
// 0xA4 with 0; +0x12C takes the table arctangent (0x005CB5D0) of +0x134
// against the magnitude of +0x13C, and +0x11C the body's slot 0x2C. When
// the dot product of the body's slot 0x24 vector with the part's slot 0x98
// vector is below zero (mask 0x05 with `jp`: an incomparable one is not),
// +0x11C is negated; +0x120 takes its magnitude. The zero is 0x00890968.
using SpeedBodyFn = void* NFS_THISCALL(void* self);
using SpeedVectorFn = const float* NFS_THISCALL(void* self);
using SpeedStoreFn = void NFS_THISCALL(void* self, void* vector, int flag);
using SpeedValueFn = float NFS_THISCALL(void* self);

void NFS_THISCALL PVehicle::UpdateSpeed(void* self) {
    unsigned char* const at = static_cast<unsigned char*>(self);
    void* const face = at + 0x2c;
    void* const body = Slot<SpeedBodyFn>(face, 0x54)(face);
    struct Source final : VehicleSpeedSource {
        void* owner;
        void* body;
        const float* Forward() override {
            return Slot<SpeedVectorFn>(body, 0x24)(body);
        }
        void PublishVelocity(float* velocity) override {
            Slot<SpeedStoreFn>(body, 0xa4)(body, velocity, 0);
        }
        math::Calculation Speed() override {
            return Slot<SpeedValueFn>(body, 0x2c)(body);
        }
        const float* PartForward() override {
            void* const part = At<void*>(owner, 0xec);
            return Slot<SpeedVectorFn>(part, 0x98)(part);
        }
    } source;
    source.owner = self;
    source.body = body;
    VehicleSpeedSource* const available =
        body == nullptr || At<void*>(at, 0xec) == nullptr ? nullptr : &source;
    UpdateVehicleSpeed({At<float>(at, 0x11c), At<float>(at, 0x120),
                        At<float>(at, 0x12c), reinterpret_cast<float*>(at + 0x134)},
                       available);
}
}  // namespace nfs::car

NFS_BIND_CODE(0x00669230, nfs::car::PVehicle::UpdateSpeed);
NFS_DIAGNOSTIC_CODE(0x00669230, nfs::car::PVehicle::UpdateSpeed);
