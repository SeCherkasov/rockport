#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "core/original_data/shared/registered_physics_dispatch.h"
#include "core/hook.h"
#include "game/car/physics/simple_body_contact_table.h"
#include "game/containers/linked_list.h"
#include "game/runtime/exit_registry.h"
#include "game/car/physics/body_interfaces.h"
#include "game/attrib/legacy/behavior.h"
#include "game/sim/object.h"
#include "game/car/physics/simplerigidbody.h"

#include "core/original.h"
#include "game/car/physics/body_registry.h"
#include "game/memory/pools/fast_memory.h"
#include "platform/runtime_cleanup.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {
__attribute__((naked, noipa)) unsigned char NFS_THISCALL SimpleBodyDefaultSlot11(const SimpleRigidBody*) {
    asm volatile("xorb %%al, %%al\n\tret" ::: "eax", "cc");
}

void* NFS_THISCALL HoldArenaSlot_6a64b0(void*);
}
namespace nfs::sim {
}

namespace nfs::car {
namespace {
containers::RingLinks* SimpleRigidBodiesRing() {
    return &PhysicsBodyRings::Simple();
}
void ReleaseSimpleRigidBodies() { SimpleRigidBodiesRing()->ClearDeleting(0x58u); }
int InitializeSimpleRigidBodies() {
    containers::RingLinks::InitializeSentinel(SimpleRigidBodiesRing());
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseSimpleRigidBodies);
}

using Word = unsigned __attribute__((may_alias));
using Byte = unsigned char;
using Cleanup = void NFS_THISCALL(void*);
using Adopt = void NFS_THISCALL(void*, void*);
using BaseInitialize = void NFS_THISCALL(void*, void*, void*);
using Remove = void NFS_THISCALL(void*, void*);
using Publish = void(void*, void*);

template<class T> volatile T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(base) + offset);
}

struct __attribute__((may_alias)) Record {
    Byte unk_00[0x10];
    volatile Word firstVector[3];
    Byte unk_1c;
    volatile Byte slot;
    volatile unsigned short flags;
    volatile Word secondVector[3];
    volatile Word unk_2c;
    volatile Word thirdVector[3];
    volatile Word unk_3c;
};
static_assert(offsetof(Record, slot) == 0x1d);
static_assert(offsetof(Record, flags) == 0x1e);
static_assert(sizeof(Record) == 0x40);

Record* CurrentRecord(SimpleRigidBody* body) {
    void* const holder = body->arenaHolder;
    return *static_cast<Record* volatile*>(holder);
}
void ReleaseStateSlot(SimpleRigidBody* body) {
    void* const holder = body->arenaHolder;
    *static_cast<Record* volatile*>(holder) = nullptr;
}
void CopyVector(volatile Word* output, const unsigned* input) {
    output[0] = reinterpret_cast<const volatile Word*>(input)[0];
    output[1] = reinterpret_cast<const volatile Word*>(input)[1];
    output[2] = reinterpret_cast<const volatile Word*>(input)[2];
}
void ClearParallel(unsigned index) {
    auto* const words = reinterpret_cast<volatile Word*>(SimpleBodyContactTable::Row(index)->words);
    words[0] = 0;
    words[1] = 0;
    words[2] = 0;
    words[3] = 0;
    words[4] = 0;
    words[5] = 0;
}
void* Offset(void* body, unsigned offset) {
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(body) + offset);
}
}  // namespace

struct SimpleRigidBody::Lifetime {
    SimpleRigidBody* body;
    void* source;
    const void* const* configurationCell;
    volatile int stage;
    bool constructing;
};

void SimpleRigidBody::ReleaseCredit(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    const int credit = state.stage;
    state.stage = credit - 1;
    // Bind each literal before selecting the callback; runtime integers are not mapped.
    Cleanup* callback;
    void* subject;
    if (state.constructing && credit == 3) {
        ReleaseStateSlot(state.body);
        return;
    } else if (state.constructing && credit == 2) {
        callback = &PhysicsBodyInterfaces::ReleaseSimple;
        subject = Offset(state.body, 0x50);
    } else if (credit == 1) {
        callback = &PhysicsBodyInterfaces::ReleaseRigid;
        // Only the destruction funclet has the nullable subobject adjustment.
        subject = !state.constructing && state.body == nullptr
                      ? nullptr : Offset(state.body, 0x48);
    } else {
        attrib::Behavior::ReleaseBaseEntry(state.body);
        return;
    }
    callback(subject);
}

void SimpleRigidBody::ReleaseRemaining(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    if (state.stage >= 0)
        platform::RunWithRuntimeCleanup(ReleaseCredit, ReleaseRemaining, payload);
}

void SimpleRigidBody::Construct(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const body = state.body;
    void* const source = state.source;
    attrib::Behavior::ConstructEntry(body, source, 0);

    void* const first = At<void*>(source, 4);
    state.stage = 0;
    PhysicsBodyInterfaces::ConstructRigid(Offset(body, 0x48),
                              first == nullptr ? nullptr : Offset(first, 0x10));
    void* const second = At<void*>(source, 4);
    state.stage = 1;
    PhysicsBodyInterfaces::ConstructSimple(Offset(body, 0x50),
                              second == nullptr ? nullptr : Offset(second, 0x10));
    body->secondInterfaceTable = NFS_AT(rdata_008AC448, 0x1e4);
    body->table = NFS_AT(rdata_008AC448, 0x1b4);
    body->secondaryTable = NFS_AT(rdata_008AC448, 0x1ac);
    body->firstInterfaceTable = NFS_AT(rdata_008AC448, 0x100);
    Named<decltype(HoldArenaSlot_6a64b0)>(&HoldArenaSlot_6a64b0)(
        Offset(body, 0x60));

    volatile auto& ring = PhysicsBodyRings::Simple();
    void* const previous = ring.previous;
    void* const link = Offset(body, 0x58);
    At<void*>(previous, 0) = link;
    ring.previous = link;
    body->previous = previous;
    body->next = &PhysicsBodyRings::Simple();
    state.stage = 3;

    const unsigned index = static_cast<unsigned>(PhysicsBodyRegistry::Simple().FirstFreeIndex());
    CurrentRecord(body)->slot = static_cast<Byte>(index);
    Record* record = CurrentRecord(body);
    const auto* const configuration = static_cast<const SimpleBodyConfiguration*>(
        *static_cast<const void* const volatile*>(state.configurationCell));
    CopyVector(record->firstVector, At<const unsigned*>(configuration, 0x10));
    record = CurrentRecord(body);
    CopyVector(record->secondVector, At<const unsigned*>(configuration, 0x14));
    record = CurrentRecord(body);
    CopyVector(record->thirdVector, At<const unsigned*>(configuration, 0x18));
    record = CurrentRecord(body);
    record->unk_2c = At<Word>(configuration, 0x20);
    record = CurrentRecord(body);
    record->unk_3c = At<Word>(configuration, 0x24);
    CurrentRecord(body)->flags = 0;
    ClearParallel(CurrentRecord(body)->slot);
    const unsigned slot = CurrentRecord(body)->slot;
    volatile Word& count = *reinterpret_cast<volatile Word*>(NFS_AT(bss_009377D0));
    const unsigned oldCount = count;
    PhysicsBodyRegistry::Simple().Store(slot, body);
    count = oldCount + 1u;
    record = CurrentRecord(body);
    CodeAt<Publish>(0x005d06a0u)(At<void*>(configuration, 0x1c), record);
    state.stage = -1;
}

SimpleRigidBody* SimpleRigidBody::InitializeArguments(
    void* const& source, const void* const& configuration) {
    void* const capturedSource = static_cast<void* const volatile&>(source);
    Lifetime state{this, capturedSource, &configuration, -1, true};
    platform::RunWithRuntimeCleanup(Construct, ReleaseRemaining, &state);
    return this;
}

SimpleRigidBody* SimpleRigidBody::Initialize(
    void* source, const SimpleBodyConfiguration* configuration) {
    const void* cell = configuration;
    return InitializeArguments(source, cell);
}

void SimpleRigidBody::Destruct(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const body = state.body;
    body->table = NFS_AT(rdata_008AC448, 0x1b4);
    body->secondaryTable = NFS_AT(rdata_008AC448, 0x1ac);
    body->firstInterfaceTable = NFS_AT(rdata_008AC448, 0x100);
    body->secondInterfaceTable = NFS_AT(rdata_008AC448, 0x1e4);
    void* const next = body->next;
    void* const previous = body->previous;
    At<void*>(previous, 0) = next;
    At<void*>(next, 4) = previous;
    ClearParallel(CurrentRecord(body)->slot);
    PhysicsBodyRegistry::Simple().Store(CurrentRecord(body)->slot, nullptr);
    volatile Word& count = *reinterpret_cast<volatile Word*>(NFS_AT(bss_009377D0));
    count = count - 1u;
    ReleaseStateSlot(body);

    state.stage = 1;
    body->secondInterfaceTable = NFS_AT(simpleBodySecondaryDispatch);
    PhysicsBodyInterfaces::UnregisterSimple(Offset(body, 0x58));
    void* const secondOwner = body->secondInterfaceOwner;
    body->secondInterfaceTable = NFS_AT(sharedUnitAndBaseInterface, 4);
    CodeAt<Remove>(0x005d5a50u)(secondOwner, Offset(body, 0x50));
    state.stage = 0;
    body->firstInterfaceTable = NFS_AT(registeredRigidBodyInterfaceTables);
    PhysicsBodyInterfaces::UnregisterRigid(Offset(body, 0x50));
    body->firstInterfaceTable = NFS_AT(sharedUnitAndBaseInterface, 4);
    void* const firstOwner = body->firstInterfaceOwner;
    CodeAt<Remove>(0x005d5a50u)(firstOwner, Offset(body, 0x48));
    state.stage = -1;
    body->table = NFS_AT(sharedBaseDispatchTables, ::nfs::copy::kBehaviorPrimaryTableOffset);
    body->secondaryTable = NFS_AT(sharedBaseDispatchTables, ::nfs::copy::kBehaviorSecondaryTableOffset);
    reinterpret_cast<::nfs::sim::SimObject*>(body)->Destroy();
}

void SimpleRigidBody::Destroy() {
    Lifetime state{this, nullptr, nullptr, -1, false};
    platform::RunWithRuntimeCleanup(Destruct, ReleaseRemaining, &state);
}

SimpleRigidBody* SimpleRigidBody::Delete(const unsigned& flags) {
    Destroy();
    const auto& low = *reinterpret_cast<const volatile Byte*>(&flags);
    if ((low & 1u) != 0 && this != nullptr)
        memory::FastMem::Global().Free(this, sizeof(SimpleRigidBody), nullptr);
    return this;
}
}  // namespace nfs::car

NFS_BIND_CODE(0x006b6210, nfs::car::SimpleBodyDefaultSlot11);
NFS_DIAGNOSTIC_CODE(0x006b6210, nfs::car::SimpleBodyDefaultSlot11);

NFS_BIND_CODE(0x00887f00, nfs::car::InitializeSimpleRigidBodies);
NFS_DIAGNOSTIC_CODE(0x00887f00, nfs::car::InitializeSimpleRigidBodies);
