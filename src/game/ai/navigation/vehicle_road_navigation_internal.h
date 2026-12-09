#pragma once
#include "game/ai/navigation/vehicle_road_navigation.h"
#include "game/ai/vehicles/aivehicle.h"
#include "game/world/roads/wroadnav.h"
#include "game/ai/navigation/road_walker.h"
#include "game/math/legacy/rawmath.h"
#include "game/sim/clock.h"
#include "core/field.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"
namespace nfs::stl { void* NFS_THISCALL SortedFindValue8(void*, unsigned); }
namespace nfs::math { long double UMath_Normalize(float*); long double LengthOf_410180(const float*); }
namespace nfs::sweep06 { long double Distance_4100a0(const float*, const float*); }
namespace nfs::ai { void NFS_THISCALL InitNav_408b00(void*, void*); }
namespace nfs::ai::road_refresh {
using Word = unsigned __attribute__((may_alias));
template<class T> volatile T& Cell(void* base,unsigned offset) { return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base)+offset); }
template<class T> volatile T& Global(unsigned address) { return *reinterpret_cast<volatile T*>(address); }
inline unsigned Bits(const volatile float& value) { return *reinterpret_cast<const volatile Word*>(&value); }
inline unsigned RoundWord(long double value) { volatile float rounded = value; return Bits(rounded); }
using Point = const float* NFS_THISCALL(void*);
using Get = void* NFS_THISCALL(void*);
using Out = void NFS_THISCALL(void*,float*);
using Flag = unsigned char NFS_THISCALL(void*);
struct RoadBodyTable { unsigned unknown00; Point* position; unsigned unknown08[0x90 / 4]; Point* heading; };
struct RoadHolderTable { unsigned unknown00; Get* motion; };
struct RoadMotionTable { unsigned unknown00[0x68 / 4]; Out* velocity; };
struct RoadDriverTable { unsigned unknown00[0x24 / 4]; Flag* acceptsRoad; };
static_assert(offsetof(RoadBodyTable, heading) == 0x98);
static_assert(offsetof(RoadMotionTable, velocity) == 0x68);
static_assert(offsetof(RoadDriverTable, acceptsRoad) == 0x24);
template<class Table> const volatile Table& TableOf(void* object) { return *reinterpret_cast<const volatile Table*>(Cell<unsigned>(object,0)); }
inline long double CurrentTime() {
    using ClockReply = long double();
    return Named<ClockReply>(reinterpret_cast<ClockReply*>(&sim::SimulationClock::ElapsedSeconds))();
}
// Native computes the wide delta even when the subsequent near gate is false.
inline long double TimeSince(const volatile float& stamp) {
    long double elapsed = CurrentTime();
    asm volatile("fsubs %[stamp]"
        : "+t"(elapsed) : [stamp] "m"(stamp) : "memory");
    return elapsed;
}
inline world::WRoadNav& Navigator(AIVehicle& vehicle,unsigned offset) { return *reinterpret_cast<world::WRoadNav*>(reinterpret_cast<unsigned char*>(&vehicle)+offset); }
inline void Seat(const void* spot,world::WRoadNav& nav) { InitNav_408b00(const_cast<void*>(spot),&nav); }
inline bool Less(long double value,const volatile float& limit) {
    unsigned short status;
    asm volatile("fcomps %[limit]\n\tfnstsw %%ax" : "=a"(status) : "t"(value),[limit]"m"(limit) : "st","memory");
    return (status & 0x4500u)==0x0100u;
}
inline bool Greater(long double value,const volatile float& limit) {
    unsigned short status;
    asm volatile("fcomps %[limit]\n\tfnstsw %%ax" : "=a"(status) : "t"(value),[limit]"m"(limit) : "st","memory");
    return (status & 0x4100u)==0;
}
} // namespace nfs::ai::road_refresh
