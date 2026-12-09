#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "core/field.h"
#include "game/math/vectors/vector_constant_operands.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/ai/pursuit/aiactionpursuitoffroad.h"
#include "game/ai/pursuit/pursuit_speed_history.h"
#include "game/ai/pursuit/offroad_pursuit_interfaces.h"
#include "game/attrib/instances/attrib.h"
#include "game/math/legacy/rawmath.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::math {
long double LengthOf_410180(const float* v);
long double UMath_Normalize(float* vector);
}  // namespace nfs::math
namespace nfs::sweep06 {
long double Distance_4100a0(const float* a, const float* b);
}  // namespace nfs::sweep06
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl
namespace nfs::world {
void NFS_THISCALL ChangeLanes_778250(void* self, float offset, float time);
void NFS_THISCALL ResetCookieTrail_774230(void* self);
void NFS_THISCALL WRoadNav_IncNavPosition(void* self, float distance, const float* heading, float speed);
long double NFS_THISCALL Snap_7749a0(void* self, unsigned bits);
void NFS_THISCALL UpdateOccluded_776600(void* self, unsigned char avoidables);
}  // namespace nfs::world
namespace nfs::sweep04 {
void NFS_THISCALL WRoadNav_SetCookieTrail(void* self, unsigned char flag);
}  // namespace nfs::sweep04
namespace nfs::ai {
namespace {
using namespace offroad;
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
using Attribute = void* NFS_THISCALL(void*, unsigned, int);
using Default = void*(unsigned);
using Normalize = long double(float*);
using Root = long double(float);
using Length = long double(const float*);
using Distance = long double(const float*, const float*);
using AdvanceRoad = void NFS_THISCALL(void*, unsigned, const float*, unsigned);
using SnapLane = long double NFS_THISCALL(void*, unsigned);
using ChangeLane = void NFS_THISCALL(void*, unsigned, unsigned);
using NavByte = void NFS_THISCALL(void*, unsigned char);
using NavReset = void NFS_THISCALL(void*);
// 420B63/420C50: z is rounded into the vector while its projection stays wide.
long double ProjectEndOffset(const float* blended, const float* drivePos,
                             const float* driveDir, float* endOff) {
    endOff[0] = Round(Wide(blended[0]) - drivePos[0]);
    endOff[1] = Round(Wide(blended[1]) - drivePos[1]);
    const long double z = Wide(blended[2]) - drivePos[2];
    endOff[2] = Round(z);
    return (z * driveDir[2] + Wide(endOff[0]) * driveDir[0]) +
           Wide(driveDir[1]) * endOff[1];
}
}  // namespace
struct AIActionPursuitOffRoad::SeekUpdate {
    float position[3], targetPos[3], targetVel[3], targetDir[3];
    float center[3], future[3], direction[3], seekPos[3], seekFuture[3];
    float road[3], plain[3], off[3], blended[3];
    void* perpetrator;
    void* targetAI;
    offroad::Road* nav;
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
        const auto copyDefault = [](float* out) {
            ::nfs::StoreWord(out, 0u, ::nfs::math::ReadZeroVectorOperandBits<0>());
            ::nfs::StoreWord(out, 4u, ::nfs::math::ReadZeroVectorOperandBits<1>());
            ::nfs::StoreWord(out, 8u, ::nfs::math::ReadZeroVectorOperandBits<2>());
        };
        copyDefault(update.targetVel);
        copyDefault(update.targetDir);
    }

    bool moving = false;
    if (void* const simable = target->motionOwner) {
        void* const rigid = TableOf<MotionOwnerTab>(simable).motion(simable);
        const long double speed =
            TableOf<BodyTab>(rigid).speed(rigid);
        moving = !(speed < 1.0f);
    }
    if (moving) {
        ::nfs::Named<Normalize>(&::nfs::math::UMath_Normalize)(update.targetDir);
    } else {
        CopyVector(update.targetDir, target->heading);
    }

    update.perpetrator = nullptr;
    if (void* const simable = target->motionOwner) {
        update.perpetrator = ::nfs::stl::SortedFindValue8(
            Registry(simable), CodeAddress(0x004037e0u));
    }
    update.targetAI = nullptr;
    if (void* const simable = target->motionOwner) {
        update.targetAI = ::nfs::stl::SortedFindValue8(
            Registry(simable), CodeAddress(0x00403700u));
    }
}

void AIActionPursuitOffRoad::OffsetTargetRoad(SeekUpdate& update) {
    // 0x0042051D..0x004205FA.
    auto* const startNav = static_cast<Road*>(
        TableOf<VehicleAITab>(update.targetAI).currentRoad(update.targetAI));
    auto* const endNav = static_cast<Road*>(
        TableOf<VehicleAITab>(update.targetAI).futureRoad(update.targetAI));
    if (startNav->valid != 0 && endNav->valid != 0) {
        CopyVector(update.center, startNav->position);
        CopyVector(update.future, endNav->position);
        update.direction[0] = Round(Wide(update.future[0]) - update.center[0]);
        update.direction[1] = Round(Wide(update.future[1]) - update.center[1]);
        update.direction[2] = Round(Wide(update.future[2]) - update.center[2]);
    } else {
        CopyVector(update.center, update.targetPos);
        update.future[0] = Round(Wide(update.targetPos[0]) + update.targetVel[0]);
        update.future[1] = Round(Wide(update.targetVel[1]) + update.targetPos[1]);
        update.future[2] = Round(Wide(update.targetVel[2]) + update.targetPos[2]);
        CopyVector(update.direction, update.targetDir);
    }

    // 0x004205FE..0x00420724.
    void* const formation = pursuitAI;
    float offset[3];
    CopyVector(offset, TableOf<PursuitTab>(formation).formationOffset(formation));
    float side[3];
    StoreWord(side, 0, RawWord(update.direction + 2));
    StoreWord(side, 4, 0u);
    side[2] = Round(-Wide(update.direction[0]));
    ::nfs::Named<Normalize>(&::nfs::math::UMath_Normalize)(side);
    ::nfs::Named<Normalize>(&::nfs::math::UMath_Normalize)(update.direction);

    const long double alongX = Wide(offset[2]) * update.direction[0];
    const float alongY = Round(Wide(update.direction[1]) * offset[2]);
    const float alongZ = Round(Wide(offset[2]) * update.direction[2]);
    const float acrossX = Round(Wide(side[0]) * offset[0]);
    const float acrossY = Round(Wide(side[1]) * offset[0]);
    const long double acrossZ = Wide(side[2]) * offset[0];
    update.seekPos[0] = Round((Wide(update.center[0]) + alongX) + acrossX);
    update.seekPos[1] = Round((Wide(update.center[1]) + alongY) + acrossY);
    const float nearZ = Round(Wide(update.center[2]) + alongZ);
    update.seekPos[2] = Round(Wide(nearZ) + acrossZ);
    update.seekFuture[0] = Round((Wide(update.future[0]) + alongX) + acrossX);
    update.seekFuture[1] = Round((Wide(update.future[1]) + alongY) + acrossY);
    const float farZ = Round(Wide(update.future[2]) + alongZ);
    update.seekFuture[2] = Round(Wide(farZ) + acrossZ);
}

void AIActionPursuitOffRoad::ScaleSeekReach(SeekUpdate& update) {
    // 0x00420726..0x00420755: the delayed speed.
    void* const instance =
        TableOf<PerpetratorTab>(update.perpetrator).attributes(update.perpetrator);
    void* level = ::nfs::Named<Attribute>(&::nfs::attrib::GetValuePtr)(
        instance, 0x0f575b64u, 0);
    if (level == nullptr) {
        level = ::nfs::Named<Default>(&::nfs::attrib::DefaultValuePtr)(4);
    }
    // The original pushes this word without an x87 load/store. Preserve NaN
    // bits and let the history perform its own first floating-point load.
    unsigned backBits;
    __builtin_memcpy(&backBits, level, sizeof backBits);
    const float delay = Round(PursuitHistorySampleEntry(
        reinterpret_cast<PursuitSpeedHistory*>(&field_60), backBits));

    // 0x00420759..0x004207E4: the road offset.
    update.road[0] = Round(Wide(update.seekFuture[0]) - update.seekPos[0]);
    update.road[1] = Round(Wide(update.seekFuture[1]) - update.seekPos[1]);
    update.road[2] = Round(Wide(update.seekFuture[2]) - update.seekPos[2]);
    const long double roadLength =
        ::nfs::Named<Root>(&::nfs::math::SquareRootRaw)(Round(
            (Wide(update.road[0]) * update.road[0] + Wide(update.road[2]) * update.road[2]) +
            Wide(update.road[1]) * update.road[1]));
    float roadLen = Round(roadLength);
    if (roadLength > NFS_OBJ(sharedFloat1eMinus5)) {
        const long double scale = Wide(delay) / roadLen;
        roadLen = delay;
        update.road[0] = Round(Wide(update.road[0]) * scale);
        update.road[1] = Round(Wide(update.road[1]) * scale);
        update.road[2] = Round(Wide(update.road[2]) * scale);
    }

    // 0x004207E6..0x00420855: the plain offset.
    CopyVector(update.plain, update.targetVel);
    const long double plainLength =
        ::nfs::Named<Root>(&::nfs::math::SquareRootRaw)(Round(
            (Wide(update.targetVel[0]) * update.targetVel[0] +
             Wide(update.targetVel[2]) * update.targetVel[2]) +
            Wide(update.targetVel[1]) * update.targetVel[1]));
    if (plainLength > NFS_OBJ(sharedFloat1eMinus5)) {
        const long double scale = Wide(delay) / plainLength;
        update.plain[0] = Round(Wide(update.plain[0]) * scale);
        update.plain[1] = Round(Wide(update.plain[1]) * scale);
        update.plain[2] = Round(Wide(update.plain[2]) * scale);
    }

    // 0x00420857..0x00420A32: the seek offset, stretched along the road.
    update.off[0] = Round(Wide(update.seekPos[0]) - update.position[0]);
    update.off[1] = Round(Wide(update.seekPos[1]) - update.position[1]);
    update.off[2] = Round(Wide(update.seekPos[2]) - update.position[2]);
    const long double seekLength =
        ::nfs::Named<Root>(&::nfs::math::SquareRootRaw)(Round(
            (Wide(update.off[0]) * update.off[0] + Wide(update.off[2]) * update.off[2]) +
            Wide(update.off[1]) * update.off[1]));
    if (seekLength > NFS_OBJ(sharedFloat1eMinus5)) {
        const long double inverse = Wide(1.0f) / seekLength;
        const long double dot = (Wide(update.off[2]) * update.direction[2] +
                                 Wide(update.off[1]) * update.direction[1]) +
                                Wide(update.off[0]) * update.direction[0];
        const float along = Round(dot * inverse);

        long double reach = Wide(delay) * NFS_OBJ(aiOneFifth, .value);
        if (NFS_OBJ(helicopterPursuitActionConstants, .minimumOffroadReach) > reach) {
            reach = NFS_OBJ(helicopterPursuitActionConstants, .minimumOffroadReach);
        }
        reach = inverse * reach;
        if (1.0f < reach) {
            reach = 1.0f;
        }

        const long double tenfold = Wide(along) * 10.0f;
        const float tenfoldSlot = Round(tenfold);
        long double slide;
        if (tenfold > -1.0f) {
            slide = tenfoldSlot;
            if (1.0f < tenfoldSlot) {
                slide = 1.0f;
            }
        } else {
            slide = -1.0f;
        }
        const long double blend = (slide + 1.0f) * 0.5f;
        const long double stretch =
            reach * (1.0f - blend) + blend * NFS_OBJ(rdata_00891074);

        if (roadLen >= NFS_OBJ(sharedFloat1eMinus5)) {
            const long double dotRoad =
                (Wide(update.off[0]) * update.road[0] + Wide(update.off[2]) * update.road[2]) +
                Wide(update.off[1]) * update.road[1];
            const long double k = dotRoad / (Wide(roadLen) * roadLen);
            const float paraX = Round(Wide(update.road[0]) * k);
            const float paraY = Round(Wide(update.road[1]) * k);
            const long double paraZ = k * update.road[2];
            const float perpX = Round(Wide(update.off[0]) - paraX);
            const float perpY = Round(Wide(update.off[1]) - paraY);
            const float perpZ = Round(Wide(update.off[2]) - paraZ);
            update.off[0] = Round(Wide(paraX) * stretch + perpX);
            update.off[1] = Round(Wide(paraY) * stretch + perpY);
            update.off[2] = Round(paraZ * stretch + perpZ);
        }
    }
}

void AIActionPursuitOffRoad::BlendTether(SeekUpdate& update) {
    // 0x00420A37..0x00420ABA: blend by TETHER_WEIGHT and place.
    void* ai = vehicleAI;
    void* const attributes =
        TableOf<VehicleAITab>(ai).attributes(ai);
    const long double tether =
        Wide(*static_cast<AttributeValues*>(attributes)->values) * NFS_OBJ(earlySharedFloat0p01);
    update.reset = 1;
    const long double blendX = (Wide(update.plain[0]) - update.road[0]) * tether + update.road[0];
    const float blendY =
        Round((Wide(update.plain[1]) - update.road[1]) * tether + update.road[1]);
    const float blendZ =
        Round((Wide(update.plain[2]) - update.road[2]) * tether + update.road[2]);
    const long double sumX = blendX + update.off[0];
    const long double sumY = Wide(blendY) + update.off[1];
    const float sumZ = Round(Wide(blendZ) + update.off[2]);
    update.blended[0] = Round(sumX + update.position[0]);
    update.blended[1] = Round(sumY + update.position[1]);
    update.blended[2] = Round(Wide(sumZ) + update.position[2]);

    ai = vehicleAI;
    update.nav = static_cast<Road*>(
        TableOf<VehicleAITab>(ai).road(ai));
    unsigned char racing = 0;
    if (TableOf<PerpetratorTab>(update.perpetrator).racing(update.perpetrator) != 0 &&
        Global<unsigned char>(NFS_AT(bss_009B3829)) != 0) {
        racing = 1;
    }
    update.nav->racing = racing;
}

void AIActionPursuitOffRoad::PlaceOnRoad(SeekUpdate& update) {
    if (update.nav->valid != 0) {
        // 0x00420AFA..0x00420BB1.
        const long double heat =
            TableOf<PerpetratorTab>(update.perpetrator).heat(update.perpetrator);
        update.nav->mode = heat >= 3.0f ? 4 : 3;
        float drivePos[3];
        float driveDir[3];
        CopyVector(drivePos, update.nav->position);
        CopyVector(driveDir, update.nav->direction);
        ::nfs::Named<Normalize>(&::nfs::math::UMath_Normalize)(driveDir);
        float endOff[3];
        long double ahead =
            ProjectEndOffset(update.blended, drivePos, driveDir, endOff);
        float aheadSlot = Round(ahead);
        if (ahead >= -5.0f) {
            // 0x00420BB7..0x00420C9E: walk the nav forward in steps of 5.
            float endDir[3];
            CopyVector(endDir, update.direction);
            ::nfs::Named<Normalize>(&::nfs::math::UMath_Normalize)(endDir);
            if (aheadSlot > 5.0f) {
                do {
                    ::nfs::Named<AdvanceRoad>(reinterpret_cast<AdvanceRoad*>(&::nfs::world::WRoadNav_IncNavPosition))(update.nav, 0x40a00000u, endDir, 0u);
                    CopyVector(drivePos, update.nav->position);
                    CopyVector(driveDir, update.nav->direction);
                    ::nfs::Named<Normalize>(&::nfs::math::UMath_Normalize)(driveDir);
                    ahead = ProjectEndOffset(update.blended, drivePos, driveDir,
                                             endOff);
                    aheadSlot = Round(ahead);
                } while (ahead > 5.0f);
            }

            // 0x00420CA4..0x00420D4D: the lane.
            const float step =
                NFS_OBJ(earlySharedFloat0p1) > aheadSlot ? 0.1f : aheadSlot;
            float driveSide[3];
            StoreWord(driveSide, 0, RawWord(driveDir + 2));
            StoreWord(driveSide, 4, 0u);
            driveSide[2] = Round(-Wide(driveDir[0]));
            ::nfs::Named<Normalize>(&::nfs::math::UMath_Normalize)(driveSide);
            const float lane = Round(
                ((Wide(driveSide[2]) * endOff[2] +
                  Wide(driveSide[1]) * endOff[1]) +
                 Wide(driveSide[0]) * endOff[0]) +
                update.nav->lane);
            unsigned laneBits;
            __builtin_memcpy(&laneBits, &lane, sizeof laneBits);
            const long double snap =
                ::nfs::Named<SnapLane>(&::nfs::world::Snap_7749a0)(
                    update.nav, laneBits);
            const float snapSlot = Round(snap);
            if (__builtin_fabsl(snap - lane) < 4.0f) {
                // 0x00420D53..0x00420E46.
                update.reset = 0;
                ::nfs::Named<ChangeLane>(reinterpret_cast<ChangeLane*>(&::nfs::world::ChangeLanes_778250))(update.nav, RawWord(&snapSlot), 0u);
                ::nfs::Named<AdvanceRoad>(reinterpret_cast<AdvanceRoad*>(&::nfs::world::WRoadNav_IncNavPosition))(update.nav, RawWord(&step), endDir, 0u);
                ::nfs::Named<NavByte>(
                    &::nfs::world::UpdateOccluded_776600)(update.nav, 1u);
                const float* occludedAt = update.nav->position;
                if (update.nav->occluded != 0 &&
                    (update.nav->occlusionFirst != 0 || update.nav->occlusionLast != 0)) {
                    occludedAt = update.nav->occludedPosition;
                }
                float occluded[3];
                CopyVector(occluded, occludedAt);
                float away[3];
                away[0] = Round(Wide(occluded[0]) - update.position[0]);
                away[1] = Round(Wide(occluded[1]) - update.position[1]);
                away[2] = Round(Wide(occluded[2]) - update.position[2]);
                const long double awayLength =
                    ::nfs::Named<Length>(&::nfs::math::LengthOf_410180)(away);
                const float awayLen = Round(awayLength);
                long double awayZ;
                if (awayLength > NFS_OBJ(sharedFloat1eMinus5)) {
                    const long double scale =
                        ::nfs::Named<Distance>(&::nfs::sweep06::Distance_4100a0)(
                            update.blended, update.position) /
                        awayLen;
                    away[0] = Round(Wide(away[0]) * scale);
                    away[1] = Round(Wide(away[1]) * scale);
                    awayZ = scale * away[2];
                } else {
                    awayZ = away[2];
                }
                update.blended[0] = Round(Wide(away[0]) + update.position[0]);
                update.blended[1] = Round(Wide(away[1]) + update.position[1]);
                update.blended[2] = Round(awayZ + update.position[2]);
            }
        }
    }
}

void AIActionPursuitOffRoad::FinishSeek(SeekUpdate& update, float* const volatile& output) {
    // 0x00420E4A..0x00420EA3.
    // 420E4A..420E70: first FLD precedes the late pointer read; output
    // stores may alias subsequent vector cells, so keep x/y/z sequential.
    asm volatile("flds 0(%0)\n\tmov %2,%%eax\n\tfsubs 0(%1)\n\tfstps 0(%%eax)\n\t"
                 "flds 4(%0)\n\tfsubs 4(%1)\n\tfstps 4(%%eax)\n\t"
                 "flds 8(%0)\n\tfsubs 8(%1)\n\tfstps 8(%%eax)"
                 : : "r"(update.blended), "r"(update.position), "m"(output)
                 : "eax", "memory", "st");
    if (update.reset != 0) {
        update.nav->state = 2;
        update.nav->mode = 3;
        ::nfs::Named<NavByte>(
            &::nfs::sweep04::WRoadNav_SetCookieTrail)(update.nav, 1u);
        ::nfs::Named<NavReset>(&::nfs::world::ResetCookieTrail_774230)(update.nav);
        void* const ai = vehicleAI;
        TableOf<VehicleAITab>(ai).roadMode(ai, 2);
    }
}

struct OffRoadSeekEntry {
    __attribute__((noipa)) static void Run(AIActionPursuitOffRoad* action,
                                          float* const volatile& output) {
        action->UpdateSeekArgument(output);
    }
};
__attribute__((naked)) void NFS_THISCALL UpdateSeek_420400(
    [[maybe_unused]] void* self, [[maybe_unused]] float* seek) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tlea 8(%%esp),%%esp\n\tret $4"
                 : : "i"(&OffRoadSeekEntry::Run));
    __builtin_unreachable();
}
}  // namespace nfs::ai
NFS_BIND_CODE(0x00420400, nfs::ai::UpdateSeek_420400);
NFS_DIAGNOSTIC_CODE(0x00420400, nfs::ai::UpdateSeek_420400);
