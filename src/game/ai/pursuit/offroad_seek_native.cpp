#if defined(__x86_64__)
#include "game/ai/pursuit/aiactionpursuitoffroad.h"
#include "game/ai/pursuit/offroad_native_services.h"
#include "game/ai/pursuit/offroad_pursuit_interfaces.h"
#include "game/ai/pursuit/pursuit_speed_history.h"
#include "game/math/legacy/lengthof.h"
#include "game/math/legacy/rawmath.h"
#include "game/math/geometry/geometry_kernels.h"
#include "game/world/roads/wroadnav.h"
#include "game/ai/racing/native_race_navigation.h"
#include <bit>
#include <cmath>
namespace nfs::math {Calculation UMath_Normalize(float*);}
namespace nfs::ai {
namespace {
using namespace offroad;
const float zero=0;
world::WRoadNav& Nav(world::WRoadNav* road){return *road;}
math::Calculation Distance(const float* a,const float* b){return math::geometry::Distance3DRaw(a,b,false);}
template<class Real> Real ProjectEndOffset(const float* blended,const float* position,const float* direction,float* end) {
    end[0]=Round(Real(blended[0])-position[0]);end[1]=Round(Real(blended[1])-position[1]);
    const Real z=Real(blended[2])-position[2];end[2]=Round(z);
    return (z*direction[2]+Real(end[0])*direction[0])+Real(direction[1])*end[1];
}
}
// Original420400..420EA3, using native WRoadNav and the borrowed attribute owner.
struct AIActionPursuitOffRoad::SeekUpdate {
    float position[3], targetPos[3], targetVel[3], targetDir[3];
    float center[3], future[3], direction[3], seekPos[3], seekFuture[3];
    float road[3], plain[3], off[3], blended[3];
    void* perpetrator;
    void* targetAI;
    world::WRoadNav* nav;
    unsigned char reset;
};
void AIActionPursuitOffRoad::UpdateSeek(float* seek) {
    float* const volatile output = seek;
    UpdateSeekArgument(output);
}
void AIActionPursuitOffRoad::UpdateSeekArgument(float* const volatile& output) {
    SeekUpdate update;
    SnapshotSeekTarget(update);
    OffsetTargetRoad(update);
    ScaleSeekReach(update);
    BlendTether(update);
    PlaceOnRoad(update);
    FinishSeek(update, output);
}

void AIActionPursuitOffRoad::SnapshotSeekTarget(SeekUpdate& update) {
    math::WithPrecision([&]<class Real>{
    void* body = rigidBody;
    CopyVector(update.position, TableOf<BodyTab>(body).position(body));
    body = rigidBody;
    float forward[3];
    TableOf<BodyTab>(body).forward(body, forward);

    void* ai = vehicleAI;
    auto* const target = static_cast<Target*>(
        TableOf<VehicleAITab>(ai).target(ai));
    CopyVector(update.targetPos, target->position);

    if (void* const simable = target->motionOwner) {
        void* const rigid = TableOf<MotionOwnerTab>(simable).motion(simable);
        const void* const velocity = TableOf<BodyTab>(rigid).velocity(rigid);
        CopyVector(update.targetVel, velocity);
        CopyVector(update.targetDir, velocity);
    } else {
        const auto copyDefault = [](float* out) {out[0]=out[1]=out[2]=0;
        };
        copyDefault(update.targetVel);
        copyDefault(update.targetDir);
    }

    bool moving = false;
    if (void* const simable = target->motionOwner) {
        void* const rigid = TableOf<MotionOwnerTab>(simable).motion(simable);
        const Real speed =
            TableOf<BodyTab>(rigid).speed(rigid);
        moving = !(speed < 1.0f);
    }
    if (moving) {
        math::UMath_Normalize(update.targetDir);
    } else {
        CopyVector(update.targetDir, target->heading);
    }

    update.perpetrator = nullptr;
    if (void* const simable = target->motionOwner) {
        update.perpetrator = findInterface(
            Registry(simable), 0x004037e0u);
    }
    update.targetAI = nullptr;
    if (void* const simable = target->motionOwner) {
        update.targetAI = findInterface(
            Registry(simable), 0x00403700u);
    }

    });
}

void AIActionPursuitOffRoad::OffsetTargetRoad(SeekUpdate& update) {
    math::WithPrecision([&]<class Real>{
    // 0x0042051D..0x004205FA.
    auto* const startNav = static_cast<world::WRoadNav*>(
        TableOf<VehicleAITab>(update.targetAI).currentRoad(update.targetAI));
    auto* const endNav = static_cast<world::WRoadNav*>(
        TableOf<VehicleAITab>(update.targetAI).futureRoad(update.targetAI));
    if (startNav->field_50 != 0 && endNav->field_50 != 0) {
        CopyVector(update.center, startNav->position);
        CopyVector(update.future, endNav->position);
        update.direction[0] = Round(Real(update.future[0]) - update.center[0]);
        update.direction[1] = Round(Real(update.future[1]) - update.center[1]);
        update.direction[2] = Round(Real(update.future[2]) - update.center[2]);
    } else {
        CopyVector(update.center, update.targetPos);
        update.future[0] = Round(Real(update.targetPos[0]) + update.targetVel[0]);
        update.future[1] = Round(Real(update.targetVel[1]) + update.targetPos[1]);
        update.future[2] = Round(Real(update.targetVel[2]) + update.targetPos[2]);
        CopyVector(update.direction, update.targetDir);
    }

    // 0x004205FE..0x00420724.
    void* const formation = pursuitAI;
    float offset[3];
    CopyVector(offset, TableOf<PursuitTab>(formation).formationOffset(formation));
    float side[3];
    side[0]=update.direction[2];
    side[1]=0;
    side[2] = Round(-Real(update.direction[0]));
    math::UMath_Normalize(side);
    math::UMath_Normalize(update.direction);

    const Real alongX = Real(offset[2]) * update.direction[0];
    const float alongY = Round(Real(update.direction[1]) * offset[2]);
    const float alongZ = Round(Real(offset[2]) * update.direction[2]);
    const float acrossX = Round(Real(side[0]) * offset[0]);
    const float acrossY = Round(Real(side[1]) * offset[0]);
    const Real acrossZ = Real(side[2]) * offset[0];
    update.seekPos[0] = Round((Real(update.center[0]) + alongX) + acrossX);
    update.seekPos[1] = Round((Real(update.center[1]) + alongY) + acrossY);
    const float nearZ = Round(Real(update.center[2]) + alongZ);
    update.seekPos[2] = Round(Real(nearZ) + acrossZ);
    update.seekFuture[0] = Round((Real(update.future[0]) + alongX) + acrossX);
    update.seekFuture[1] = Round((Real(update.future[1]) + alongY) + acrossY);
    const float farZ = Round(Real(update.future[2]) + alongZ);
    update.seekFuture[2] = Round(Real(farZ) + acrossZ);

    });
}

void AIActionPursuitOffRoad::ScaleSeekReach(SeekUpdate& update) {
    math::WithPrecision([&]<class Real>{
    // 0x00420726..0x00420755: the delayed speed.
    void* const instance =
        TableOf<PerpetratorTab>(update.perpetrator).attributes(update.perpetrator);
    void* level = const_cast<void*>(nativeServices->attribute(nativeServices->context,instance,0x0f575b64u));
    if (level == nullptr) {
        level = const_cast<float*>(&zero);
    }
    // The original pushes this word without an x87 load/store. Preserve NaN
    // bits and let the history perform its own first floating-point load.
    unsigned backBits;
    __builtin_memcpy(&backBits, level, sizeof backBits);
    const float delay = Round(PursuitHistorySampleEntry(
        reinterpret_cast<PursuitSpeedHistory*>(&field_60), backBits));

    // 0x00420759..0x004207E4: the road offset.
    update.road[0] = Round(Real(update.seekFuture[0]) - update.seekPos[0]);
    update.road[1] = Round(Real(update.seekFuture[1]) - update.seekPos[1]);
    update.road[2] = Round(Real(update.seekFuture[2]) - update.seekPos[2]);
    const Real roadLength =
        math::SquareRootRaw(Round(
            (Real(update.road[0]) * update.road[0] + Real(update.road[2]) * update.road[2]) +
            Real(update.road[1]) * update.road[1]));
    float roadLen = Round(roadLength);
    if (roadLength > 0.00001f) {
        const Real scale = Real(delay) / roadLen;
        roadLen = delay;
        update.road[0] = Round(Real(update.road[0]) * scale);
        update.road[1] = Round(Real(update.road[1]) * scale);
        update.road[2] = Round(Real(update.road[2]) * scale);
    }

    // 0x004207E6..0x00420855: the plain offset.
    CopyVector(update.plain, update.targetVel);
    const Real plainLength =
        math::SquareRootRaw(Round(
            (Real(update.targetVel[0]) * update.targetVel[0] +
             Real(update.targetVel[2]) * update.targetVel[2]) +
            Real(update.targetVel[1]) * update.targetVel[1]));
    if (plainLength > 0.00001f) {
        const Real scale = Real(delay) / plainLength;
        update.plain[0] = Round(Real(update.plain[0]) * scale);
        update.plain[1] = Round(Real(update.plain[1]) * scale);
        update.plain[2] = Round(Real(update.plain[2]) * scale);
    }

    // 0x00420857..0x00420A32: the seek offset, stretched along the road.
    update.off[0] = Round(Real(update.seekPos[0]) - update.position[0]);
    update.off[1] = Round(Real(update.seekPos[1]) - update.position[1]);
    update.off[2] = Round(Real(update.seekPos[2]) - update.position[2]);
    const Real seekLength =
        math::SquareRootRaw(Round(
            (Real(update.off[0]) * update.off[0] + Real(update.off[2]) * update.off[2]) +
            Real(update.off[1]) * update.off[1]));
    if (seekLength > 0.00001f) {
        const Real inverse = Real(1.0f) / seekLength;
        const Real dot = (Real(update.off[2]) * update.direction[2] +
                                 Real(update.off[1]) * update.direction[1]) +
                                Real(update.off[0]) * update.direction[0];
        const float along = Round(dot * inverse);

        Real reach = Real(delay) * 0.2f;
        if (5.555556f > reach) {
            reach = 5.555556f;
        }
        reach = inverse * reach;
        if (1.0f < reach) {
            reach = 1.0f;
        }

        const Real tenfold = Real(along) * 10.0f;
        const float tenfoldSlot = Round(tenfold);
        Real slide;
        if (tenfold > -1.0f) {
            slide = tenfoldSlot;
            if (1.0f < tenfoldSlot) {
                slide = 1.0f;
            }
        } else {
            slide = -1.0f;
        }
        const Real blend = (slide + 1.0f) * 0.5f;
        const Real stretch =
            reach * (1.0f - blend) + blend * 1.8f;

        if (roadLen >= 0.00001f) {
            const Real dotRoad =
                (Real(update.off[0]) * update.road[0] + Real(update.off[2]) * update.road[2]) +
                Real(update.off[1]) * update.road[1];
            const Real k = dotRoad / (Real(roadLen) * roadLen);
            const float paraX = Round(Real(update.road[0]) * k);
            const float paraY = Round(Real(update.road[1]) * k);
            const Real paraZ = k * update.road[2];
            const float perpX = Round(Real(update.off[0]) - paraX);
            const float perpY = Round(Real(update.off[1]) - paraY);
            const float perpZ = Round(Real(update.off[2]) - paraZ);
            update.off[0] = Round(Real(paraX) * stretch + perpX);
            update.off[1] = Round(Real(paraY) * stretch + perpY);
            update.off[2] = Round(paraZ * stretch + perpZ);
        }
    }

    });
}

void AIActionPursuitOffRoad::BlendTether(SeekUpdate& update) {
    math::WithPrecision([&]<class Real>{
    // 0x00420A37..0x00420ABA: blend by TETHER_WEIGHT and place.
    void* ai = vehicleAI;
    void* const attributes =
        TableOf<VehicleAITab>(ai).attributes(ai);
    const Real tether =
        Real(*static_cast<AttributeValues*>(attributes)->values) * 0.01f;
    update.reset = 1;
    const Real blendX = (Real(update.plain[0]) - update.road[0]) * tether + update.road[0];
    const float blendY =
        Round((Real(update.plain[1]) - update.road[1]) * tether + update.road[1]);
    const float blendZ =
        Round((Real(update.plain[2]) - update.road[2]) * tether + update.road[2]);
    const Real sumX = blendX + update.off[0];
    const Real sumY = Real(blendY) + update.off[1];
    const float sumZ = Round(Real(blendZ) + update.off[2]);
    update.blended[0] = Round(sumX + update.position[0]);
    update.blended[1] = Round(sumY + update.position[1]);
    update.blended[2] = Round(Real(sumZ) + update.position[2]);

    ai = vehicleAI;
    update.nav = static_cast<world::WRoadNav*>(
        TableOf<VehicleAITab>(ai).road(ai));
    unsigned char racing = 0;
    if (TableOf<PerpetratorTab>(update.perpetrator).racing(update.perpetrator) != 0 &&
        nativeServices->racing) {
        racing = 1;
    }
    update.nav->field_51 = racing;

    });
}

void AIActionPursuitOffRoad::PlaceOnRoad(SeekUpdate& update) {
    math::WithPrecision([&]<class Real>{
    if (update.nav->field_50 != 0) {
        // 0x00420AFA..0x00420BB1.
        const Real heat =
            TableOf<PerpetratorTab>(update.perpetrator).heat(update.perpetrator);
        update.nav->laneType = heat >= 3.0f ? 4 : 3;
        float drivePos[3];
        float driveDir[3];
        CopyVector(drivePos, update.nav->position);
        CopyVector(driveDir, update.nav->segmentDirection);
        math::UMath_Normalize(driveDir);
        float endOff[3];
        Real ahead =
            ProjectEndOffset<Real>(update.blended, drivePos, driveDir, endOff);
        float aheadSlot = Round(ahead);
        if (ahead >= -5.0f) {
            // 0x00420BB7..0x00420C9E: walk the nav forward in steps of 5.
            float endDir[3];
            CopyVector(endDir, update.direction);
            math::UMath_Normalize(endDir);
            if (aheadSlot > 5.0f) {
                do {
                    Nav(update.nav).Advance(0x40a00000u, endDir, 0u);
                    CopyVector(drivePos, update.nav->position);
                    CopyVector(driveDir, update.nav->segmentDirection);
                    math::UMath_Normalize(driveDir);
                    ahead = ProjectEndOffset<Real>(update.blended, drivePos, driveDir,
                                             endOff);
                    aheadSlot = Round(ahead);
                } while (ahead > 5.0f);
            }

            // 0x00420CA4..0x00420D4D: the lane.
            const float step =
                0.1f > aheadSlot ? 0.1f : aheadSlot;
            float driveSide[3];
            driveSide[0]=driveDir[2];
            driveSide[1]=0;
            driveSide[2] = Round(-Real(driveDir[0]));
            math::UMath_Normalize(driveSide);
            const float lane = Round(
                ((Real(driveSide[2]) * endOff[2] +
                  Real(driveSide[1]) * endOff[1]) +
                 Real(driveSide[0]) * endOff[0]) +
                update.nav->laneOffset);
            unsigned laneBits;
            __builtin_memcpy(&laneBits, &lane, sizeof laneBits);
            const Real snap =
                Nav(update.nav).Snap(laneBits);
            const float snapSlot = Round(snap);
            if (__builtin_fabsl(snap - lane) < 4.0f) {
                // 0x00420D53..0x00420E46.
                update.reset = 0;
                Nav(update.nav).ChangeLanes(RawWord(&snapSlot), 0u);
                Nav(update.nav).Advance(RawWord(&step), endDir, 0u);
                UpdateNativeRaceRoadVisibility(Nav(update.nav),update.position);
                const float* occludedAt = update.nav->position;
                if (update.nav->trailEnabled != 0 &&
                    (update.nav->occlusionSide[0] != 0 || update.nav->occlusionSide[1] != 0)) {
                    occludedAt = update.nav->occludedPosition;
                }
                float occluded[3];
                CopyVector(occluded, occludedAt);
                float away[3];
                away[0] = Round(Real(occluded[0]) - update.position[0]);
                away[1] = Round(Real(occluded[1]) - update.position[1]);
                away[2] = Round(Real(occluded[2]) - update.position[2]);
                const Real awayLength =
                    math::LengthOf_410180(away);
                const float awayLen = Round(awayLength);
                Real awayZ;
                if (awayLength > 0.00001f) {
                    const Real scale =
                        Real(Distance(update.blended, update.position)) /
                        awayLen;
                    away[0] = Round(Real(away[0]) * scale);
                    away[1] = Round(Real(away[1]) * scale);
                    awayZ = scale * away[2];
                } else {
                    awayZ = away[2];
                }
                update.blended[0] = Round(Real(away[0]) + update.position[0]);
                update.blended[1] = Round(Real(away[1]) + update.position[1]);
                update.blended[2] = Round(awayZ + update.position[2]);
            }
        }
    }

    });
}

void AIActionPursuitOffRoad::FinishSeek(SeekUpdate& update, float* const volatile& output) {
    math::WithPrecision([&]<class Real>{
    // 0x00420E4A..0x00420EA3.
    // 420E4A..420E70: first FLD precedes the late pointer read; output
    // stores may alias subsequent vector cells, so keep x/y/z sequential.
    for(unsigned axis=0;axis<3;++axis)output[axis]=Round(Real(update.blended[axis])-update.position[axis]);
    if (update.reset != 0) {
        update.nav->navigationMode = 2;
        update.nav->laneType = 3;
        auto& nav=Nav(update.nav);nav.trailEnabled=1;
        if(nav.cookieTrail){nav.cookieTrail->count=0;nav.cookieTrail->lastIndex=-1;}
        nav.field_4=0;UpdateNativeRaceTrail(nav,0x40400000u);
        void* const ai = vehicleAI;
        TableOf<VehicleAITab>(ai).roadMode(ai, 2);
    }

    });
}

}
#endif
