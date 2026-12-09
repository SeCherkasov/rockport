#include "game/time/published_clock_ticks.h"
#include "game/sim/object_index_storage.h"
#include "game/camera/controllers/camera_vehicle_watch.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::camera {
void* InvertRigidTransform_6bde60(void* result, const void* source);;
using InvertRigidTransform_6bde60Fn = void*(void* result, const void* source);;
}  // namespace nfs::camera

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
}  // namespace nfs::world



// PickVehicle, zCamera.obj.

// zCamera.obj: picking the vehicle a camera watcher keeps in view.

namespace nfs::world {
namespace {

constexpr float kAcquireVehicleLimits[] = {0.8f, 10.0f, 4.0f, 20.0f, -5.0f, -40.0f};
constexpr float kKeepVehicleLimits[] = {0.6f, 20.0f, 8.0f, 40.0f, -2.0f, -60.0f};

const float* AcquireVehicleLimits() {
    return kAcquireVehicleLimits;
}

const float* KeepVehicleLimits() {
    return kKeepVehicleLimits;
}

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x0047A490, 256 bytes. The camera matrix (0x0046A040) is inverted
// (0x006BDE60). A kept vehicle +4 that is no longer inside the view with the
// limits 0x008ED43C (0x0047A2F0) is dropped. Unless it was picked (+8, a
// [0x00925AE8] tick; 0x7FFFFFFF means never) less than [0x00894820] seconds
// ago (ticks times [0x00890984]), the vehicles of [0x0092CE9C] (count
// [0x0092CEA4], end re-read each step) are searched: the first one that
// answers slot 0x88, is not the kept one, and is inside with the limits
// 0x008ED424 becomes +4 with +8 the tick now. +0xC tells whether one is
// kept. Thiscall, plain `ret`.
using Watch47a490InvertFn = void* (float* out, const float* in);
using Watch47a490InsideFn = bool NFS_THISCALL(void* self,
                                              const float* matrix,
                                              void* vehicle,
                                              const void* limits);
using Watch47a490ActiveFn = bool NFS_THISCALL(void* self);

void NFS_THISCALL PickVehicle_47a490(void* self) {
    unsigned char* const at = static_cast<unsigned char*>(self);
    alignas(16) float camera[16];
    ::nfs::camera::ComposeWatchedCameraFrame(
        static_cast<const ::nfs::camera::CameraVehicleWatch*>(self), camera);
    alignas(16) float view[16];
    ::nfs::Named<::nfs::camera::InvertRigidTransform_6bde60Fn>(&::nfs::camera::InvertRigidTransform_6bde60)(view, camera);
    if (At<void*>(at, 0x4) != nullptr &&
        !::nfs::CodeAt<Watch47a490InsideFn>(0x0047a2f0u)(
            self, view, At<void*>(at, 0x4),
            KeepVehicleLimits())) {
        At<void*>(at, 0x4) = nullptr;
    }
    const int picked = At<int>(at, 0x8);
    bool search = true;
    if (picked != 0 && picked != 0x7fffffff) {
        const int ticks = NFS_OBJ(publishedWorldClockTicks) - picked;
        const long double age =
            static_cast<long double>(ticks) * NFS_OBJ(sharedQuarterMillisecond);
        search = !(age < NFS_OBJ(rdata_00894820, .field_00));
    }
    if (search) {
        for (void** entry = Global<void**>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::WordsOffset(4u)));
             entry != Global<void**>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::WordsOffset(4u))) +
                          Global<unsigned>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::CountOffset(4u)));
             ++entry) {
            void* const vehicle = *entry;
            if (!Slot<Watch47a490ActiveFn>(vehicle, 0x88)(vehicle)) {
                continue;
            }
            void* const kept = At<void*>(at, 0x4);
            if (kept != nullptr && vehicle == kept) {
                continue;
            }
            if (::nfs::CodeAt<Watch47a490InsideFn>(0x0047a2f0u)(
                    self, view, vehicle,
                    AcquireVehicleLimits())) {
                At<void*>(at, 0x4) = vehicle;
                At<int>(at, 0x8) = NFS_OBJ(publishedWorldClockTicks);
                break;
            }
        }
    }
    At<unsigned char>(at, 0xc) = At<void*>(at, 0x4) != nullptr ? 1 : 0;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0047a490, nfs::world::PickVehicle_47a490);
NFS_DIAGNOSTIC_CODE(0x0047a490, nfs::world::PickVehicle_47a490);
