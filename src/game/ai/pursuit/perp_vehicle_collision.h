#pragma once

#include "game/ai/pursuit/aiperpvehicle.h"

namespace nfs::ai::perp_collision {
struct Party;
struct Peer;
struct Car;
struct Suspect;
using Query = void* NFS_THISCALL(void*);
using Test = unsigned char NFS_THISCALL(void*);
using Kind = int NFS_THISCALL(void*);
using Time = long double NFS_THISCALL(void*);
using SetWord = void NFS_THISCALL(void*, unsigned);
using Pass = void NFS_THISCALL(void*, void*);
using Plain = void NFS_THISCALL(void*);
// The second word is transported as bits, including the raw zero notice.
using Notice = unsigned NFS_THISCALL(Party*, unsigned, unsigned);
struct __attribute__((may_alias)) PartyTable {
    void* unk_00; Kind* kind;
    void* unk_08[15]; Query* collection;
    void* unk_48[14]; Query* driver; Notice* notice;
};
struct __attribute__((may_alias)) Party {
    PartyTable* volatile table;
    void* volatile interfaces;
    unsigned owner;
};
struct __attribute__((may_alias)) PeerTable {
    void* unk_00[13]; Kind* owner;
    void* unk_38[21]; Time* lastCollision;
};
struct __attribute__((may_alias)) Peer {
    PeerTable* volatile table;
    unsigned identity;
};
struct __attribute__((may_alias)) VehicleTable {
    void* unk_00[2]; Query* state;
    void* unk_0c[37]; Query* car;
};
struct __attribute__((may_alias)) CarTable {
    void* unk_00[10]; Test* enabled;
    void* unk_2c[24]; Test* reporting;
    void* unk_90[24]; Pass* hitPerp;
    void* unk_f4; Plain* insuranceClaim;
    void* unk_fc[11]; Time* speed;
};
struct __attribute__((may_alias)) Car { CarTable* volatile table; };
struct __attribute__((may_alias)) DriverTable { void* unk_00[21]; Test* player; };
struct __attribute__((may_alias)) BrainTable { void* unk_00[8]; Query* pursuit; };
struct __attribute__((may_alias)) PursuitTable { void* unk_00[19]; SetWord* reset; };
struct __attribute__((may_alias)) SirenTable { void* unk_00[12]; SetWord* reset; };
struct __attribute__((may_alias)) CopTable {
    void* unk_00[5]; Test* engaged;
    void* unk_18[20]; SetWord* collided; Test* collisionKnown;
};
struct __attribute__((may_alias)) PerpTable { void* unk_00[31]; Test* immune; };
struct __attribute__((may_alias)) SuspectTable { void* unk_00[25]; Query* target; };
struct __attribute__((may_alias)) StateTable { void* unk_00[22]; Kind* kind; };
struct __attribute__((may_alias)) GateTable { void* unk_00[9]; Test* permits; };
struct __attribute__((may_alias)) HeatTable { void* unk_00[6]; SetWord* add; };
struct __attribute__((may_alias)) TargetState {
    unsigned char unk_00[0x2c]; unsigned char done;
};
struct __attribute__((may_alias)) ClaimInfo {
    unsigned char unk_00[0x118]; unsigned claims;
};
struct __attribute__((may_alias)) Record {
    unsigned unk_00[4];
    float normal[3];
    unsigned char flags;
    unsigned char unk_1d[3];
    float impulse[3];
    unsigned char unk_2c[0x10];
    unsigned firstOwner;
    unsigned char unk_40[0xc];
    unsigned secondOwner;
    float firstMotion[3];
    unsigned unk_5c;
    float secondMotion[3];
};
template<class Table> Table& Callbacks(void* receiver) {
    return **reinterpret_cast<Table* volatile*>(receiver);
}
// Keep volatile loads explicit without inventing a second object layout.
template<class T> volatile T& Current(T& value) { return value; }
inline const float& Scalar(unsigned address) { return *reinterpret_cast<const float*>(address); }
inline unsigned Raw(const volatile float& value) {
    unsigned word;
    asm volatile("movl %1,%0" : "=r"(word) : "m"(value) : "memory");
    return word;
}
inline float Rounded(long double value) {
    float result;
    asm volatile("fstps %0" : "=m"(result) : "t"(value) : "st", "memory");
    return result;
}
static_assert(offsetof(PartyTable, collection) == 0x44);
static_assert(offsetof(PartyTable, driver) == 0x80);
static_assert(offsetof(PartyTable, notice) == 0x84);
static_assert(offsetof(PeerTable, owner) == 0x34);
static_assert(offsetof(PeerTable, lastCollision) == 0x8c);
static_assert(offsetof(VehicleTable, car) == 0xa0);
static_assert(offsetof(CarTable, reporting) == 0x8c);
static_assert(offsetof(CarTable, hitPerp) == 0xf0);
static_assert(offsetof(CarTable, insuranceClaim) == 0xf8);
static_assert(offsetof(CarTable, speed) == 0x128);
static_assert(offsetof(CopTable, collided) == 0x68);
static_assert(offsetof(CopTable, collisionKnown) == 0x6c);
static_assert(offsetof(Record, flags) == 0x1c);
static_assert(offsetof(Record, impulse) == 0x20);
static_assert(offsetof(Record, firstOwner) == 0x3c);
static_assert(offsetof(Record, secondOwner) == 0x4c);
static_assert(offsetof(Record, firstMotion) == 0x50);
static_assert(offsetof(Record, secondMotion) == 0x60);
}  // namespace nfs::ai::perp_collision

namespace nfs::ai {
// These are the actual incoming words of Native4299B0. The first becomes the
// far byte and then a Fetch output; the second becomes the raw notice time.
struct PerpCollisionArguments {
    union { perp_collision::Record* record; void* claim; unsigned firstWord; } first;
    union { perp_collision::Peer* peer; unsigned timeWord; } other;
    perp_collision::Party* party;
};
static_assert(sizeof(PerpCollisionArguments) == 12);
}  // namespace nfs::ai
