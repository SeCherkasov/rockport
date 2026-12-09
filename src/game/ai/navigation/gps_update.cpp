#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/sim/object_index_storage.h"
#include "game/math/scalar/near_zero.h"
#include "game/message/events/event_record_storage.h"
#include "game/world/roads/wroadnav.h"
#include "game/ai/legacy/gps.h"

#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai { bool NFS_THISCALL WRoadNav_OnPath(void*); }
namespace nfs::math { float* NormaliseIntoGated(const float*, float*); }
namespace nfs::memory { void* BumpAllocate(unsigned); }
namespace nfs::stl { void* NFS_THISCALL SortedFindValue8(void*, unsigned); }

namespace nfs::ai {
namespace {
using Word = unsigned __attribute__((may_alias));
using Float = float __attribute__((may_alias));
using Find = void* NFS_THISCALL(void*, unsigned);
using Query = void* NFS_THISCALL(void*);
using Position = void NFS_THISCALL(void*, float*);
using OnPath = bool NFS_THISCALL(void*);
using Retry = void NFS_THISCALL(void*, void*, int);
using Normalize = float*(const float*, float*);
using Allocate = void*(unsigned);
using ReleaseEvent = void(void*, unsigned);
// These native calls return ST(0). Keep that value wide until the caller's
// explicit DWORD stores, including the unrounded Clamp comparison.
using Clamp = long double(float, float, float);
using Pick = long double(float, float);
using Advance = void NFS_THISCALL(void*, unsigned, float*, int);
using Distance = long double(const void*, const void*);

volatile Word& WordAt(void* object, unsigned offset) {
    return *reinterpret_cast<volatile Word*>(static_cast<unsigned char*>(object) + offset);
}
template<class Fn> Fn* Slot(void* object, unsigned offset) {
    const unsigned table = WordAt(object, 0u);
    return *reinterpret_cast<Fn* volatile*>(table + offset);
}
const volatile Float& FloatWord(const volatile unsigned& word) {
    return reinterpret_cast<const volatile Float&>(word);
}
long double ReadFloat(const volatile unsigned& word) {
    long double value;
    asm volatile("flds %1" : "=t"(value) : "m"(word) : "memory");
    return value;
}
unsigned short Compare(long double value, const volatile Float& other) {
    unsigned short status;
    asm volatile("fcomps %2\n\tfnstsw %0"
        : "=a"(status) : "t"(value), "m"(other) : "st", "memory");
    return status;
}
void StoreFloat(volatile unsigned& word, long double value) {
    asm volatile("fstps %0" : "=m"(word) : "t"(value) : "st", "memory");
}

struct UpdateContext {
    Gps* gps;
    volatile unsigned* elapsedWord;
    volatile int eventStage;
};
void ReleaseEventCredit(void* payload) {
    auto& context = *static_cast<UpdateContext*>(payload);
    if (context.eventStage < 0) return;
    // FuncInfo 0x008C96DC has three independent credits, each returning to
    // state -1. Each action reads the original S4 again, then releases 8 bytes.
    context.eventStage = -1;
    void* const event = reinterpret_cast<void*>(*context.elapsedWord);
    CodeAt<ReleaseEvent>(0x00627420u)(event, 8u);
}
void PostEvent(UpdateContext& context, ::nfs::message::EventRecordStorage::HeaderInitializer* constructor,
               int stage) {
    void* const event = Named<Allocate>(&memory::BumpAllocate)(8u);
    *context.elapsedWord = reinterpret_cast<unsigned>(event);
    context.eventStage = stage;
    if (event != nullptr) constructor(event);
}

void UpdateRoute(void* payload) {
    auto& context = *static_cast<UpdateContext*>(payload);
    Gps& gps = *context.gps;
    if (gps.guidanceState == 0u) return;
    if (*reinterpret_cast<volatile Word*>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::CountOffset(1u))) == 0u) {
        gps.guidanceState = 0u;
        return;
    }
    const unsigned list = *reinterpret_cast<volatile Word*>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::WordsOffset(1u)));
    void* const player = reinterpret_cast<void*>(*reinterpret_cast<volatile Word*>(list));
    if (player == nullptr) {
        gps.guidanceState = 0u;
        return;
    }
    void* const guide = Named<Find>(&stl::SortedFindValue8)(
        reinterpret_cast<void*>(WordAt(player, 4u)), CodeAddress(0x004039f0u));
    if (guide == nullptr) {
        gps.guidanceState = 0u;
        return;
    }
    void* const road = Slot<Query>(guide, 0x20u)(guide);
    const auto* const heading = static_cast<const volatile float*>(
        Slot<Query>(guide, 0x24u)(guide));
    float point[3];
    Slot<Position>(player, 0xb8u)(player, point);
    void* const navigator = &gps.field_78;
    gps.pathPolicyWord = 3u;
    world::WRoadNav::InitializeAtPoint(
        static_cast<world::WRoadNav*>(navigator), reinterpret_cast<unsigned>(road),
        reinterpret_cast<unsigned>(point), 1, 0x3f800000u);
    if (Named<OnPath>(&WRoadNav_OnPath)(navigator)) {
        gps.guidanceState = 2u;
    } else {
        gps.guidanceState = 1u;
        gps.pathPolicyWord = 3u;
        CodeAt<Retry>(0x007781e0u)(navigator, road, 1);
        if (gps.hasPath == 0u) {
            PostEvent(context, &::nfs::message::EventRecordStorage::InitializeHeader<
                ::nfs::message::QueuedEventHeader::GPSLost>, 0);
            gps.guidanceState = 0u;
            return;
        }
    }

    union { unsigned words[3]; float values[3]; } direction;
    direction.words[0] = gps.routeDirectionWords[0];
    direction.words[1] = gps.routeDirectionWords[1];
    direction.words[2] = gps.routeDirectionWords[2];
    Named<Normalize>(&math::NormaliseIntoGated)(direction.values, direction.values);
    volatile float requested;
    // Preserve direction FLD then heading FMUL, z then y then x. Reversing
    // operands or preloading heading changes the native NaN/trap boundary.
    asm volatile("flds %[z]\n\tfmuls %[hz]\n\t"
                 "flds %[y]\n\tfmuls %[hy]\n\tfaddp %%st,%%st(1)\n\t"
                 "flds %[x]\n\tfmuls %[hx]\n\tfaddp %%st,%%st(1)\n\t"
                 "fmuls %[scale]\n\tfstps %[requested]"
        : [requested] "=m"(requested)
        : [z] "m"(direction.values[2]), [hz] "m"(heading[2]),
          [y] "m"(direction.values[1]), [hy] "m"(heading[1]),
          [x] "m"(direction.values[0]), [hx] "m"(heading[0]),
          [scale] "m"(*reinterpret_cast<const float*>(NFS_AT(rdata_00890604)))
        : "st", "st(1)", "memory");
    const long double clamped = CodeAt<Clamp>(0x00401d70u)(requested, 20.0f, 80.0f);
    volatile float bounded = clamped;
    unsigned short speedStatus;
    long double step;
    // Native captures status after the borrowed S4 load and multiplication.
    // One boundary keeps that order and exchanges the consumed Clamp ST(0)
    // for the wide step without an intermediate DWORD store.
    asm volatile("fcomps %[speed]\n\tflds %[elapsed]\n\t"
                 "fmuls %[scale]\n\tfnstsw %[status]"
        : "=t"(step), [status] "=a"(speedStatus)
        : "0"(clamped), [speed] "m"(gps.speedWord),
          [elapsed] "m"(*context.elapsedWord),
          [scale] "m"(*reinterpret_cast<const float*>(NFS_AT(earlySharedFloatTen)))
        : "memory");
    const long double speed = ReadFloat(gps.speedWord);
    long double moved;
    if ((speedStatus & 0x4100u) == 0u) {
        volatile float next = step + speed;
        moved = CodeAt<Pick>(0x00401da0u)(next, bounded);
    } else {
        volatile float next = speed - step;
        moved = CodeAt<Pick>(0x00401dc0u)(next, bounded);
    }
    StoreFloat(gps.speedWord, moved);
    CodeAt<Advance>(0x0077bba0u)(navigator, gps.speedWord, direction.values, 0);
    gps.positionWords[0] = gps.routePositionWords[0];
    gps.positionWords[1] = gps.routePositionWords[1];
    gps.positionWords[2] = gps.routePositionWords[2];
    gps.directionWords[0] = gps.routeDirectionWords[0];
    gps.directionWords[1] = gps.routeDirectionWords[1];
    gps.directionWords[2] = gps.routeDirectionWords[2];
    auto* const currentDirection = reinterpret_cast<float*>(
        const_cast<unsigned*>(gps.directionWords));
    Named<Normalize>(&math::NormaliseIntoGated)(currentDirection, currentDirection);

    const void* const playerPosition = Slot<Query>(player, 0xcu)(player);
    const long double toGoal = CodeAt<Distance>(0x004100a0u)(
        const_cast<unsigned*>(gps.targetWords), playerPosition);
    const unsigned short goalStatus = Compare(toGoal,
        *reinterpret_cast<const float*>(NFS_AT(rdata_00890614)));
    if ((goalStatus & 0x0500u) == 0x0100u) {
        PostEvent(context, &::nfs::message::EventRecordStorage::InitializeHeader<
            ::nfs::message::QueuedEventHeader::GPSFinished>, 1);
        gps.guidanceState = 0u;
        return;
    }
    const unsigned short rangeStatus = Compare(ReadFloat(gps.rangeWord),
        math::nearZeroThreshold);
    if ((rangeStatus & 0x4100u) != 0u || gps.guidanceState != 1u) {
        gps.progressWord = 0u;
        return;
    }
    const void* const freshPlayerPosition = Slot<Query>(player, 0xcu)(player);
    const long double away = CodeAt<Distance>(0x004100a0u)(
        const_cast<unsigned*>(gps.positionWords), freshPlayerPosition);
    const unsigned short awayStatus = Compare(away, FloatWord(gps.rangeWord));
    if ((awayStatus & 0x4100u) == 0u) {
        PostEvent(context, &::nfs::message::EventRecordStorage::InitializeHeader<
            ::nfs::message::QueuedEventHeader::GPSLost>, 2);
        gps.guidanceState = 0u;
        return;
    }
    StoreFloat(gps.progressWord, away / ReadFloat(gps.rangeWord));
}
}  // namespace

void Gps::UpdateIncoming(volatile unsigned* elapsedWord) {
    UpdateContext context{this, elapsedWord, -1};
    platform::RunWithRuntimeCleanup(UpdateRoute, ReleaseEventCredit, &context);
}
void Gps::Update(unsigned elapsedWord) {
    volatile unsigned outgoing = elapsedWord;
    UpdateIncoming(&outgoing);
}
unsigned char Gps::OnTaskIncoming(const volatile unsigned* arguments) {
    const unsigned key = arguments[0];
    if (taskKeyWord != key) return 0u;
    // The task owns a separate outgoing S4. Update can replace that word with
    // an event pointer without changing the task callback's incoming S8.
    const unsigned elapsed = arguments[1];
    Update(elapsed);
    return 1u;
}
}  // namespace nfs::ai
