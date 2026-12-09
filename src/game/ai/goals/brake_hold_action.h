#pragma once
#include "game/ai/actions/action.h"

namespace nfs::ai {
namespace brake_hold {
using Setter = unsigned NFS_THISCALL(void*, unsigned);
struct InputTable {
    unsigned unk_00[5];
    Setter* steering;
    Setter* throttle;
    Setter* brake;
    Setter* zero20;
    Setter* full24;
    unsigned unk_28;
    Setter* zero2c;
};
struct __attribute__((may_alias)) Input {
    const InputTable* volatile table;
};
using Active = unsigned NFS_THISCALL(void*);
struct PursuitTable {
    unsigned unk_00[23];
    Active* active;
};
struct __attribute__((may_alias)) PursuitState {
    const PursuitTable* volatile table;
};
struct Tail {
    Input* input;
    const InputTable* table;
};
static_assert(offsetof(InputTable, steering)==0x14);
static_assert(offsetof(InputTable, full24)==0x24);
static_assert(offsetof(InputTable, zero2c)==0x2c);
static_assert(offsetof(PursuitTable, active)==0x5c);
static_assert(sizeof(Tail)==8);
}

// Semantic name for native owner89141C; the retail class name is unproven.
struct __attribute__((may_alias)) BrakeHoldAction {
    AIAction base;
    brake_hold::Input* volatile input;
    brake_hold::PursuitState* volatile pursuit;

    static BrakeHoldAction* Construct(void* storage, void* const* record, unsigned priority);
    static void* Create(const volatile unsigned& actualOwner);
    void* Destroy();
    void* Delete(const volatile unsigned& actualFlags);
    unsigned Rebind(const volatile unsigned* kind);
    unsigned IsFinished();
    unsigned Update(brake_hold::Tail& tail);

private:
    struct Construction;
    static void ConstructBody(void* payload);
    static void UnwindConstruction(void* payload);
    void BindComponents(Construction& state);
    unsigned ApplyBrakeHold();
    void CaptureTail(brake_hold::Tail& tail);
};
static_assert(sizeof(BrakeHoldAction)==0x50);
static_assert(offsetof(BrakeHoldAction, input)==0x48);
static_assert(offsetof(BrakeHoldAction, pursuit)==0x4c);

void* NFS_THISCALL ConstructBrakeHold_421810(void*, void* const*, unsigned);
}
