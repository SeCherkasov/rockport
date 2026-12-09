#if !defined(__x86_64__)
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#endif
#include "game/ai/steering/capsule_avoidance_internal.h"
#include "game/math/native_transcendentals.h"
#include "game/math/calculation.h"
#include "core/hook.h"
#include "core/opaque.h"
#if !defined(__x86_64__)
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#endif

namespace nfs::ai {
namespace {
using namespace capsule_avoidance;
#if !defined(__x86_64__)
float Constant(unsigned address) { return *OpaqueAt<const float>(address); }
#endif
float Half() {
#if defined(__x86_64__)
    return 0.5f;
#else
    return Constant(NFS_AT(earlySharedFloatHalf));
#endif
}
float Epsilon() {
#if defined(__x86_64__)
    return 1.0e-5f;
#else
    return Constant(NFS_AT(sharedFloat1eMinus5));
#endif
}
float NegativeEpsilon() {
#if defined(__x86_64__)
    return -1.0e-5f;
#else
    return Constant(NFS_AT(sharedFloatNegative1eMinus5));
#endif
}
float MeetingThreshold() {
#if defined(__x86_64__)
    return 0.05f;
#else
    return Constant(NFS_AT(earlySharedFloat0p05));
#endif
}
float MaximumPush() {
#if defined(__x86_64__)
    return 44.444447f; // Scalar operand at 0x00891104.
#else
    return Constant(NFS_AT(rdata_00891104));
#endif
}

template<class Real> struct PredictionKernel {
    static Real Wide(float value) { return value; }

    // The loaned capsule buffers are reused for midpoints and carried offsets.
    // A callback can retain these buffers or direct the accumulator into them.
    struct PredictionFrame {
        float firstRadiusOrApartZ;
        float firstToOrMidpoint[3];
        float firstFromOrSecondMidpoint[3];
        float firstMotion[3];
        float secondMotion[3];
        float secondFromOrOffX[3];
        float secondToOrCarried[3];
    };
    static_assert(offsetof(PredictionFrame, firstToOrMidpoint) == 4);
    static_assert(offsetof(PredictionFrame, firstFromOrSecondMidpoint) == 16);
    static_assert(offsetof(PredictionFrame, firstMotion) == 28);
    static_assert(offsetof(PredictionFrame, secondMotion) == 40);
    static_assert(offsetof(PredictionFrame, secondFromOrOffX) == 52);
    static_assert(offsetof(PredictionFrame, secondToOrCarried) == 64);
    static_assert(sizeof(PredictionFrame) == 76);

    static void CalculateMidpoint(float* destination, const float* from, float* to, float half) {
        const Real x = Wide(from[0]) + to[0];
        const Real y = Wide(from[1]) + to[1];
        RoundToFloat(to[2], Wide(from[2]) + to[2]);
        RoundToFloat(destination[0], x * half);
        RoundToFloat(destination[1], y * half);
        RoundToFloat(destination[2], Wide(to[2]) * half);
    }

    // The wide X survives the spread publication and both status comparisons;
    // Y and Z are also squared wide, but projection reloads their rounded cells.
    static Real MeasureSpread(PredictionFrame& frame, PredictionArguments& args) {
        const Real x = Wide(frame.firstMotion[0]) - frame.secondMotion[0];
        const Real y = Wide(frame.firstMotion[1]) - frame.secondMotion[1];
        RoundToWord(args.steerOrApartY, y);
        const Real z = Wide(frame.firstMotion[2]) - frame.secondMotion[2];
        RoundToFloat(frame.firstRadiusOrApartZ, z);
        RoundToWord(args.firstOrRadiusOrStep, (z * z + y * y) + x * x);
        return x;
    }

    static void ProjectMeetingStep(PredictionFrame& frame, PredictionArguments& args,
                            Real apartX) {
        const Real apartY = Wide(ReadFloat(args.steerOrApartY));
        const Real apartZ = Wide(frame.firstRadiusOrApartZ);
        const Real betweenX = Wide(frame.firstToOrMidpoint[0]) -
                                    frame.firstFromOrSecondMidpoint[0];
        const Real betweenY = Wide(frame.firstToOrMidpoint[1]) -
                                    frame.firstFromOrSecondMidpoint[1];
        const Real betweenZ = Wide(frame.firstToOrMidpoint[2]) -
                                    frame.firstFromOrSecondMidpoint[2];
        const Real leaning = (betweenZ * apartZ + betweenY * apartY) +
                                    betweenX * apartX;
        RoundToWord(args.firstOrRadiusOrStep, -(leaning / ReadFloat(args.firstOrRadiusOrStep)));
    }

    static void CalculateMeetingLimit(PredictionFrame& frame, PredictionArguments& args,
                               float half) {
        const Real carriedX = Wide(frame.firstMotion[0]) *
            ReadFloat(args.firstOrRadiusOrStep) + frame.firstToOrMidpoint[0];
        const Real carriedY = Wide(frame.firstMotion[1]) *
            ReadFloat(args.firstOrRadiusOrStep) + frame.firstToOrMidpoint[1];
        RoundToFloat(frame.firstToOrMidpoint[2], Wide(frame.firstMotion[2]) *
            ReadFloat(args.firstOrRadiusOrStep) + frame.firstToOrMidpoint[2]);
        const Real metX = Wide(frame.secondMotion[0]) *
            ReadFloat(args.firstOrRadiusOrStep) + frame.firstFromOrSecondMidpoint[0];
        RoundToFloat(frame.secondToOrCarried[1], Wide(frame.secondMotion[1]) *
            ReadFloat(args.firstOrRadiusOrStep) + frame.firstFromOrSecondMidpoint[1]);
        RoundToFloat(frame.secondToOrCarried[2], Wide(frame.secondMotion[2]) *
            ReadFloat(args.firstOrRadiusOrStep) + frame.firstFromOrSecondMidpoint[2]);
        RoundToFloat(frame.secondFromOrOffX[0], carriedX - metX);
        const Real offY = carriedY - frame.secondToOrCarried[1];
        const Real offZ = Wide(frame.firstToOrMidpoint[2]) -
                                frame.secondToOrCarried[2];
        const Real reach = ((offZ * offZ + offY * offY) +
            Wide(frame.secondFromOrOffX[0]) * frame.secondFromOrOffX[0]) * half +
            ReadFloat(args.firstOrRadiusOrStep);
        RoundToWord(args.secondOrLimit, Wide(ReadFloat(args.weight)) /
            (reach * reach) + ReadFloat(args.baseOrLength));
    }

    static bool LessWide(Real a, Real b) {
#if defined(__x86_64__)
        return a < b;
#else
        unsigned short status;
        asm volatile("fcompp\n\tfnstsw %%ax"
                     : "=a"(status) : "t"(a), "u"(b) : "st", "st(1)", "cc");
        return (status & 0x4500u) == 0x0100u;
#endif
    }

    static void MeasureAccumulator(float* steer, volatile Slot& length) {
    RoundToWord(length, (Wide(steer[0]) * steer[0] + Wide(steer[1]) * steer[1]) + Wide(steer[2]) * steer[2]);
    }

    static void LimitAccumulator(float* steer, PredictionArguments& args) {
        MeasureAccumulator(steer, args.baseOrLength);
        const Real measured = static_cast<Real>(::nfs::SquareRoot(ReadFloat(args.baseOrLength)));
        if (!Greater(measured, Epsilon())) return;
        const Real ceiling = Wide(MaximumPush()) / measured;
        const Real value = Wide(ReadFloat(args.secondOrLimit));
        const Real scale = LessWide(value, ceiling) ? value : ceiling;
        RoundToFloat(steer[0], scale * steer[0]);
        RoundToFloat(steer[1], scale * steer[1]);
        RoundToFloat(steer[2], scale * steer[2]);
    }

    class VehicleSeparation {
    public:
        explicit VehicleSeparation(PredictionArguments& arguments) : args_(arguments) {}

        void Run() {
            ReadCapsulesAndMotion();
            // The base becomes the answer cell only after both motion callbacks.
            args_.secondOrLimit = args_.baseOrLength;
            const float half = Half();
            CalculateMidpoint(frame_.firstToOrMidpoint, frame_.firstFromOrSecondMidpoint,
                              frame_.firstToOrMidpoint, half);
            CalculateMidpoint(frame_.firstFromOrSecondMidpoint, frame_.secondFromOrOffX,
                              frame_.secondToOrCarried, half);
            const Real apartX = MeasureSpread(frame_, args_);
            const float spread = ReadFloat(args_.firstOrRadiusOrStep);
            if (Greater(Wide(spread), Epsilon()) ||
                Less(Wide(spread), NegativeEpsilon())) {
                ProjectMeetingStep(frame_, args_, apartX);
                if (Greater(Wide(ReadFloat(args_.firstOrRadiusOrStep)),
                            MeetingThreshold())) {
                    CalculateMeetingLimit(frame_, args_, half);
                }
            }
            LimitAccumulator(heldSteer_, args_);
        }

    private:
        void ReadCapsulesAndMotion() {
            Vehicle* const first = Pointer<Vehicle>(args_.firstOrRadiusOrStep);
            CapsuleAvoidanceSteering::BuildCapsule(first,
                frame_.firstFromOrSecondMidpoint, frame_.firstToOrMidpoint,
                &frame_.firstRadiusOrApartZ);
            Vehicle* const second = Pointer<Vehicle>(args_.secondOrLimit);
            // The second radius is the original first-vehicle formal word.
            CapsuleAvoidanceSteering::BuildCapsule(second,
                frame_.secondFromOrOffX, frame_.secondToOrCarried,
                reinterpret_cast<float*>(const_cast<Slot*>(&args_.firstOrRadiusOrStep)));
            const unsigned secondRadius = args_.firstOrRadiusOrStep;
            heldSteer_ = Pointer<float>(args_.steerOrApartY);
            CapsuleAvoidanceSteering::AccumulateCapsulePush(heldSteer_,
                frame_.firstFromOrSecondMidpoint, frame_.firstToOrMidpoint,
                ReadWord(&frame_.firstRadiusOrApartZ), frame_.secondFromOrOffX,
                frame_.secondToOrCarried, secondRadius);
            second->table->motion(second, frame_.secondMotion);
            first->table->motion(first, frame_.firstMotion);
        }

        PredictionArguments& args_;
        PredictionFrame frame_;
        float* heldSteer_;
    };

    static void ExecutePrediction(PredictionArguments* args) {
        VehicleSeparation(*args).Run();
    }
};
void ExecutePrediction(PredictionArguments* args) {
    math::WithPrecision([&]<class Real> { PredictionKernel<Real>::ExecutePrediction(args); });
}
}  // namespace
#if !defined(__x86_64__)
__attribute__((naked, noipa))
void CapsuleAvoidanceSteering::AccumulateVehiclePush(float*, void*, void*, unsigned, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %P[entry]\n\t"
                 "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : [entry] "i"(&ExecutePrediction)
                 : "eax", "ecx", "edx", "cc", "memory");
}
#else
void CapsuleAvoidanceSteering::AccumulateVehiclePush(float* steer, void* first, void* second, unsigned base, unsigned weight) {
    PredictionArguments args{reinterpret_cast<Slot>(steer), reinterpret_cast<Slot>(first), reinterpret_cast<Slot>(second), base, weight};
    ExecutePrediction(&args);
}
#endif
}  // namespace nfs::ai
#if !defined(__x86_64__)
NFS_BIND_CODE(0x00418a50, nfs::ai::CapsuleAvoidanceSteering::AccumulateVehiclePush);
NFS_DIAGNOSTIC_CODE(0x00418a50, nfs::ai::CapsuleAvoidanceSteering::AccumulateVehiclePush);
#endif
