#include "core/original_data/shared/shared_float_operands.h"
#include "game/time/published_clock_ticks.h"
#include "game/sim/object_index_storage.h"
#include "game/car/vehicles/helicopter_vehicle_kind.h"
#include "game/camera/motion/camera_shake_rig.h"

#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/camera/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::camera {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

// A float the original loads with `fld DWORD PTR ds:<address>`.
float Constant(unsigned address) { return *::nfs::OpaqueAt<const float>(address); }

template <class T>
T Global(unsigned address) {
    return *::nfs::OpaqueAt<T>(address);
}

using BoolQueryFn = bool NFS_THISCALL(void*);
using PointerQueryFn = void* NFS_THISCALL(void*);

// Native 470B03..470B5B: translate across/along, then two angular channels.
constexpr float kHelicopterRates[] = {3.141f, 2.971f, 0.84234f, 0.92345f};
constexpr float kHelicopterAmplitudes[] = {0.01f, 0.05f, 1.1f, 2.7f};

float SquareRootInline(float value) {
    float result;
    __asm__("fsqrt" : "=t"(result) : "0"(value));
    return result;
}

void* const* VirtualTableOf(const void* object) {
    return *reinterpret_cast<void* const* const*>(object);
}

// Keep the request's three plain pointer samples, without changing the
// existing controller field's volatile access policy for other operations.
CameraShakeRig* LoadRig(const CameraShakeController* controller) {
    CameraShakeRig* rig;
    __builtin_memcpy(&rig,
                     reinterpret_cast<const unsigned char*>(controller) + 0x1c,
                     sizeof rig);
    return rig;
}

}  // namespace

struct CameraShakeController::RadialRequest {
    CameraShakeController* controller;
    void* target;
    const float& amount;
    const bool& alternate;

    void PublishFrom(void* entry) const;
};

void CameraShakeController::RadialRequest::PublishFrom(void* entry) const {
    void* const* const table = VirtualTableOf(entry);
    if (reinterpret_cast<BoolQueryFn*>(table[0x88u / 4u])(entry)) {
        void* const tag =
            reinterpret_cast<PointerQueryFn*>(table[0x44u / 4u])(entry);
        if (*static_cast<unsigned*>(tag) == ::nfs::car::HelicopterVehicleKind()) {
            void* const place = reinterpret_cast<PointerQueryFn*>(
                VirtualTableOf(entry)[0xcu / 4u])(entry);
            unsigned char* const frame =
                reinterpret_cast<unsigned char*>(LoadRig(controller));

            const float across =
                At<float>(place, 0x8u) - At<float>(frame, 0x40u);
            const float along =
                -At<float>(place, 0x0u) - At<float>(frame, 0x44u);
            const float distance =
                SquareRootInline(along * along + across * across);

            if (distance < Constant(NFS_AT(rdata_008945C8))) {
                const float fall =
                    (Constant(NFS_AT(sharedUnitAndBaseInterface)) -
                     distance * Constant(NFS_AT(sharedFloat0p025))) * amount;

                ::nfs::StoreWord(frame, 0x70u, kHelicopterRates[0]);
                ::nfs::StoreWord(frame, 0x7cu, kHelicopterRates[3]);
                At<float>(frame, 0x74u) = kHelicopterRates[1];
                At<float>(frame, 0x78u) = kHelicopterRates[2];

                unsigned char* const spin =
                    reinterpret_cast<unsigned char*>(LoadRig(controller)) + 0x80u;
                for (unsigned channel = 0; channel < 4; ++channel)
                    At<float>(spin, channel * sizeof(float)) = kHelicopterAmplitudes[channel] * fall;

                const float ticks =
                    alternate ? static_cast<float>(Global<int>(NFS_AT(publishedWorldClockTicks)))
                              : static_cast<float>(Global<int>(NFS_AT(publishedWallClockTicks)));
                ::nfs::camera::ApplyCameraShakeRig(
                    LoadRig(controller), target,
                    ticks * Constant(NFS_AT(sharedQuarterMillisecond)), 1.0f);
            }
        }
    }
}

// 470A60: the cursor advances independently while callbacks may change the
// global list base/count. Each entry keeps its complete numeric publication.
void NFS_THISCALL CameraShakeController::SubmitRadial(
    CameraShakeController* self, void* target, float amount, bool alternate) {
    if (!(amount > Constant(NFS_AT(sharedFloatZero)))) {
        return;
    }

    void** cursor = Global<void**>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::WordsOffset(4u)));
    if (cursor == Global<void**>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::WordsOffset(4u))) + Global<unsigned>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::CountOffset(4u)))) {
        return;
    }

    const RadialRequest request{self, target, amount, alternate};
    for (;;) {
        request.PublishFrom(*cursor);

        void** const base = Global<void**>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::WordsOffset(4u)));
        const unsigned count = Global<unsigned>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::CountOffset(4u)));
        ++cursor;
        if (cursor == base + count) {
            break;
        }
    }
}

}  // namespace nfs::camera

NFS_BIND_CODE(0x00470a60, nfs::camera::CameraShakeController::SubmitRadial);
NFS_DIAGNOSTIC_CODE(0x00470a60, nfs::camera::CameraShakeController::SubmitRadial);
