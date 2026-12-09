#pragma once
#include "game/ai/racing/race_potential_computation.h"
#if defined(__i386__)
#include "game/sim/object_index_storage.h"
#pragma once

#include "game/race/status/race_publication.h"
#include "game/ai/racing/aiactionrace.h"
#include "core/original.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai::race_potentials {

template<class T> volatile T& Live(T& cell) { return reinterpret_cast<volatile T&>(cell); }
template<class T> volatile T& Global(unsigned address) { return *reinterpret_cast<volatile T*>(address); }
inline const volatile float& Scalar(unsigned address) { return Global<float>(address); }
using Query = void* NFS_THISCALL(void*);
using Sample = long double NFS_THISCALL(void*, unsigned);
using Value = long double NFS_THISCALL(void*);
using State = int NFS_THISCALL(void*);
using Test = unsigned char NFS_THISCALL(void*);
using Pair = void NFS_THISCALL(void*, float*);

struct __attribute__((may_alias)) DriverTable {
    void* unk_00[30]; Sample* sample;
    void* unk_7c[6]; Query* collection;
    void* unk_98[2]; Query* mode;
};
struct __attribute__((may_alias)) StateTable { void* unk_00[14]; State* state; };
struct __attribute__((may_alias)) BodyTable { void* unk_00[13]; Pair* acceleration; };
struct __attribute__((may_alias)) ModeTable { void* unk_00[73]; Test* enhanced; };
struct __attribute__((may_alias)) EngineTable { void* unk_00[7]; Value* capacity; };
struct __attribute__((may_alias)) HolderTable { void* unk_00; Value* value; };
struct __attribute__((may_alias)) RacerTable { void* unk_00[20]; Query* attributes; };
struct __attribute__((may_alias)) SpeedTable { void* unk_00[29]; Value* maximum; };
template<class Table> struct __attribute__((may_alias)) Interface { Table* volatile table; };
using Driver = Interface<DriverTable>;
using VehicleState = Interface<StateTable>;
using Body = Interface<BodyTable>;
using Mode = Interface<ModeTable>;
using Engine = Interface<EngineTable>;
using Holder = Interface<HolderTable>;
using Racer = Interface<RacerTable>;
using Speed = Interface<SpeedTable>;
struct __attribute__((may_alias)) Vehicle { unsigned unk_00; void* volatile interfaces; };
struct __attribute__((may_alias)) Attributes { unsigned unk_00; void* volatile instance; };
struct __attribute__((may_alias)) AttributeInstance { unsigned unk_00; unsigned collection; };
struct __attribute__((may_alias)) RaceState {
    unsigned char unk_0000[0x1964]; int kind;
    void* volatile parameters;
    unsigned char unk_196c[0x1e]; unsigned char enhanced;
};
static_assert(offsetof(DriverTable, collection) == 0x94);
static_assert(offsetof(DriverTable, mode) == 0xa0);
static_assert(offsetof(RaceState, enhanced) == 0x198a);
static_assert(offsetof(SpeedTable, maximum) == 0x74);

inline Driver* Driving(AIActionRace& action) { return static_cast<Driver*>(Live(action.field_40)); }
inline RaceState* CurrentRace() { return Global<RaceState*>(::nfs::race::PublishedRaceStatus::Address()); }
inline void** Players() { return Global<void**>(::nfs::sim::ObjectIndexStorage::Address() + 0x64); }
inline void** PlayersEnd(void** begin) {
    return begin + Global<unsigned>(::nfs::sim::ObjectIndexStorage::Address() + 0x6c);
}
inline float Rounded(long double value) {
    float answer;
    asm volatile("fstps %0" : "=m"(answer) : "t"(value) : "st", "memory");
    return answer;
}
inline unsigned short Compare(long double left, long double right) {
    unsigned short status;
    asm volatile("fcompp\n\tfnstsw %%ax" : "=a"(status)
                 : "t"(left), "u"(right) : "st", "st(1)");
    return status;
}
inline bool Above(long double a, long double b) { return (Compare(a, b) & 0x4100u) == 0; }
inline bool Below(long double a, long double b) { return (Compare(a, b) & 0x0500u) == 0x0100u; }
inline float Blend(const float& own, const float& minimum, const volatile float& ramp) {
    float answer;
    asm volatile("flds %[own]\n\tfsubs %[minimum]\n\tfmuls %[ramp]\n\t"
                 "fadds %[minimum]\n\tfstps %[answer]"
                 : [answer] "=m"(answer)
                 : [own] "m"(own), [minimum] "m"(minimum), [ramp] "m"(ramp)
                 : "st", "memory");
    return answer;
}
inline unsigned Raw(const volatile float& value) {
    unsigned word;
    asm volatile("movl %1,%0" : "=r"(word) : "m"(value) : "memory");
    return word;
}
inline unsigned char LowByte(const volatile RacePotentialWord& word) {
    return *reinterpret_cast<const volatile unsigned char*>(&word);
}
}  // namespace nfs::ai::race_potentials

#endif
