#include "core/original_data/shared/shared_float_operands.h"
#include "game/ai/original_data/objects.h"
#include "game/ai/pursuit/box_in_formation_internal.h"

namespace nfs::ai {
using namespace box_formation_detail;

void BoxInFormation::UpdateWeights(volatile unsigned* arguments) {
    void* const vehicle = reinterpret_cast<void*>(arguments[1]);
    const long double speed = TableOf<VehicleTable>(vehicle).speed(vehicle);
    // Native borrows the second incoming word for the F32 speed reply.
    Round(arguments[1], speed);
    const long double duration = TableOf<FormationTable>(this).timeToFinisher(this);
    const long double ratio = static_cast<long double>(Float(arguments[1])) / duration;
    PublishWeights(ratio);
}

void BoxInFormation::PublishWeights(long double speedRatio) {
    // The first row pointer is held before reading shapeBlend. Subsequent rows
    // deliberately reload the live first pointer after earlier row stores.
    BoxFormationPoint* row = points.first;
    const long double shape = shapeBlend;
    const long double shifted = shape + Constant(NFS_AT(sharedUnitAndBaseInterface));
    const long double blend = shifted * Constant(NFS_AT(aiOneFifth));
    const long double mixed = speedRatio * blend +
        (Constant(NFS_AT(sharedUnitAndBaseInterface)) - blend);
    const long double zero = Constant(NFS_AT(sharedFloatZero)) * mixed;
    volatile unsigned x, y, z;
    Round(y, zero);
    Round(x, zero);
    StoreWord(row->offset[0], x);
    const long double front = mixed * Constant(NFS_AT(sharedFloat14));
    StoreWord(row->offset[1], y);
    Round(z, front);
    StoreWord(row->offset[2], z);

    const long double left = mixed * Constant(NFS_AT(boxInLeftReachScale));
    row = reinterpret_cast<BoxFormationPoint*>(
        reinterpret_cast<unsigned>(points.first) + 0x20u);
    Round(x, left);
    StoreWord(row->offset[0], x);
    Round(y, zero);
    StoreWord(row->offset[1], y);
    Round(z, zero);
    const long double right = mixed * Constant(NFS_AT(pursuitFormationReachScale));
    StoreWord(row->offset[2], z);

    row = reinterpret_cast<BoxFormationPoint*>(
        reinterpret_cast<unsigned>(points.first) + 0x40u);
    Round(x, right);
    StoreWord(row->offset[0], x);
    Round(y, zero);
    StoreWord(row->offset[1], y);
    Round(z, zero);
    Round(x, zero);
    StoreWord(row->offset[2], z);
    Round(y, zero);

    row = reinterpret_cast<BoxFormationPoint*>(
        reinterpret_cast<unsigned>(points.first) + 0x60u);
    const long double rear = mixed * Constant(NFS_AT(boxInRearReachScale));
    StoreWord(row->offset[0], x);
    Round(z, rear);
    StoreWord(row->offset[1], y);
    StoreWord(row->offset[2], z);
}

float BoxInFormation::FinisherTime() const { return finisherTime; }

}  // namespace nfs::ai
