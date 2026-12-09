#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/ai/steering/capsule_avoidance_internal.h"
#include "game/math/native_transcendentals.h"
#include "game/math/calculation.h"
#include "core/hook.h"
#if !defined(__x86_64__)
#include "core/original_data/shared/objects.h"
#endif

namespace nfs::ai {
namespace {
using namespace capsule_avoidance;

template<class Real> struct GeometryKernel {
    static Real Wide(float value) { return value; }
    struct CapsuleFrame {
        float extent[3];
        float axis[3];
        float centre[3];
        float basis[16];
    };

    static void ReadVehicleGeometry(Vehicle* heldVehicle, CapsuleFrame& frame) {
        heldVehicle->table->extent(heldVehicle, frame.extent);
        heldVehicle->table->basis(heldVehicle, frame.basis);
    }

    static void SelectCapsuleAxis(CapsuleFrame& frame) {
        // Native compares before raw copying the centre; no FP loads are used to
        // copy the basis components, including signalling-NaN payloads.
        const bool across = Greater(Wide(frame.extent[2]), frame.extent[0]);
        CopyPoint(frame.centre, frame.basis + 12);
        CopyPoint(frame.axis, frame.basis + (across ? 8 : 0));
    }

    static void PublishCapsule(CapsuleFrame& frame, BuildArguments& arguments) {
        const bool thirdIsNarrow = Less(Wide(frame.extent[2]), frame.extent[0]);
        arguments.vehicleOrWidth = ReadWord(frame.extent + (thirdIsNarrow ? 2 : 0));
        const Real along = Greater(Wide(frame.extent[2]), frame.extent[0])
                                     ? Wide(frame.extent[2]) : Wide(frame.extent[0]);
        const Real squared = Wide(ReadFloat(arguments.vehicleOrWidth)) *
                                   ReadFloat(arguments.vehicleOrWidth);
        const Real offset = squared / along;
        const Real reach = along - offset;
        float* const from = Pointer<float>(arguments.from);
        RoundToFloat(from[0], Wide(frame.axis[0]) * reach + frame.centre[0]);
        RoundToFloat(from[1], Wide(frame.axis[1]) * reach + frame.centre[1]);
        RoundToFloat(from[2], Wide(frame.axis[2]) * reach + frame.centre[2]);
        float* const to = Pointer<float>(arguments.to);
        const Real back = -reach;
        RoundToFloat(to[0], Wide(frame.axis[0]) * back + frame.centre[0]);
        RoundToFloat(to[1], Wide(frame.axis[1]) * back + frame.centre[1]);
        RoundToFloat(to[2], Wide(frame.axis[2]) * back + frame.centre[2]);
        volatile float radiusSquared;
        radiusSquared = static_cast<float>(offset * offset + squared);
        const Real radius = static_cast<Real>(::nfs::SquareRoot(radiusSquared));
        RoundToFloat(*Pointer<float>(arguments.radius), radius);
    }

    static void ExecuteBuild(BuildArguments* arguments) {
        Vehicle* const heldVehicle = Pointer<Vehicle>(arguments->vehicleOrWidth);
        CapsuleFrame frame;
        ReadVehicleGeometry(heldVehicle, frame);
        SelectCapsuleAxis(frame);
        PublishCapsule(frame, *arguments);
    }

    // The numerator is published in the actual radius word before the clamp.
    // Keep the entire denominator and scale wide, then perform fresh XYZ reads
    // interleaved with the accumulator's three F32 publications.
    static void AddInverseSquarePush(float* offset, PushArguments& arguments) {
    const Real squaredDistance = (Wide(offset[2]) * offset[2] + Wide(offset[0]) * offset[0]) + Wide(offset[1]) * offset[1];
        const Real radiusSum = Wide(ReadFloat(arguments.firstRadiusOrSquaredSum)) + ReadFloat(arguments.secondRadius);
        RoundToWord(arguments.firstRadiusOrSquaredSum, radiusSum * radiusSum);
        const Real denominator = squaredDistance * static_cast<Real>(::nfs::SquareRoot(squaredDistance));
        const Real bounded = denominator > Wide(std::bit_cast<float>(0x3dcccccdu)) ? denominator : Wide(std::bit_cast<float>(0x3dcccccdu));
        const Real scale = Wide(ReadFloat(arguments.firstRadiusOrSquaredSum)) / bounded;
        float* const steer = Pointer<float>(arguments.steer);
        RoundToFloat(steer[0], Wide(offset[0]) * scale + steer[0]);
        RoundToFloat(steer[1], Wide(offset[1]) * scale + steer[1]);
        RoundToFloat(steer[2], Wide(offset[2]) * scale + steer[2]);
    }

    static void ExecutePush(PushArguments* arguments) {
        float offset[3];
        const float* const secondTo = Pointer<const float>(arguments->secondTo);
        const float* const secondFrom = Pointer<const float>(arguments->secondFrom);
        const float* const firstTo = Pointer<const float>(arguments->firstTo);
        const float* const firstFrom = Pointer<const float>(arguments->firstFrom);
        CapsuleAvoidanceSteering::ClosestSegmentOffset(
            offset, firstFrom, firstTo, secondFrom, secondTo);
        AddInverseSquarePush(offset, *arguments);
    }
};
void ExecuteBuild(BuildArguments* arguments) {
    math::WithPrecision([&]<class Real> { GeometryKernel<Real>::ExecuteBuild(arguments); });
}
void ExecutePush(PushArguments* arguments) {
    math::WithPrecision([&]<class Real> { GeometryKernel<Real>::ExecutePush(arguments); });
}
}  // namespace
#if !defined(__x86_64__)
#define CAPSULE_BORROWED_FRONT(run) \
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t" \
                 ".cfi_adjust_cfa_offset 4\n\tcall %P[entry]\n\t" \
                 "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret" \
                 : : [entry] "i"(&run) : "eax", "ecx", "edx", "cc", "memory")

__attribute__((naked, noipa))
void CapsuleAvoidanceSteering::BuildCapsule(void*, float*, float*, float*) {
    CAPSULE_BORROWED_FRONT(ExecuteBuild);
}
__attribute__((naked, noipa))
void CapsuleAvoidanceSteering::AccumulateCapsulePush(
    float*, const float*, const float*, unsigned,
    const float*, const float*, unsigned) {
    CAPSULE_BORROWED_FRONT(ExecutePush);
}
#undef CAPSULE_BORROWED_FRONT
#else
void CapsuleAvoidanceSteering::BuildCapsule(void* vehicle, float* from, float* to, float* radius) {
    BuildArguments args{reinterpret_cast<Slot>(vehicle), reinterpret_cast<Slot>(from), reinterpret_cast<Slot>(to), reinterpret_cast<Slot>(radius)};
    ExecuteBuild(&args);
}
void CapsuleAvoidanceSteering::AccumulateCapsulePush(float* steer, const float* firstFrom, const float* firstTo, unsigned firstRadius, const float* secondFrom, const float* secondTo, unsigned secondRadius) {
    PushArguments args{reinterpret_cast<Slot>(steer), reinterpret_cast<Slot>(firstFrom), reinterpret_cast<Slot>(firstTo), firstRadius, reinterpret_cast<Slot>(secondFrom), reinterpret_cast<Slot>(secondTo), secondRadius};
    ExecutePush(&args);
}
#endif
}  // namespace nfs::ai
#if !defined(__x86_64__)
NFS_BIND_CODE(0x0040a430, nfs::ai::CapsuleAvoidanceSteering::BuildCapsule);
NFS_DIAGNOSTIC_CODE(0x0040a430, nfs::ai::CapsuleAvoidanceSteering::BuildCapsule);
NFS_BIND_CODE(0x0040a390, nfs::ai::CapsuleAvoidanceSteering::AccumulateCapsulePush);
NFS_DIAGNOSTIC_CODE(0x0040a390, nfs::ai::CapsuleAvoidanceSteering::AccumulateCapsulePush);
#endif
