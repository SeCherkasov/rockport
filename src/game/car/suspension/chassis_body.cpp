#include "game/car/suspension/chassis_body.h"
#include "game/car/physics/body_vector_words.h"
#include "game/car/physics/rigidbody.h"

namespace nfs::car {
namespace {
ChassisRigidBody& Adapter(void* object) { return *static_cast<ChassisRigidBody*>(object); }

const ChassisNativeBodyTable BodyTable = [] {
    ChassisNativeBodyTable table{};
    table.amount = +[](void* value) -> math::Calculation {
        return ReadCurrentBodyState(Adapter(value).Body().state).mass;
    };
    table.position = +[](void* value) -> const unsigned* {
        return reinterpret_cast<const unsigned*>((*Adapter(value).Body().state)->position);
    };
    table.firstAxis =
        +[](void* value) -> const unsigned* { return (*Adapter(value).Body().state)->velocity; };
    table.secondAxis =
        +[](void* value) -> const unsigned* { return (*Adapter(value).Body().state)->angularVelocity; };
    table.fill = +[](void* value, void* output) { Adapter(value).Body().Motion().CopyTransform(output); };
    table.vector = +[](void* value, void* output) -> const unsigned* {
        return static_cast<const unsigned*>(Adapter(value).Body().Motion().CopyDimensions(output));
    };
    table.world = +[](void* value) -> const world::WorldQueryScene* { return Adapter(value).scene; };
    table.turn = +[](void* value, void* vector, int subtractOrigin) {
        Adapter(value).Body().Motion().TransformWorldPoint(static_cast<float*>(vector),
                                                           static_cast<unsigned char>(subtractOrigin));
    };
    table.applyPair = +[](void* value, const float* force, const float* torque) {
        Adapter(value).Body().Dynamics().AddForceAndTorque(force, torque);
    };
    table.applyAxisX = +[](void* value, const float* vector) {
        WriteBodyVectorWords(ReadCurrentBodyState(Adapter(value).Body().state).linearVelocity,
                             reinterpret_cast<const unsigned*>(vector));
    };
    table.applyAxisY = +[](void* value, const float* vector) {
        WriteBodyVectorWords(ReadCurrentBodyState(Adapter(value).Body().state).angularRate,
                             reinterpret_cast<const unsigned*>(vector));
    };
    table.applyForce = +[](void* value, const float* force, const float* point) {
        Adapter(value).Body().Dynamics().AddForceAt(force, point);
    };
    table.speed = +[](void* value) -> math::Calculation { return Adapter(value).Body().Motion().Speed(); };
    return table;
}();
const ChassisNativeOwnerTable OwnerTable{+[](void* value) -> void* {
    return static_cast<ChassisRigidBody::Owner*>(value)->adapter->BodyInterface();
}};
} // namespace

ChassisRigidBody::ChassisRigidBody(RigidBody& body, const world::WorldQueryScene* world)
    : table_(&BodyTable), body_(&body), owner_{&OwnerTable, this}, scene(world) {}
} // namespace nfs::car
