#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/ai/ai_asset_names.h"
#include "core/hash.h"
#include "game/math/vectors/vector_constants.h"
#include "game/car/vehicles/helicopter_vehicle_kind.h"
#include "game/stl/algorithms/byte_record_sort.h"
#include "game/ai/pursuit/aipursuit.h"
#include "game/ai/pursuit/pursuit_formation_interfaces.h"
#include "game/ai/pursuit/pursuit_circle_assignment.h"
#include "game/math/legacy/rawmath.h"
#include "game/memory/legacy/memory.h"
#include "platform/runtime_cleanup.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
long double LengthOf_410180(const float*);
long double UMath_Normalize(float*);
}
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void*, unsigned);
void NFS_THISCALL Reserve_438fa0(void*, unsigned);
}
namespace nfs::ai {
namespace {
constexpr float circleSupportRange = 60.0f;

using namespace formation;
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
using PushRecord = void NFS_THISCALL(void*, const void*);
using Angle = long double(float, float);
using Destructor = void NFS_THISCALL(void*);
}
struct AIPursuit::CircleUpdate {
    AIPursuit* pursuit;
    formation::CircleArguments* arguments;
    formation::ScratchVector records;
    formation::ScratchVector* inputCops;
    volatile bool constructed;
    unsigned char result;
    float heading[3], side[3], centre[3], relative[3];
    formation::CircleRecord record;
};
unsigned char AIPursuit::AssignCircle(void* cops, int count, float inner, float outer) {
    formation::CircleArguments arguments{cops, count, inner, outer};
    return AssignCircleArgument(arguments);
}
unsigned char AIPursuit::AssignCircleArgument(formation::CircleArguments& arguments) {
    formation::ClampCircleRadii(arguments.inner, arguments.outer);
    CircleUpdate update;
    update.pursuit = this;
    update.arguments = &arguments;
    update.constructed = false;
    platform::RunWithRuntimeCleanup(RunCircleUpdate, UnwindCircleUpdate, &update);
    return update.result;
}
void AIPursuit::UnwindCircleUpdate(void* payload) {
    auto& update = *static_cast<CircleUpdate*>(payload);
    if (update.constructed) {
        update.constructed = false;
        CodeAt<Destructor>(0x004326f0u)(&update.records);
    }
}
void AIPursuit::RunCircleUpdate(void* payload) {
    auto& update = *static_cast<CircleUpdate*>(payload);
    update.records.Initialize();
    auto* const cops = static_cast<formation::ScratchVector*>(update.arguments->cops);
    update.inputCops = cops;
    const unsigned first = cops->first;
    // 441119 reads first before arming state0 at44111E.
    asm volatile("" : : "r"(first) : "memory");
    update.constructed = true;
    const unsigned reserve = first == 0 ? 0u :
        static_cast<unsigned>(static_cast<int>(cops->last - first) >> 2);
    stl::Reserve_438fa0(&update.records, reserve);
    update.pursuit->GatherCircleParticipants(update);
    update.pursuit->PlaceCircleParticipants(update);
}
void AIPursuit::GatherCircleParticipants(CircleUpdate& update) {
    auto* const target = static_cast<formation::Target*>(
        TableOf<PursuitTable>(&field_48).target(&field_48));
    const float* source = target->heading;
    if (void* const mover = target->motionOwner) {
        void* const body = TableOf<MotionOwnerTable>(mover).motion(mover);
        const long double speed = TableOf<MotionTable>(body).speed(body);
        if (!(speed < NFS_OBJ(rdata_00891080))) {
            if (void* const again = target->motionOwner) {
                void* const motion = TableOf<MotionOwnerTable>(again).motion(again);
                source = TableOf<MotionTable>(motion).velocity(motion);
            } else source = ::nfs::math::vectorConstants.zeroVector;
        }
    }
    __builtin_memcpy(update.heading, source, sizeof(update.heading));
    math::UMath_Normalize(update.heading);
    update.side[0] = update.heading[2];
    update.side[1] = 0.0f;
    update.side[2] = -update.heading[0];
    math::UMath_Normalize(update.side);
    __builtin_memcpy(update.centre, target->position, sizeof(update.centre));
    const unsigned flee = ::nfs::HashString_5cc240(
        reinterpret_cast<const char*>(NFS_AT(fleePursuitGoalName)));
    auto* cops = update.inputCops;
    for (unsigned char** cursor = reinterpret_cast<unsigned char**>(cops->first);
         cursor != reinterpret_cast<unsigned char**>(cops->last); ++cursor) {
        unsigned char* const vehicle = *cursor;
        void* const cop = stl::SortedFindValue8(Registry(vehicle), CodeAddress(0x00403700u));
        if (cop == nullptr) {
            continue;
        }
        do {
            void* const simable = TableOf<CopTable>(cop).vehicle(cop);
            const float* const origin = TargetPosition(this->target);
            const float* const where = TableOf<CopTable>(simable).position(simable);
            const long double dx = static_cast<long double>(where[0]) - origin[0];
            const long double dy = static_cast<long double>(where[1]) - origin[1];
            const long double dz = static_cast<long double>(where[2]) - origin[2];
            const float square =
                static_cast<float>(dz * dz + dy * dy + dx * dx);
            if (math::SquareRootRaw(square) >
                circleSupportRange) {
                break;
            }
            if (TableOf<CopTable>(cop).active(cop) == 0) {
                break;
            }
            if (*TableOf<VehicleTable>(vehicle).goal(vehicle) !=
                NFS_OBJ(sharedNullGameKey)) {
                break;
            }
            if (*TableOf<CopTable>(cop).currentGoal(cop) == flee) {
                break;
            }
            void* const owner = TableOf<CopTable>(cop).vehicle(cop);
            if (*TableOf<VehicleTable>(owner).kind(owner) ==
                ::nfs::car::HelicopterVehicleKind()) {
                break;
            }
            void* const placed = TableOf<CopTable>(cop).vehicle(cop);
            const float* const now =
                TableOf<CopTable>(placed).position(placed);
            update.relative[0] = static_cast<float>(static_cast<long double>(now[0]) -
                                           update.centre[0]);
            update.relative[1] = static_cast<float>(static_cast<long double>(now[1]) -
                                           update.centre[1]);
            update.relative[2] = static_cast<float>(static_cast<long double>(now[2]) -
                                           update.centre[2]);
            volatile float distance_slot =
                math::LengthOf_410180(update.relative);
            volatile float along_slot =
                static_cast<long double>(update.heading[1]) * update.relative[1] +
                static_cast<long double>(update.relative[2]) * update.heading[2] +
                static_cast<long double>(update.relative[0]) * update.heading[0];
            volatile float across_slot =
                static_cast<long double>(update.side[2]) * update.relative[2] +
                static_cast<long double>(update.side[1]) * update.relative[1] +
                static_cast<long double>(update.relative[0]) * update.side[0];
            const float along = along_slot;
            const float across = across_slot;
            update.record.angle = static_cast<float>(
                CodeAt<Angle>(0x0040aaa0u)(along, across));
            update.record.vehicle = vehicle;
            const unsigned distanceWord = *reinterpret_cast<const volatile unsigned*>(&distance_slot);
            __builtin_memcpy(&update.record.distance, &distanceWord, sizeof(distanceWord));
            CodeAt<PushRecord>(0x0043c820u)(&update.records, &update.record);
        } while (false);
        // Native reloads this incoming cell only after a non-null interface.
        cops = static_cast<formation::ScratchVector*>(update.arguments->cops);
    }

}
void AIPursuit::PlaceCircleParticipants(CircleUpdate& update) {
    unsigned char* const records = reinterpret_cast<unsigned char*>(update.records.first);
    const int found = records == nullptr ? 0 :
        static_cast<int>(update.records.last - update.records.first) / 12;
    if (found == 0) {
        update.constructed = false;
        if (records != nullptr) memory::PoolFree(records,
            static_cast<unsigned>(static_cast<int>(update.records.capacity -
                reinterpret_cast<unsigned>(records)) / 12) * 12u, nullptr);
        update.result = 0;
        return;
    }
    // 441427 snapshots count before qsort; radii are late physical-cell reads.
    const int count = update.arguments->count;
    int outside = 0;
    int inside = found;
    if (found > count) {
        stl::ByteRecordSort::Sort(records, static_cast<unsigned>(found), 12,
                          CodeAddress<::nfs::stl::RecordComparison*>(0x0040ab90u));
        outside = found - count;
        // 441440 moves the late radius DWORD without an x87 load.
        formation::AssignCopsInCircle_40abb0(
            reinterpret_cast<formation::CircleRecord*>(records), outside,
            *reinterpret_cast<const volatile unsigned*>(&update.arguments->outer),
            update.heading, update.side);
        inside = count;
    }
    // 44146B reads inner only after the outside placement callback.
    formation::AssignCopsInCircle_40abb0(
        reinterpret_cast<formation::CircleRecord*>(records + outside * 12), inside,
        *reinterpret_cast<const volatile unsigned*>(&update.arguments->inner),
        update.heading, update.side);
    const unsigned bytes = static_cast<unsigned>(static_cast<int>(
        update.records.capacity - reinterpret_cast<unsigned>(records)) / 12) * 12u;
    update.constructed = false;
    memory::PoolFree(records, bytes, nullptr);
    update.result = 1;
}
}  // namespace nfs::ai
