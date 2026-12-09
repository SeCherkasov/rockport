#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/car/parts/draw_vehicle_interface_tables.h"
#include "game/car/physics/body_interfaces.h"
#include "game/math/transforms/identity_transform.h"
#include "game/math/vectors/vector_constants.h"
#include "game/containers/linked_list.h"
#include "game/runtime/exit_registry.h"
#include "core/hook.h"
#include "game/attrib/legacy/behavior.h"
#include "game/car/physics/rigidbody.h"

#include "core/fill.h"
#include "game/car/physics/body_registry.h"
#include "game/car/physics/rigidbody_geometry.h"
#include "game/car/physics/rigidbody_state_slots.h"
#include "game/math/legacy/rawmath.h"
#include "platform/runtime_cleanup.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {

namespace {
containers::RingLinks* RigidBodiesRing() {
    return &PhysicsBodyRings::Rigid();
}
void ReleaseRigidBodies() { RigidBodiesRing()->ClearDeleting(0x70u); }
int InitializeRigidBodies() {
    containers::RingLinks::InitializeSentinel(RigidBodiesRing());
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseRigidBodies);
}

using Word = unsigned __attribute__((may_alias));
using Half = unsigned short __attribute__((may_alias));
using Float = float __attribute__((may_alias));
using BaseInitialize = void NFS_THISCALL(void*, void*, int);
using InitializeInterface = void NFS_THISCALL(void*, void*);
using InsertInterface = void* NFS_THISCALL(void*, unsigned, void*);
using FindAttributes = void* NFS_THISCALL(void*, void*, int);
using AdoptAttributes = void NFS_THISCALL(void*, void*);
using Kind = int NFS_THISCALL(void*);
using Shape = void* NFS_THISCALL(void*);
using CreateCollider = void*(void*, int, int, unsigned);

struct __attribute__((may_alias)) OwnerTable {
    unsigned unknown_00;
    Kind* kind;
    unsigned char unknown_08[0x68];
    Shape* shape;
};
struct __attribute__((may_alias)) MaterialState {
    unsigned char unknown_00[0x10];
    float firstAxis[3];
    unsigned char unknown_1c[0x44];
    float secondAxis[3];
    unsigned char unknown_6c[0x24];
    unsigned inertiaWords[3];
};
static_assert(offsetof(OwnerTable, shape) == 0x70);
static_assert(offsetof(MaterialState, inertiaWords) == 0x90);

void* InterfaceList(void* owner) {
    return owner == nullptr ? nullptr
        : reinterpret_cast<void*>(reinterpret_cast<unsigned>(owner) + 0x10u);
}
RigidBodyState* Record(volatile RigidBody* body) {
    return *static_cast<RigidBodyState* volatile*>(body->state);
}
void CopyVector(volatile unsigned* destination, const volatile unsigned* source) {
    const auto* const words = reinterpret_cast<const volatile Word*>(source);
    destination[0] = words[0];
    destination[1] = words[1];
    destination[2] = words[2];
}
void ClearVector(volatile unsigned* destination) {
    destination[0] = ::nfs::math::vectorConstants.ReadZeroVectorBits(0);
    destination[1] = ::nfs::math::vectorConstants.ReadZeroVectorBits(1);
    destination[2] = ::nfs::math::vectorConstants.ReadZeroVectorBits(2);
}
void Empty(volatile RigidBodyList* head) {
    void* const address = const_cast<RigidBodyList*>(head);
    head->next = address;
    head->previous = address;
    head->count = 0;
    head->unknown_0c = 0;
}
long double SquaredLength(const volatile float* vector) {
    const long double z = vector[2];
    const long double y = vector[1];
    const long double x = vector[0];
    return (x * x + y * y) + z * z;
}
float Extent(const volatile float* component) {
    const float value = *component;
    const float minimum = *reinterpret_cast<const volatile float*>(NFS_AT(earlySharedFloat0p001));
    return minimum > value
        ? *reinterpret_cast<const volatile float*>(NFS_AT(earlySharedFloat0p001)) : value;
}
const OwnerTable* Table(void* owner) {
    return *static_cast<const OwnerTable* const volatile*>(owner);
}
}  // namespace

void RigidBody::Construct(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    auto* const body = lifetime.body;
    auto* const fields = static_cast<volatile RigidBody*>(body);
    auto* const parameters = static_cast<const volatile RigidBodyParameters*>(lifetime.parameters);
    attrib::Behavior::ConstructEntry(body, lifetime.parameters, 0);

    void* listOwner = parameters->interfaceOwner;
    lifetime.stage = 0;
    PhysicsBodyInterfaces::ConstructRigid(&body->motionTable, InterfaceList(listOwner));
    listOwner = parameters->interfaceOwner;
    lifetime.stage = 1;
    CodeAt<InitializeInterface>(0x006b5650u)(&body->collisionTable, InterfaceList(listOwner));
    listOwner = parameters->interfaceOwner;
    lifetime.stage = 2;
    void* list = InterfaceList(listOwner);
    fields->articulationTable = NFS_AT(sharedUnitAndBaseInterface, 4);
    fields->articulationOwner = list;
    CodeAt<InsertInterface>(0x005d7930u)(list, CodeAddress(0x00622540u), &body->articulationTable);
    fields->articulationSecondaryTable = NFS_AT(rdata_008AAF88, 0x120);
    fields->articulationTable = ::nfs::car::kRigidBodyArticulationTable.Address();
    fields->articulationSecondaryTable = NFS_AT(rdata_008AAF88, 0xe8);
    fields->articulationTertiaryTable = NFS_AT(rdata_00894AC8);

    listOwner = parameters->interfaceOwner;
    lifetime.stage = 3;
    list = InterfaceList(listOwner);
    fields->listedTable = NFS_AT(sharedUnitAndBaseInterface, 4);
    fields->listedOwner = list;
    CodeAt<InsertInterface>(0x005d7930u)(list, CodeAddress(0x00620c50u), &body->listedTable);
    fields->listedTable = NFS_AT(rdata_008AAF88, 0xd8);
    fields->collisionTable = NFS_AT(rdata_008AC448, 0x58);
    fields->table = NFS_AT(rdata_008AC448);
    fields->secondaryTable = NFS_AT(rdata_008AC2C0, 0x17c);
    fields->motionTable = NFS_AT(rdata_008AC2C0, 0xd0);
    fields->articulationTable = NFS_AT(rdata_008AC2C0, 0xcc);
    fields->articulationSecondaryTable = NFS_AT(rdata_008AC2C0, 0x94);
    fields->articulationTertiaryTable = NFS_AT(rdata_008AC2C0, 0x90);
    fields->listedTable = NFS_AT(rdata_008AC2C0, 0x80);
    RigidBodyStateSlots::Acquire(&body->state);
    void* const attributeOwner = fields->simable;
    lifetime.stage = 5;
    void* const attributes = CodeAt<FindAttributes>(0x00674c40u)(body->attributeHandle, attributeOwner, 0);
    CodeAt<AdoptAttributes>(0x00674d20u)(body->attributeHandle, attributes);
    CopyWords(body->transform, ::nfs::math::IdentityTransform(), 16);

    const auto* configuration = static_cast<const volatile RigidBodyConfiguration*>(
        *static_cast<void* const volatile*>(lifetime.configurationCell));
    fields->field_d0 = 0;
    fields->field_d4 = 0x3f800000;
    fields->field_d8 = 0;
    fields->field_dc = 0;
    *reinterpret_cast<volatile Word*>(&body->field_e0) = 0x3f800000;
    *reinterpret_cast<volatile Word*>(&body->field_e4) = 0x3f800000;
    fields->worldCollider = nullptr;
    *reinterpret_cast<volatile Word*>(&body->field_e8) = 0x3f800000;
    fields->geometryWord = configuration->geometryWord;
    fields->colliderWord = configuration->colliderWord;
    fields->unknown_10c = 0;
    Empty(&fields->geometryList);
    Empty(&fields->ownedList);
    void* const owner = fields->simable;
    const auto* const ownerTable = Table(owner);
    lifetime.stage = 8;
    fields->kind = ownerTable->kind(owner);

    auto* const tailCell = &static_cast<volatile containers::RingLinks&>(PhysicsBodyRings::Rigid()).previous;
    void* const tail = *tailCell;
    void* const link = &body->next;
    *static_cast<void* volatile*>(tail) = link;
    *tailCell = link;
    fields->previous = tail;
    fields->next = &PhysicsBodyRings::Rigid();
    ClearVector(Record(fields)->force);
    ClearVector(Record(fields)->moment);
    const unsigned freeIndex = static_cast<unsigned>(PhysicsBodyRegistry::Rigid().FirstFreeIndex());
    static_cast<volatile RigidBodyState*>(Record(fields))->gridIndex = static_cast<unsigned char>(freeIndex);
    ClearVector(Record(fields)->moment);
    auto* const massRecord = static_cast<volatile RigidBodyState*>(Record(fields));
    massRecord->massWord = configuration->massWord;
    static_cast<volatile RigidBodyState*>(Record(fields))->unknown_5c = 0;
    auto* record = Record(fields);
    CopyVector(reinterpret_cast<unsigned*>(record->position), configuration->position);
    const auto* velocity = configuration->modeling != 0 ? configuration->velocity : nullptr;
    auto* const bodyVelocity = Record(fields)->velocity;
    if (velocity != nullptr) CopyVector(bodyVelocity, velocity);
    else ClearVector(bodyVelocity);
    const auto* angularVelocity =
        configuration->modeling != 0 ? configuration->angularVelocity : nullptr;
    const long double one = *reinterpret_cast<const volatile float*>(NFS_AT(sharedUnitAndBaseInterface));
    auto* const bodyAngularVelocity = Record(fields)->angularVelocity;
    if (angularVelocity != nullptr) CopyVector(bodyAngularVelocity, angularVelocity);
    else ClearVector(bodyAngularVelocity);
    CopyWords(Record(fields)->transform, ::nfs::math::IdentityTransform(), 16);
    record = Record(fields);
    // The constructor reloads the actual settings cell before using it as F32 scratch.
    configuration = static_cast<const volatile RigidBodyConfiguration*>(
        *static_cast<void* const volatile*>(lifetime.configurationCell));
    CopyVector(record->referenceVector, configuration->referenceVector);
    *reinterpret_cast<volatile Half*>(&Record(fields)->collisionFlags) = 0;
    static_cast<volatile RigidBodyState*>(Record(fields))->status = 0;
    record = Record(fields);
    static_cast<volatile RigidBodyState*>(record)->inverseMass =
        one / static_cast<volatile RigidBodyState*>(record)->mass;
    static_cast<volatile RigidBodyState*>(Record(fields))->modelingState = 0;

    const volatile float* dimensions = configuration->dimensions;
    const long double z = dimensions[2];
    auto* const holder = fields->state;
    const long double y = dimensions[1];
    record = *static_cast<RigidBodyState* volatile*>(holder);
    const long double x = dimensions[0];
    auto& actualScratch = *reinterpret_cast<volatile Float*>(lifetime.configurationCell);
    actualScratch = (x * x + y * y) + z * z;
    const float square = actualScratch;
    static_cast<volatile RigidBodyState*>(record)->radius =
        Named<math::SquareRootRawFn>(&math::SquareRootRaw)(square);
    body->Motion().SetOrientation(configuration->orientation);

    dimensions = configuration->dimensions;
    const long double radiusSquare = SquaredLength(dimensions);
    record = Record(fields);
    actualScratch = radiusSquare;
    const float secondSquare = actualScratch;
    const long double radius = Named<math::SquareRootRawFn>(&math::SquareRootRaw)(secondSquare);
    const unsigned index = static_cast<volatile RigidBodyState*>(record)->gridIndex;
    actualScratch = radius;
    physics::SweepBox* slot = nullptr;
    if (index < 0x40u) {
        const float roundedRadius = actualScratch;
        const unsigned* const position = configuration->position;
        slot = VehicleGrid::Attach(index, body, reinterpret_cast<const float*>(position), roundedRadius);
    }
    const auto* material = reinterpret_cast<const volatile MaterialState*>(fields->collisionPolicy);
    fields->sweepBox = slot;
    CopyVector(body->inertiaWords, material->inertiaWords);
    dimensions = configuration->dimensions;
    fields->extents[0] = Extent(dimensions);
    dimensions = configuration->dimensions;
    fields->extents[1] = Extent(dimensions + 1);
    dimensions = configuration->dimensions;
    fields->extents[2] = Extent(dimensions + 2);
    if (configuration->modeling == 0)
        static_cast<volatile RigidBodyState*>(Record(fields))->modelingState = 1;

    material = reinterpret_cast<const volatile MaterialState*>(fields->collisionPolicy);
    const volatile bool firstAxis = SquaredLength(material->firstAxis) >
        *reinterpret_cast<const volatile float*>(NFS_AT(sharedFloatZero));
    auto* state = static_cast<volatile RigidBodyState*>(Record(fields));
    state->collisionFlags = firstAxis ? state->collisionFlags | 0x20u : state->collisionFlags & 0xdfu;
    material = reinterpret_cast<const volatile MaterialState*>(fields->collisionPolicy);
    const volatile bool secondAxis = SquaredLength(material->secondAxis) >
        *reinterpret_cast<const volatile float*>(NFS_AT(sharedFloatZero));
    state = static_cast<volatile RigidBodyState*>(Record(fields));
    state->participationFlags = secondAxis ? state->participationFlags | 8u : state->participationFlags & 0xf7u;
    if (fields->kind == 1) {
        state = static_cast<volatile RigidBodyState*>(Record(fields));
        state->collisionFlags = state->collisionFlags | 0x40u;
    }
    void* const shapeOwner = fields->simable;
    void* const shape = Table(shapeOwner)->shape(shapeOwner);
    fields->worldCollider = CodeAt<CreateCollider>(0x00787580u)(shape, 1, 0x1c, fields->colliderWord);
    RigidBodyGeometry(*body).Create();
    const unsigned taken = static_cast<volatile RigidBodyState*>(Record(fields))->gridIndex;
    auto& count = *reinterpret_cast<volatile Word*>(NFS_AT(bss_009377C8));
    const unsigned oldCount = count;
    PhysicsBodyRegistry::Rigid().Store(taken, body);
    count = oldCount + 1u;
    state = static_cast<volatile RigidBodyState*>(Record(fields));
    state->participationFlags = state->participationFlags | 2u;
    lifetime.stage = -1;
}

RigidBody* RigidBody::Initialize(RigidBodyParameters* parameters,
                                const RigidBodyConfiguration* configuration) {
    void* cell = const_cast<RigidBodyConfiguration*>(configuration);
    return InitializeArguments(parameters, cell);
}

RigidBody* RigidBody::InitializeArguments(void* parameters, void*& configuration) {
    Lifetime lifetime{this, parameters, &configuration, -1, true};
    platform::RunWithRuntimeCleanup(Construct, ReleaseRemaining, &lifetime);
    return this;
}
}  // namespace nfs::car

NFS_BIND_CODE(0x00887e60, nfs::car::InitializeRigidBodies);
NFS_DIAGNOSTIC_CODE(0x00887e60, nfs::car::InitializeRigidBodies);
