#pragma once
#include "game/ai/actions/action.h"

namespace nfs::ai {
namespace neutral_controls {
using Setter = unsigned NFS_THISCALL(void*, unsigned);
struct InputTable {
    unsigned unknown00[5];
    Setter* steering;
    Setter* throttle;
    Setter* brake;
    Setter* zero20;
    Setter* zero24;
    unsigned unknown28;
    Setter* zero2c;
};
struct __attribute__((may_alias)) Input {
    const InputTable* volatile table;
};
struct PursuitState;
struct Tail {
    Input* input;
    const InputTable* table;
};
static_assert(offsetof(InputTable, steering)==0x14);
static_assert(offsetof(InputTable, zero20)==0x20);
static_assert(offsetof(InputTable, zero24)==0x24);
static_assert(offsetof(InputTable, zero2c)==0x2c);
static_assert(sizeof(Tail)==8);
}

// Semantic name for native owner8914F8; the retail class name is unproven.
struct __attribute__((may_alias)) NeutralControlsAction {
    AIAction base;
    neutral_controls::PursuitState* volatile pursuit;
    neutral_controls::Input* volatile input;

    static NeutralControlsAction* Construct(void* storage, void* const* record, unsigned priority);
    static void* Create(const volatile unsigned& actualOwner);
    void* Destroy();
    void* Delete(const volatile unsigned& actualFlags);
    unsigned CanBeAttempted();
    unsigned Rebind(const volatile unsigned* kind);
    unsigned Update(neutral_controls::Tail& tail);

private:
    struct Construction;
    static void ConstructBody(void* payload);
    static void UnwindConstruction(void* payload);
    void BindComponents(Construction& state);
    unsigned ApplyNeutralControls();
    void CaptureTail(neutral_controls::Tail& tail);
};
static_assert(sizeof(NeutralControlsAction)==0x50);
static_assert(offsetof(NeutralControlsAction, pursuit)==0x48);
static_assert(offsetof(NeutralControlsAction, input)==0x4c);

void* NFS_THISCALL ConstructNeutralControls_421ec0(void*, void* const*, unsigned);
}
