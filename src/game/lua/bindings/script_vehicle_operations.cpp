#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/lua/bindings/script_vehicle_operations.h"
#include "game/race/objects/gameplay_object.h"
#include "game/math/legacy/rawmath.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

#include <cstddef>

namespace nfs::stl { void* NFS_THISCALL SortedFindValue8(void*, unsigned); }
namespace nfs::lua {
namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
struct Body;
struct ScriptObject;
struct Engine;
struct Vector3 { float xyz[3]; };
// The position callback exposes three raw F32 words, sampled before ReadPosition.
struct __attribute__((may_alias)) PositionWords {
    volatile unsigned x;
    volatile unsigned y;
    volatile unsigned z;
};
using BodyQuery = Body* NFS_THISCALL(ScriptObject*);
using PositionQuery = const PositionWords* NFS_THISCALL(ScriptObject*);
struct ObjectTable {
    unsigned unk_00[21];
    BodyQuery* volatile body;
    unsigned unk_58[2];
    PositionQuery* volatile position;
};
struct __attribute__((may_alias)) ScriptObject {
    ObjectTable* volatile table;
    void* volatile interfaces;
};
using SpeedQuery = long double NFS_THISCALL(Body*);
using ForwardQuery = void NFS_THISCALL(Body*, float*);
struct BodyTable {
    unsigned unk_00[11];
    SpeedQuery* volatile speed;
    unsigned unk_30;
    ForwardQuery* volatile forward;
};
struct __attribute__((may_alias)) Body { BodyTable* volatile table; };
using EngineProcedure = void NFS_THISCALL(Engine*);
using EngineWord = void NFS_THISCALL(Engine*, unsigned);
struct EngineTable {
    unsigned unk_00[2];
    EngineProcedure* volatile blow;
    EngineWord* volatile sabotage;
};
struct __attribute__((may_alias)) Engine { EngineTable* volatile table; };
static_assert(sizeof(Vector3) == 12);
static_assert(offsetof(ObjectTable, body) == 0x54);
static_assert(offsetof(ObjectTable, position) == 0x60);
static_assert(sizeof(PositionWords) == 12);
static_assert(offsetof(PositionWords, y) == 4);
static_assert(offsetof(PositionWords, z) == 8);
static_assert(offsetof(ScriptObject, interfaces) == 4);
static_assert(offsetof(BodyTable, speed) == 0x2c);
static_assert(offsetof(BodyTable, forward) == 0x34);
static_assert(offsetof(EngineTable, blow) == 8);
static_assert(offsetof(EngineTable, sabotage) == 12);

Body* FindBody(void* object) {
    auto* const source = static_cast<ScriptObject*>(object);
    return source == nullptr ? nullptr : source->table->body(source);
}
Engine* FindEngine(void* object) {
    if (object == nullptr) return nullptr;
    auto* const source = static_cast<ScriptObject*>(object);
    return static_cast<Engine*>(stl::SortedFindValue8(source->interfaces,
                                                    CodeAddress(0x00604250u)));
}
long double EmptyMeasurement() { return NFS_OBJ(sharedFloatZero); }
} // namespace

long double ScriptVehicleOperations::SpeedKmh(void* object) {
    Body* const body = FindBody(object);
    if (body == nullptr) return EmptyMeasurement();
    const long double speed = body->table->speed(body);
    return speed * NFS_OBJ(sharedKilometresPerHourPerMetrePerSecond);
}

long double ScriptVehicleOperations::ForwardAlignment(void* object, void* target) {
    if (object == nullptr || target == nullptr) return EmptyMeasurement();
    Body* const body = FindBody(object);
    if (body == nullptr) return EmptyMeasurement();
    Vector3 forward;
    Vector3 direction;
    body->table->forward(body, forward.xyz);
    static_cast<race::GameplayObject*>(target)->ReadDirection(direction.xyz);
    // Native6053E5..6053FF evaluates z, then x, then y at x87 width.
    long double alignment = static_cast<long double>(direction.xyz[2]) * forward.xyz[2];
    alignment += static_cast<long double>(direction.xyz[0]) * forward.xyz[0];
    alignment += static_cast<long double>(forward.xyz[1]) * direction.xyz[1];
    return alignment;
}

long double ScriptVehicleOperations::DistanceToRuntimeObject(void* object, void* target) {
    if (object == nullptr || target == nullptr) return EmptyMeasurement();
    auto* destinationObject = static_cast<race::GameplayObject*>(target);
    // Hold the native target across the position callback, independent of its incoming cell.
    __asm__ volatile("" : "+r"(destinationObject) : : "memory");
    auto* const source = static_cast<ScriptObject*>(object);
    const PositionWords* const position = source->table->position(source);
    // Native60ABA9..60ABC0 snapshots XYZ without floating-point conversion.
    const unsigned x = position->x;
    const unsigned y = position->y;
    const unsigned z = position->z;
    Vector3 destination;
    destinationObject->ReadPosition(destination.xyz);
    const long double dx = static_cast<long double>(__builtin_bit_cast(float, x)) - destination.xyz[0];
    const long double dy = static_cast<long double>(__builtin_bit_cast(float, y)) - destination.xyz[1];
    const long double dz = static_cast<long double>(__builtin_bit_cast(float, z)) - destination.xyz[2];
    // Preserve the native z/x/y grouping and its sole F32 rounding before FSQRT.
    long double squared = dz * dz + dx * dx;
    squared += dy * dy;
    const float roundedSquare = static_cast<float>(squared);
    return math::SquareRootRaw(roundedSquare);
}

void ScriptVehicleOperations::BlowEngine(void* object) {
    Engine* const engine = FindEngine(object);
    if (engine != nullptr) engine->table->blow(engine);
}

void ScriptVehicleOperations::SabotageEngineIncoming(volatile unsigned* arguments) {
    void* const object = reinterpret_cast<void*>(arguments[0]);
    Engine* const engine = FindEngine(object);
    if (engine == nullptr) return;
    // Native60AB79 consumes the original amount only after Find returns.
    const unsigned amount = arguments[1];
    engine->table->sabotage(engine, amount);
}
} // namespace nfs::lua
