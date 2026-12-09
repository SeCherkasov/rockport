#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/sim/object_index_storage.h"
#include "game/world/roads/wroadnav.h"
#include "game/ai/legacy/gps.h"

#include "core/original.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai { bool NFS_THISCALL WRoadNav_OnPath(void*); }
namespace nfs::math { float* NormaliseIntoGated(const float*, float*); }
namespace nfs::stl { void* NFS_THISCALL SortedFindValue8(void*, unsigned); }
namespace nfs::sweep13 { void NFS_THISCALL WRoadNav_CancelPathFinding(void*); }

namespace nfs::ai {
namespace {
using Word = unsigned __attribute__((may_alias));
using Interface = void* NFS_THISCALL(void*, unsigned);
using Query = unsigned NFS_THISCALL(void*);
using Cancel = void NFS_THISCALL(void*);
using OnPath = bool NFS_THISCALL(void*);
using Normalize = float*(const float*, float*);

volatile Word& WordAt(void* object, unsigned offset) {
    return *reinterpret_cast<volatile Word*>(static_cast<unsigned char*>(object) + offset);
}
Query* QuerySlot(void* object, unsigned offset) {
    const unsigned table = WordAt(object, 0u);
    return *reinterpret_cast<Query* volatile*>(table + offset);
}

unsigned short CompareRange(const volatile unsigned& incoming) {
    unsigned short status;
    // Read the physical range word after Cancel. The comparison pops its
    // operand and preserves the native control word and unordered behavior.
    asm volatile("flds %1\n\tfcomps %2\n\tfnstsw %0"
        : "=a"(status)
        : "m"(incoming),
          "m"(*reinterpret_cast<const float*>(NFS_AT(earlySharedFloat0p1)))
        : "st", "memory");
    return status;
}
}  // namespace

unsigned char Gps::EngageIncoming(volatile GpsEngageArguments* arguments) {
    const volatile unsigned* const target = arguments->target;
    guidanceState = 0u;
    targetWords[0] = target[0];
    targetWords[1] = target[1];
    targetWords[2] = target[2];
    void* const navigator = &field_78;
    Named<Cancel>(&sweep13::WRoadNav_CancelPathFinding)(navigator);

    const unsigned short status = CompareRange(arguments->rangeWord);
    pathFlag = 0u;
    unknown36c = 0u;
    progressWord = 0u;
    // TEST AH,5 / JP selects the original DWORD for equal, above and
    // unordered. This second read follows the three stores above.
    rangeWord = (status & 0x0500u) == 0x0100u
        ? 0x43480000u : arguments->rangeWord;

    if (*reinterpret_cast<volatile Word*>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::CountOffset(1u))) == 0u) return 0u;
    const unsigned list = *reinterpret_cast<volatile Word*>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::WordsOffset(1u)));
    void* const player = reinterpret_cast<void*>(*reinterpret_cast<volatile Word*>(list));
    if (player == nullptr) return 0u;
    void* const car = Named<Interface>(&stl::SortedFindValue8)(
        reinterpret_cast<void*>(WordAt(player, 4u)), CodeAddress(0x004039c0u));
    if (car == nullptr) return 0u;

    const unsigned heading = QuerySlot(car, 0x98u)(car);
    const unsigned point = QuerySlot(car, 4u)(car);
    pathPolicyWord = 3u;
    world::WRoadNav::SetPathPolicy(static_cast<world::WRoadNav*>(navigator), 3u);
    pathResetWord = 0u;
    world::WRoadNav::InitializeAtPoint(
        static_cast<world::WRoadNav*>(navigator), point, heading, 1u, 0x3f800000u);
    if (hasPath == 0u ||
        world::WRoadNav::FindPathNow(static_cast<world::WRoadNav*>(navigator),
            const_cast<unsigned*>(targetWords), nullptr, nullptr) == 0u ||
        !Named<OnPath>(&WRoadNav_OnPath)(navigator)) return 0u;

    positionWords[0] = routePositionWords[0];
    positionWords[1] = routePositionWords[1];
    positionWords[2] = routePositionWords[2];
    directionWords[0] = routeDirectionWords[0];
    directionWords[1] = routeDirectionWords[1];
    directionWords[2] = routeDirectionWords[2];
    auto* const direction = reinterpret_cast<float*>(const_cast<unsigned*>(directionWords));
    Named<Normalize>(&math::NormaliseIntoGated)(direction, direction);
    guidanceState = 2u;
    speedWord = 0x41a00000u;
    return 1u;
}

unsigned char Gps::Engage(const volatile unsigned* target, unsigned range) {
    volatile GpsEngageArguments outgoing{target, range};
    return EngageIncoming(&outgoing);
}
}  // namespace nfs::ai
