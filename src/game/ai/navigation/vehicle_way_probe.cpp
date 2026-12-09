#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/ai/vehicles/aivehicle.h"
#include "game/ai/vehicles/aivehicleworldcollision.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai {
namespace {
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
using GetWayObject = void* NFS_THISCALL(void* self);
using ReadWayForward = void NFS_THISCALL(void* self, float* out);
using ClearWaySegment = bool NFS_STDCALL(const float* from, const float* to);
}  // namespace

struct AIVehicle::WayProbe {
    const float* position;
    float forward[3];
    float ahead[3];
    unsigned char backwards;
};

void AIVehicle::CaptureWayProbe(WayProbe& probe) {
    void* const mover = field_d0;
    probe.position = static_cast<const float*>(
        Slot<GetWayObject>(mover, 0x4)(mover));
    unsigned char* const part = reinterpret_cast<unsigned char*>(this) + 0x4c;
    void* const vehicle = Slot<GetWayObject>(part, 0x4)(part);
    void* const body = Slot<GetWayObject>(vehicle, 0x54)(vehicle);
    Slot<ReadWayForward>(body, 0x34)(body, probe.forward);
}

void AIVehicle::ProjectWayProbe(WayProbe& probe) {
    if (probe.backwards != 0) {
        const float scale = Global<const float>(NFS_AT(earlySharedFloatNegativeFive));
        probe.ahead[0] = static_cast<long double>(probe.forward[0]) * scale + probe.position[0];
        probe.ahead[1] = static_cast<long double>(probe.forward[1]) * scale + probe.position[1];
        probe.ahead[2] = static_cast<long double>(probe.forward[2]) * scale + probe.position[2];
    } else {
        const float scale = Global<const float>(NFS_AT(earlySharedFloatFive));
        probe.ahead[0] = static_cast<long double>(probe.forward[0]) * scale + probe.position[0];
        probe.ahead[1] = static_cast<long double>(probe.forward[1]) * scale + probe.position[1];
        probe.ahead[2] = static_cast<long double>(probe.forward[2]) * scale + probe.position[2];
    }
}

bool NFS_THISCALL AIVehicle::IsWayClear(AIVehicle* self, unsigned char backwards) {
    WayProbe probe;
    probe.backwards = backwards;
    self->CaptureWayProbe(probe);
    self->ProjectWayProbe(probe);
    return ::nfs::Named<ClearWaySegment>(
        &::nfs::ai::AIVehicle_WorldCollision)(probe.position, probe.ahead);
}
}  // namespace nfs::ai

NFS_BIND_CODE(0x00408960, nfs::ai::AIVehicle::IsWayClear);
NFS_DIAGNOSTIC_CODE(0x00408960, nfs::ai::AIVehicle::IsWayClear);
