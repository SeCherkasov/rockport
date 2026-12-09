#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/world/vehicles/vehiclerenderconn.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::ai { void* NFS_THISCALL FirstListOwner_410d40(void*); }
namespace nfs::camera { unsigned NFS_THISCALL GetAnchorID_468bc0(void*); }
namespace nfs::math { long double NFS_THISCALL DistanceToStoredPoint(void*, const float*); }

namespace nfs::world {
namespace {
using WeatherWord = unsigned __attribute__((may_alias));
struct __attribute__((may_alias)) WeatherConnection {
    unsigned char unk_00[0x30];
    volatile WeatherWord anchor;
    const float* volatile frame;
};
static_assert(offsetof(WeatherConnection, anchor) == 0x30);
static_assert(offsetof(WeatherConnection, frame) == 0x34);
struct __attribute__((may_alias)) ViewWeather {
    unsigned char unk_00[0x234];
    volatile WeatherWord nearOccluded;
    volatile WeatherWord farOccluded;
    unsigned char unk_23c[0x50];
    volatile float rainAmount;
};
static_assert(offsetof(ViewWeather, nearOccluded) == 0x234);
static_assert(offsetof(ViewWeather, farOccluded) == 0x238);
static_assert(offsetof(ViewWeather, rainAmount) == 0x28c);
struct __attribute__((may_alias)) WeatherView {
    unsigned char unk_00[0x68];
    ViewWeather* volatile weather;
};
static_assert(offsetof(WeatherView, weather) == 0x68);
template<class T> T* Held(T* pointer) {
    asm volatile("" : "+r"(pointer) : : "memory");
    return pointer;
}

__attribute__((always_inline)) inline bool HasRainAmount(ViewWeather& weather) {
    unsigned short status;
    asm volatile("flds %[amount]; fcomps %[zero]; fnstsw %[status]"
        : [status] "=a"(status)
        : [amount] "m"(weather.rainAmount),
          [zero] "m"(*reinterpret_cast<volatile float*>(NFS_AT(sharedFloatZero)))
        : "st");
    return (status & 0x4100u) == 0;
}
enum class RainDistance : unsigned { Outside, Near, Far };
__attribute__((always_inline)) inline RainDistance ClassifyRainDistance(long double distance) {
    unsigned band;
    // Native compares the same wide ST0 first to the outer limit, then to
    // the near limit. Unordered leaves through Outside and pops ST0 once.
    asm volatile("fcoms %[outer]; fnstsw %%ax; testb $5,%%ah; jp 1f;"
        "fcomps %[near]; fnstsw %%ax; testb $5,%%ah; jnp 2f;"
        "movl $2,%[band]; jmp 3f;"
        "1: fstp %%st(0); xorl %[band],%[band]; jmp 3f;"
        "2: movl $1,%[band]; 3:"
        : [band] "=r"(band)
        : "t"(distance),
          [outer] "m"(*reinterpret_cast<volatile float*>(NFS_AT(rdata_008B2F38))),
          [near] "m"(*reinterpret_cast<volatile float*>(NFS_AT(earlySharedFloatTen)))
        : "ax", "cc", "st");
    return static_cast<RainDistance>(band);
}
}  // namespace

bool VehicleRenderConn::ReceivesRainFrom(void* incomingView) {
    auto* const owner = Held(this);
    auto* const view = static_cast<WeatherView*>(incomingView);
    if (!view) return false;
    auto* const weather = Held(view->weather);
    if (!weather || !HasRainAmount(*weather)) return false;
    auto* const mover = Held(ai::FirstListOwner_410d40(view));
    if (!mover) return false;
    auto& state = *reinterpret_cast<WeatherConnection*>(owner);
    // The connection's frame is fresh after the view's mover lookup.
    const float* const point = state.frame + 12;
    const RainDistance distance = ClassifyRainDistance(math::DistanceToStoredPoint(mover, point));
    if (distance == RainDistance::Outside) return false;
    if (distance == RainDistance::Far) {
        const unsigned anchor = state.anchor;
        if (camera::GetAnchorID_468bc0(mover) != anchor)
            return weather->farOccluded == 0;
    }
    return weather->nearOccluded == 0;
}

unsigned VehicleRenderConn::HasRainInViews() {
    auto* const owner = Held(this);
    if (owner->ReceivesRainFrom(reinterpret_cast<void*>(NFS_AT(bss_00919650)))) return 1;
    return owner->ReceivesRainFrom(reinterpret_cast<void*>(NFS_AT(bss_009196C0))) ? 1u : 0u;
}

bool NFS_THISCALL CheckVehicleRenderRain(VehicleRenderConn* owner, void* view) {
    return owner->ReceivesRainFrom(view);
}
unsigned NFS_THISCALL CheckVehicleRenderRainInViews(VehicleRenderConn* owner) {
    return owner->HasRainInViews();
}
}  // namespace nfs::world

NFS_BIND_CODE(0x00744c70, nfs::world::CheckVehicleRenderRain);
NFS_DIAGNOSTIC_CODE(0x00744c70, nfs::world::CheckVehicleRenderRain);
NFS_BIND_CODE(0x00744d10, nfs::world::CheckVehicleRenderRainInViews);
NFS_DIAGNOSTIC_CODE(0x00744d10, nfs::world::CheckVehicleRenderRainInViews);
