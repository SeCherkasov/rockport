#include "game/car/render/draw_car_factories.h"

#include "core/hook.h"
#include "game/car/render/car_service_packet.h"

namespace nfs::math {
float InverseLerp_401ae0(float value, float low, float high);
}

namespace nfs::car {
namespace {

template <class Function>
Function Slot(void* object, unsigned offset) {
    void* const* const table = *reinterpret_cast<void* const* const*>(object);
    return reinterpret_cast<Function>(table[offset / 4]);
}

using Count = int NFS_THISCALL (*)(void*);
using Query = void* NFS_THISCALL (*)(void*);
using Ask = bool NFS_THISCALL (*)(void*);
using Byte = unsigned char NFS_THISCALL (*)(void*);
using Value = float NFS_THISCALL (*)(void*);
using PacketFloat = float __attribute__((may_alias));

}  // namespace

__attribute__((force_align_arg_pointer))
void NFS_THISCALL DrawPerformanceCarStorage::Service(
    DrawPerformanceCarStorage* draw, CarServicePacket* packet) {
    draw->FillPacket(*packet);
}

void DrawPerformanceCarStorage::FillPacket(CarServicePacket& packet) {
    FillDrawCarServicePacket(&car, &packet);
    if (CapturePerformanceState(packet)) {
        PublishPerformanceLevels(packet);
    }
}

bool DrawPerformanceCarStorage::CapturePerformanceState(CarServicePacket& packet) {
    if (secondaryBinding == nullptr) {
        return false;
    }
    void* const source = primaryBinding;
    if (source == nullptr) {
        return false;
    }
    packet.unk_78 = static_cast<unsigned>(Slot<Count>(source, 4)(source));

    void* const held = primaryBinding;
    packet.unk_74 = reinterpret_cast<unsigned>(Slot<Query>(held, 0x28)(held));

    void* const owner = secondaryBinding;
    // Store the full raw AL byte; this is not a normalized boolean.
    packet.lampState = Slot<Byte>(owner, 0x20)(owner);

    void* const counted = primaryBinding;
    if (Slot<Count>(counted, 4)(counted) > 1) {
        void* const gate = car.visibility;
        if (!Slot<Ask>(gate, 0x20)(gate)) {
            return false;
        }
    }
    return true;
}

void DrawPerformanceCarStorage::PublishPerformanceLevels(CarServicePacket& packet) {
    // 6B73D3 holds the group, but reloads its vptr for each of these queries.
    void* const group = secondaryBinding;
    volatile float high = Slot<Value>(group, 0x0c)(group);
    volatile float low = Slot<Value>(group, 0x10)(group);
    volatile float value = Slot<Value>(group, 4)(group);
    // Native FSTP m32 at 6B740A precedes all three queries below.
    volatile float first = math::InverseLerp_401ae0(value, low, high);

    void* const third = secondaryBinding;
    volatile float secondHigh = Slot<Value>(third, 0x34)(third);
    void* const fourth = secondaryBinding;
    volatile float secondLow = Slot<Value>(fourth, 0x38)(fourth);
    void* const fifth = secondaryBinding;
    volatile float secondValue = Slot<Value>(fifth, 0x3c)(fifth);

    // The packet uses raw-word fields. This is its original m32 float store,
    // followed by a raw copy of the first result, without another x87 load.
    *reinterpret_cast<volatile PacketFloat*>(&packet.unk_7c) =
        math::InverseLerp_401ae0(secondValue, secondLow, secondHigh);
    packet.unk_80 = *reinterpret_cast<const volatile CarServiceWord*>(&first);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x006b7360, nfs::car::DrawPerformanceCarStorage::Service);
NFS_DIAGNOSTIC_CODE(0x006b7360, nfs::car::DrawPerformanceCarStorage::Service);
