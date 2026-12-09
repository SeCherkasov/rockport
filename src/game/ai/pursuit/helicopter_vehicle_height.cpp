#include "core/original_data/shared/shared_float_operands.h"
#include "game/ai/original_data/objects.h"
#include "game/ai/pursuit/helicopter_vehicle_internal.h"

namespace nfs::ai {
using namespace helicopter_detail;

struct AIVehicleHelicopter::HeightCorrection {
    Vector target;
    Vector ahead;
    Vector step;
    Vector surfaceNormal;
    Vector* ceiling;
    const Vector* origin;
    volatile float height;
    unsigned char found;
    unsigned char landed;
};

void AIVehicleHelicopter::ReadHeightProbe(HeightCorrection& correction,
                                         volatile unsigned* arguments) {
    const auto* const aim = Pointer<const Vector>(arguments[2]);
    const unsigned x = LoadWord(aim->x);
    const unsigned y = LoadWord(aim->y);
    const unsigned z = LoadWord(aim->z);
    correction.ceiling = Pointer<Vector>(arguments[3]);
    StoreWord(correction.target.x, x);
    StoreWord(correction.target.y, y);
    void* const helicopter = const_cast<void*>(static_cast<const volatile void*>(&helicopterTable));
    const HelicopterTable& table = TableOf<HelicopterTable>(helicopter);
    StoreWord(correction.target.z, z);
    table.notifyCeiling(helicopter, Coordinates(*correction.ceiling));

    const auto* const probe = Pointer<const Vector>(arguments[1]);
    const unsigned probeX = LoadWord(probe->x);
    const unsigned probeY = LoadWord(probe->y);
    const unsigned probeZ = LoadWord(probe->z);
    StoreWord(correction.ahead.x, probeX);
    StoreWord(correction.ahead.y, probeY);
    volatile float sheetPoint[2];
    Round(sheetPoint[1], -static_cast<long double>(Float(probeX)));
    StoreWord(correction.ahead.z, probeZ);
    StoreWord(sheetPoint[0], probeZ);
    // The opaque coordinate starts four bytes before the known flag at +874.
    void* const sheet = reinterpret_cast<unsigned char*>(&field_874) - 4;
    Round(correction.height, math::HeliSheetCoordinate_GetElevation(sheet,
        const_cast<const float*>(sheetPoint), Coordinates(correction.surfaceNormal),
        &correction.found));
    // Read once after the first elevation callback, including its miss path.
    correction.origin = Pointer<const Vector>(arguments[0]);
}

void AIVehicleHelicopter::BendProbeCorrection(HeightCorrection& correction,
                                              volatile unsigned* arguments) {
    if (correction.found == 0 || !Greater(correction.height, correction.ahead.y)) return;
    Vector& step = correction.step;
    Round(step.x, static_cast<long double>(correction.ahead.x) - correction.origin->x);
    Round(step.y, static_cast<long double>(correction.height) - correction.origin->y);
    Round(step.z, static_cast<long double>(correction.ahead.z) - correction.origin->z);
    math::NormaliseIntoGated(Coordinates(step), Coordinates(step));
    volatile float across;
    Round(across, -static_cast<long double>(correction.surfaceNormal.y));
    long double side = static_cast<long double>(step.z) * across -
                       static_cast<long double>(step.x) * correction.surfaceNormal.x;
    if (Less(side, Constant(NFS_AT(sharedFloatZero)))) side = -side;
    const long double lateralProduct = static_cast<long double>(across) * side;
    Vector* const push = Pointer<Vector>(arguments[4]);
    StoreWord(push->y, LoadWord(step.y));
    const long double lateral = lateralProduct * Constant(NFS_AT(sharedFloat0p4));
    volatile float forward;
    Round(forward, side * correction.surfaceNormal.x * Constant(NFS_AT(sharedFloat0p4)));
    Round(push->x, static_cast<long double>(step.x) + lateral);
    Round(push->z, static_cast<long double>(step.z) + forward);
}

unsigned char AIVehicleHelicopter::LiftAimAboveSheet(HeightCorrection& correction) {
    volatile float sheetPoint[2];
    const unsigned targetZ = LoadWord(correction.target.z);
    Round(sheetPoint[1], -static_cast<long double>(correction.target.x));
    StoreWord(sheetPoint[0], targetZ);
    void* const sheet = reinterpret_cast<unsigned char*>(&field_834) - 4;
    Round(correction.height, math::HeliSheetCoordinate_GetElevation(sheet,
        const_cast<const float*>(sheetPoint), Coordinates(correction.surfaceNormal),
        &correction.landed));
    if (correction.landed == 0 || !Greater(correction.height, correction.target.y)) return 0;

    Vector& step = correction.step;
    const long double x = static_cast<long double>(correction.target.x) - correction.origin->x;
    StoreWord(correction.target.y, LoadWord(correction.height));
    Round(step.x, x);
    Round(step.y, static_cast<long double>(correction.height) - correction.origin->y);
    Round(step.z, static_cast<long double>(correction.target.z) - correction.origin->z);
    volatile float length;
    Round(length, math::LengthOf_410180(Coordinates(step)));
    // Native 417677 writes reach.z at frame +0x4C, before the normal at +0x50.
    Vector reachToCeiling;
    Round(reachToCeiling.x,
        static_cast<long double>(correction.ceiling->x) - correction.origin->x);
    Round(reachToCeiling.y,
        static_cast<long double>(correction.ceiling->y) - correction.origin->y);
    Round(reachToCeiling.z,
        static_cast<long double>(correction.ceiling->z) - correction.origin->z);
    const long double reachLength = math::LengthOf_410180(Coordinates(reachToCeiling));
    if (Greater(length, Constant(NFS_AT(aiOneFifth)))) {
        volatile float scale;
        Round(scale, reachLength / length);
        math::UMath_ScaleAdd(Coordinates(step), scale, Coordinates(*correction.origin),
                            Coordinates(correction.target));
    }
    if (Greater(correction.target.y, correction.ceiling->y))
        StoreWord(correction.ceiling->y, LoadWord(correction.target.y));
    return 1;
}

void AIVehicleHelicopter::ApplySheetVelocity(HeightCorrection& correction) {
    Vector& step = correction.step;
    math::NormaliseIntoGated(Coordinates(step), Coordinates(step));
    volatile float across;
    Round(across, -static_cast<long double>(correction.surfaceNormal.y));
    volatile float twist;
    Round(twist, static_cast<long double>(step.z) * across -
                 static_cast<long double>(step.x) * correction.surfaceNormal.x);
    const long double size = math::AbsoluteValue(twist);
    const long double lateralProduct = static_cast<long double>(across) * size;
    // 417706 captures this holder before the remaining FP publications.
    void* const holder = VehicleHolder(*this);
    const long double lateral = lateralProduct * Constant(NFS_AT(rdata_008906A0));
    volatile float forward;
    Round(forward, size * correction.surfaceNormal.x * Constant(NFS_AT(rdata_008906A0)));
    Round(step.x, static_cast<long double>(step.x) + lateral);
    Round(step.z, static_cast<long double>(step.z) + forward);
    void* const body = TableOf<VehicleTable>(holder).body(holder);
    const long double speed = TableOf<BodyTable>(body).speed(body);
    Round(step.x, static_cast<long double>(step.x) * speed);
    Round(step.y, static_cast<long double>(step.y) * speed);
    Round(step.z, speed * step.z);
    TableOf<BodyTable>(body).setVelocity(body, Coordinates(step));
}

unsigned char AIVehicleHelicopter::ExecuteHeightSheets(AIVehicleHelicopter* owner,
                                                       volatile unsigned* arguments) {
    if (*reinterpret_cast<const volatile unsigned char*>(NFS_AT(data_0090D621)) == 1) return 0;
    HeightCorrection correction;
    owner->ReadHeightProbe(correction, arguments);
    owner->BendProbeCorrection(correction, arguments);
    if (owner->LiftAimAboveSheet(correction)) owner->ApplySheetVelocity(correction);
    // The native AL is the second provider's byte, including noncanonical values.
    return correction.landed;
}
}
