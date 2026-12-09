#include "game/car/suspension/suspension_drive_torque_internal.h"

namespace nfs::car {
using namespace drive_torque;

void RacerDriveTorque::SplitCentre(Differential& centre) {
    math::WithPrecision([&]<class Real>() {
        const auto Wide = [](float value) -> Real { return value; };
        centre.factor = std::bit_cast<float>(ReadFactor(attributes, 2u));
        if (Wide(centre.factor) > Wide(Zero())) {
            Attributes* const tuning = attributes;
            Wheel* const first = wheels[0];
            centre.bias = std::bit_cast<float>(tuning->torqueSplit.bits);
            const float firstSpeed = first->angularSpeed.value;
            Wheel* const second = wheels[1];
            const Real frontSpeed = Wide(firstSpeed) + second->angularSpeed.value;
            Wheel* const fourth = wheels[3];
            Wheel* const third = wheels[2];
            centre.angular[0] = Narrow(frontSpeed);
            centre.angular[1] = Narrow(Wide(third->angularSpeed.value) +
                                       fourth->angularSpeed.value);
            centre.traction[0] = Wide(first->compression.value) > Wide(Zero()) ||
                                Wide(second->compression.value) > Wide(Zero());
            centre.traction[1] = Wide(third->compression.value) > Wide(Zero()) ||
                                Wide(fourth->compression.value) > Wide(Zero());
            Split(centre, 0);
        } else {
            Attributes* const tuning = attributes;
            const Real one = One();
            centre.split[0] = std::bit_cast<float>(tuning->torqueSplit.bits);
            centre.split[1] = Narrow(one - centre.split[0]);
        }
    });
}

void RacerDriveTorque::PrepareAxle(AxleContext& axle, unsigned index,
                                 const Differential& centre) {
    math::WithPrecision([&]<class Real>() {
        const auto Wide = [](float value) -> Real { return value; };
        axle.differential.bias = 0.5f;
        axle.differential.factor = std::bit_cast<float>(ReadFactor(attributes, index));
        const unsigned begin = index * 2u;
        Wheel* wheel = wheels[begin];
        const float firstCompression = wheel->compression.value;
        axle.differential.angular[0] = std::bit_cast<float>(wheel->angularSpeed.bits);
        axle.differential.traction[0] = Wide(firstCompression) > Wide(Zero());
        wheel = wheels[begin];
        const Real firstSlip = Wide(wheel->slip.value) * centre.split[index] * Half();
        const float firstSideways = wheel->sidewaysSpeed.value;
        Wheel* const second = wheels[begin + 1u];
        const Real firstLateral = Wide(firstSideways) * centre.split[index] * Half();
        axle.differential.angular[1] = std::bit_cast<float>(second->angularSpeed.bits);
        axle.differential.traction[1] = Wide(second->compression.value) > Wide(Zero());
        wheel = wheels[begin + 1u];
        axle.forward = Narrow(Wide(wheel->slip.value) * centre.split[index] * Half() + firstSlip);
        const float secondSideways = wheel->sidewaysSpeed.value;
        // This read precedes the final lateral multiply in the original as well.
        const unsigned mode = burnout;
        axle.sideways = Narrow(Wide(secondSideways) * centre.split[index] * Half() + firstLateral);
        if ((mode & 1u) != 0u) {
            const Real traction = burnoutTraction.value;
            axle.boost[1] = std::bit_cast<float>(burnoutTraction.bits);
            axle.locked = 1;
            axle.differential.bias = Narrow(traction * Half());
        } else if ((mode & 2u) != 0u) {
            const Real traction = burnoutTraction.value;
            axle.boost[0] = std::bit_cast<float>(burnoutTraction.bits);
            axle.locked = 1;
            const Real scaled = traction * Half();
            axle.differential.bias = Narrow(Wide(One()) - scaled);
        }
    });
}

void RacerDriveTorque::ApplyTraction(AxleContext& axle,
                                   DriveTorqueArguments& arguments) {
    math::WithPrecision([&]<class Real>() {
        const auto Wide = [](float value) -> Real { return value; };
        if (axle.locked != 0) return;
        const ChassisState* const heldState = arguments.state;
        const Real across = Wide(axle.sideways) - heldState->dampingAxisX.value[0];
        axle.sideways = Narrow(across);
        if (!(across * heldState->steering.value > Wide(Zero()))) return;
        if (!(Wide(axle.forward) * axle.torque > Wide(Zero()))) return;

        const float along = Narrow(Wide(axle.forward) - heldState->dampingAxisX.value[2]);
        const Real limit = Real(RampWide(along, 20.0f));
        const float roundedLimit = Narrow(limit);
        if (!(limit > Wide(Zero()))) return;

        const float run = Narrow(::nfs::math::AbsoluteValue(along));
        const Real angle = Real(::nfs::math::TableAngleDegreesFromWords(
            std::bit_cast<unsigned>(axle.sideways), std::bit_cast<unsigned>(run)));
        const ChassisState* const freshState = arguments.state;
        const float steered = Narrow(angle * freshState->steering.value);
        const float steep = Narrow(::nfs::math::AbsoluteValue(steered));
        const Real cut = Real(RampWide(steep, 16.0f)) * roundedLimit;
        if (!(cut > Wide(Zero()))) return;

        // The three native publications read the live constants separately.
        const bool second = Wide(axle.sideways) > Wide(Zero());
        const unsigned outside = second ? 1u : 0u;
        const unsigned inside = outside ^ 1u;
        axle.control[outside] = Narrow(Wide(One()) - cut);
        const Real reduced = Wide(Half()) * cut;
        axle.control[inside] = Narrow(Wide(One()) - reduced);
        axle.boost[inside] = Narrow(cut + One());
    });
}

void RacerDriveTorque::PublishAxle(const AxleContext& axle, unsigned index) {
    math::WithPrecision([&]<class Real>() {
        const auto Wide = [](float value) -> Real { return value; };
        for (unsigned side = 0; side != 2u; ++side) {
            const unsigned slot = index * 2u + side;
            Wheel* const wheel = wheels[slot];
            if (!(Wide(wheel->compression.value) > Wide(Zero()))) continue;
            if (wheel->brakeLocked == 0) {
                wheel->driveTorque.value = Narrow(Wide(axle.differential.split[side]) *
                    axle.control[side] * axle.torque + wheel->driveTorque.value);
            }
            // A torque publication may overlap the pointer array.
            Wheel* const fresh = wheels[slot];
            fresh->tractionBoost.value = Narrow(Wide(axle.boost[side]) * fresh->tractionBoost.value);
        }
    });
}

void RacerDriveTorque::Distribute(DriveTorqueArguments& arguments) {
    math::WithPrecision([&]<class Real>() {
        const auto Wide = [](float value) -> Real { return value; };
        void* const source = transmission;
        if (source == nullptr) return;
        const float torque = ReadDriveTorque(source);
        if (Wide(torque) == Wide(Zero())) return;
        Differential centre;
        SplitCentre(centre);
        for (unsigned index = 0; index != 2u; ++index) {
            const Real share = Wide(torque) * centre.split[index];
            AxleContext axle;
            axle.torque = Narrow(share);
            const Real magnitude = share < Wide(Zero()) ? -share : share;
            if (!(magnitude > Wide(Threshold()))) continue;
            PrepareAxle(axle, index, centre);
            ApplyTraction(axle, arguments);
            Split(axle.differential, axle.locked);
            PublishAxle(axle, index);
        }
    });
}

#if defined(__i386__)
namespace {
__attribute__((noinline, noipa))
void BorrowDriveTorque(RacerDriveTorque* self, DriveTorqueArguments* arguments) {
    self->Distribute(*arguments);
}
}

// Native68F0D0 borrows its original state-pointer word across callbacks.
__attribute__((naked, noipa))
void NFS_THISCALL RacerDriveTorque::DistributeEntry(void*, void*) {
    asm volatile("lea 4(%%esp), %%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "add $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
                 "ret $4"
                 : : "i"(&BorrowDriveTorque) : "memory");
}
#else
void RacerDriveTorque::DistributeEntry(void* self, void* state) {
    DriveTorqueArguments arguments{static_cast<const ChassisState*>(state)};
    static_cast<RacerDriveTorque*>(self)->Distribute(arguments);
}
#endif
}  // namespace nfs::car

#if defined(__i386__)
NFS_BIND_CODE(0x0068f0d0, nfs::car::RacerDriveTorque::DistributeEntry);
NFS_DIAGNOSTIC_CODE(0x0068f0d0, nfs::car::RacerDriveTorque::DistributeEntry);

#endif
