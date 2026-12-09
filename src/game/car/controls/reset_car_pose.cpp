#include "game/car/legacy/resetcar.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::memory {
void* BumpAllocate(unsigned size);
}

namespace nfs::car {
namespace {
template<class T> volatile T& At(const void* base, unsigned offset) {
    typedef T Alias __attribute__((may_alias));
    return *reinterpret_cast<volatile Alias*>(
        reinterpret_cast<unsigned>(base) + offset);
}
template<class Fn> Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(At<void*>(object, 0), offset);
}
using PositionFn = const unsigned* NFS_THISCALL(void* self);
using AcceptFn = unsigned char NFS_THISCALL(void* self, const unsigned* where,
                                          unsigned second);
using AllocateFn = void*(unsigned size);
using EventFn = void* NFS_THISCALL(void* self, unsigned owner,
                                  unsigned a0, unsigned a1, unsigned a2,
                                  unsigned b0, unsigned b1, unsigned b2);
using TimerFn = void NFS_THISCALL(void* self, int mode, unsigned seconds);
} // namespace

void ResetCar::CaptureResetOrigin(ResetPoseOperation& operation) {
    void* const body = At<void*>(this, 0x34);
    const unsigned* const position = Slot<PositionFn>(body, 0x60)(body);
    // The old pose is a three-DWORD snapshot before model acceptance. These
    // are raw words even when the position payload contains float bit patterns.
    operation.priorPosition[0] = At<unsigned>(position, 0);
    operation.priorPosition[1] = At<unsigned>(position, 4);
    operation.priorPosition[2] = At<unsigned>(position, 8);
}

bool ResetCar::AcceptResetPose(const ResetPoseOperation& operation) {
    void* const model = At<void*>(this, 0x48);
    return Slot<AcceptFn>(model, 0x68)(model, operation.where, operation.second) != 0;
}

void ResetCar::PublishResetEvent(const ResetPoseOperation& operation) {
    void* const event = Named<AllocateFn>(&memory::BumpAllocate)(0x24);
    if (event != nullptr) {
        // Allocation can change the body and destination payload. Consume both
        // only here; the origin snapshot remains the one taken before accept.
        CodeAt<EventFn>(0x006259a0u)(
            event, At<unsigned>(At<void*>(this, 0x34), 0x8),
            operation.priorPosition[0], operation.priorPosition[1],
            operation.priorPosition[2], At<unsigned>(operation.where, 0),
            At<unsigned>(operation.where, 4), At<unsigned>(operation.where, 8));
    }
}

void ResetCar::CompleteResetPose(unsigned char quick) {
    At<unsigned>(this, 0x58) = 0;
    At<int>(this, 0x5c) = -1;
    At<unsigned>(this, 0x54) = 0;
    void* const timer = At<void*>(this, 0xf0);
    if (timer != nullptr)
        Slot<TimerFn>(timer, 0x10)(timer, quick == 0 ? 2 : 1, 0x40000000u);
}

bool ResetCar::ResetToPose(const unsigned* where, unsigned second,
                          unsigned char quick) {
    ResetPoseOperation operation;
    operation.where = where;
    operation.second = second;
    operation.quick = quick;
    CaptureResetOrigin(operation);
    if (!AcceptResetPose(operation))
        return false;
    PublishResetEvent(operation);
    CompleteResetPose(operation.quick);
    return true;
}

// 6A45F0: the established bool thiscall entry has three stack words, with the
// third consumed as a byte. The direct source clients observe only the bool.
bool NFS_THISCALL ResetCar::ResetToPoseEntry(void* self, const unsigned* where,
                                           unsigned second, unsigned char quick) {
    return static_cast<ResetCar*>(self)->ResetToPose(where, second, quick);
}
} // namespace nfs::car

NFS_BIND_CODE(0x006a45f0, nfs::car::ResetCar::ResetToPoseEntry);
NFS_DIAGNOSTIC_CODE(0x006a45f0, nfs::car::ResetCar::ResetToPoseEntry);
