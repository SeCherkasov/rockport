#include "core/original_data/shared/mid_rdata_numeric_operands.h"
#include "core/field.h"
#include "game/math/vectors/vector_constants.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"
#include "game/car/physics/rigidbody.h"
#include "core/original_data/shared/objects.h"
#include "game/math/transforms/transform.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void NFS_THISCALL SweepProbesForHit_697ce0(void* self, void* records, int count);
}  // namespace nfs::attrib
namespace nfs::math {

void MultiplyMatricesBuffered(const void* left, const void* right, void* result);
void TransformVector_401670(const void* vector, const void* matrix, void* out);
}  // namespace nfs::math
namespace nfs::sweep01 {
}  // namespace nfs::sweep01



// Ground contacts of a rigid body sampled point by point against the world
// (zPhysicsBehaviors.obj).

namespace nfs::math {
namespace {

// 0x008AD6F8: the eight homogeneous box corners in probe order.
// The first sixteen accepted contacts are retained, so order matters.
constexpr unsigned kBoxCornerCount = 8;
constexpr unsigned kBoxCornerStride = 4;
constexpr float kBoxCorners[kBoxCornerCount * kBoxCornerStride] = {
    -1.0f, -1.0f,  1.0f, 1.0f,
     1.0f, -1.0f,  1.0f, 1.0f,
     1.0f, -1.0f, -1.0f, 1.0f,
    -1.0f, -1.0f, -1.0f, 1.0f,
    -1.0f,  1.0f,  1.0f, 1.0f,
     1.0f,  1.0f,  1.0f, 1.0f,
     1.0f,  1.0f, -1.0f, 1.0f,
    -1.0f,  1.0f, -1.0f, 1.0f,
};

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

inline long double Wide(float value) { return value; }

}  // namespace

// 0x006BA510, 1932 bytes. Samples the ground under a rigid body: each box
// primitive (flags +0x44: bit 3 clear, bit 2 set; shape +0x24 == 1) is
// turned into its eight corners (diagonals at 0x008AD6F8 through the
// quaternion at +0x08, scaled by +0x18.., offset +0x28..), each enabled mesh
// (+0x0E bit 0 clear) into its +0x0C vertices at +0x08; every point is
// probed with the body's WWorldPos copy (slot 0x4C of the owner at +0x34)
// and a hit is written as a 0x30-byte packet (lever, body surface, normal,
// depth, arm, surface) into a local array of 16. The packets are sorted
// (0x006B9260), handed on (0x00697CE0), and the body is lifted out along
// the deepest normal. thiscall, one float stack word, `ret 4`.
//
// The data block is `*[this+0x78]`: position +0x10, linear velocity +0x20,
// angular velocity +0x30, matrix +0x70, contact count byte +0x5C. The two
// clamps of the probe tolerance and the depth tests go where the original's
// masks send them: the 0x41/je at 0x006BA80D and 0x006BAA72 keeps the value
// only when it is above zero, the 0x5/jnp at 0x006BA83D and 0x006BAAA2 keeps
// it only below the ceiling, the 0x41/jne at 0x006BA852 and 0x006BAAB7 lifts
// it to 0.25 only below 0.25; the 0x41/jnp at 0x006BA8A5 and 0x006BAB0A
// drops a contact only when its depth is at most epsilon, so a NaN depth
// passes as the original lets it.
using SampleGroundRootFn = long double(float value);
using SampleGroundRotateFn = void(const void* vector, const void* matrix,
                                  void* out);
using SampleGroundOwnerPosFn = const void* NFS_THISCALL(void* owner);
using SampleGroundMultFn = void(const void* left, const void* right,
                                void* result);
using SampleGroundManyFn = void(const void* source, const void* matrix,
                                void* destination, int count);
using SampleGroundUpdateFn = unsigned char NFS_THISCALL(
    void* pos, void* point, void* normal, int third, void* collider,
    int commit);
using SampleGroundPointFn = void(const void* point, const void* matrix,
                                 void* result);
using SampleGroundSortFn = void(unsigned char* first, unsigned char* last,
                                int count);
using SampleGroundHandFn = void NFS_THISCALL(void* self, void* packets,
                                            int count);

namespace {

// One probe, 0x006BA7AB..0x006BA888 (and 0x006BAA0B..0x006BAAED): the
// world point, the tolerance clamped into [0.25, ceiling - point.y], the
// update. `hiSlot` is the float the original stores at [esp+0x18] (mesh
// pass: [esp+0x5C]) before it compares.
struct ProbeFrame {
    void* self;
    unsigned char* data;
    float cog[4];
    float speed;
    float depth;
    float ceiling;
    float dT;
    unsigned char* worldPos;
    float* normal;
};

void Probe_6ba510(const ProbeFrame& frame, const float* arm, float* point) {
    unsigned char* const data = frame.data;
    point[0] = At<float>(data, 0x10) + arm[0];
    // The ceiling below subtracts the stored y, not the wider sum.
    volatile float heightSlot = arm[1] + At<float>(data, 0x14);
    point[1] = heightSlot;
    point[2] = At<float>(data, 0x18) + arm[2];

    const long double lift =
        (Wide(arm[0]) - frame.cog[0]) * At<float>(data, 0x38) +
        At<float>(data, 0x24);
    const long double turn =
        (Wide(arm[2]) - frame.cog[2]) * At<float>(data, 0x30);
    long double slack = -((lift - turn) * frame.dT);
    if (!(slack > 0.0L)) {
        slack = 0.0f;
    }
    long double tolerance = slack + Wide(frame.speed) * frame.dT;
    tolerance = tolerance + frame.depth;

    volatile float hiSlot = frame.ceiling - heightSlot;
    const long double high = hiSlot;
    if (!(tolerance < high)) {
        tolerance = high;
    }
    if (0.25L > tolerance) {
        tolerance = 0.25f;
    }
    At<float>(frame.worldPos, 0x34) = static_cast<float>(tolerance);

    ::nfs::CodeAt<SampleGroundUpdateFn>(0x00789cc0u)(
        frame.worldPos, point, frame.normal, 1,
        At<void*>(frame.self, 0xec), 1);
}

// The acceptance test, 0x006BA888..0x006BA8D6: valid face, depth above
// epsilon (0x41/jnp: a NaN passes), and the deepest normal replaced only
// when strictly deeper (0x41/jne).
bool Accept_6ba510(const ProbeFrame& frame, float* deepest) {
    if ((At<unsigned char>(frame.worldPos, 0x30) & 1) == 0) {
        return false;
    }
    const float depth = frame.normal[3];
    if (depth <= NFS_OBJ(sharedVehicleAndMathEpsilon)) {
        return false;
    }
    if (depth > deepest[3]) {
        for (unsigned word = 0; word < 16; word += 4) {
            StoreWord(deepest, word, At<unsigned>(frame.normal, word));
        }
    }
    return true;
}

}  // namespace

void NFS_THISCALL SampleGround_6ba510(void* self, float dT) {
    auto* const rigidBody = static_cast<::nfs::car::RigidBody*>(self);
    unsigned char* const data = *At<unsigned char**>(self, 0x78);
    At<unsigned char>(data, 0x5c) = 0;

    float deepest[4];
    StoreWord(deepest, 0x0, ::nfs::math::vectorConstants.zeroWords[0]);
    StoreWord(deepest, 0x4, ::nfs::math::vectorConstants.zeroWords[1]);
    StoreWord(deepest, 0x8, ::nfs::math::vectorConstants.zeroWords[2]);
    StoreWord(deepest, 0xc, ::nfs::math::vectorConstants.zeroWords[3]);

    ProbeFrame frame;
    frame.self = self;
    frame.data = data;
    frame.dT = dT;

    // 0x006BA523..0x006BA572: horizontal speed.
    volatile float squareSlot =
        Wide(At<float>(data, 0x20)) * At<float>(data, 0x20) +
        Wide(At<float>(data, 0x28)) * At<float>(data, 0x28);
    volatile float speedSlot =
        ::nfs::Named<SampleGroundRootFn>(&::nfs::math::SquareRootRaw)(squareSlot);
    frame.speed = speedSlot;

    ::nfs::Named<SampleGroundRotateFn>(&::nfs::math::TransformVector_401670)(
        static_cast<unsigned char*>(self) + 0xf0, data + 0x70, frame.cog);

    void* const owner = rigidBody->field_34;
    unsigned worldPos[15];
    CopyWords(worldPos,
              Slot<SampleGroundOwnerPosFn>(owner, 0x4c)(owner), 15);
    frame.worldPos = reinterpret_cast<unsigned char*>(worldPos);

    float normal[4];
    StoreWord(normal, 0x0, At<unsigned>(self, 0xd0));
    StoreWord(normal, 0x4, rigidBody->field_d4);
    StoreWord(normal, 0x8, rigidBody->field_d8);
    StoreWord(normal, 0xc, rigidBody->field_dc);
    frame.normal = normal;

    unsigned counter = 0;

    // 0x006BA596..0x006BA60F: the height of the box along the body's up
    // column, summed z, y, x at full width and rounded once.
    const long double extentX = Wide(rigidBody->field_e0) *
                                At<float>(data, 0x74);
    const long double extentY = Wide(rigidBody->field_e4) *
                                At<float>(data, 0x84);
    const long double extentZ = Wide(rigidBody->field_e8) *
                                At<float>(data, 0x94);
    volatile float extentSlot =
        extentZ * extentZ + extentY * extentY + extentX * extentX;
    volatile float depthSlot =
        ::nfs::Named<SampleGroundRootFn>(&::nfs::math::SquareRootRaw)(extentSlot);
    frame.depth = depthSlot;
    volatile float ceilingSlot = frame.depth + At<float>(data, 0x14);
    frame.ceiling = ceilingSlot;

    unsigned char packets[16 * 0x30];
    unsigned char* packet = packets;
    float point[3];
    float arms[16 * 4];
    float ortho[16];
    float world[16];

    // 0x006BA61D..0x006BA97E: the box primitives.
    unsigned char* const primEnd = static_cast<unsigned char*>(self) + 0x110;
    for (unsigned char* prim = *reinterpret_cast<unsigned char**>(primEnd);
         prim != primEnd; prim = *reinterpret_cast<unsigned char**>(prim)) {
        const unsigned flags = At<unsigned>(prim, 0x44);
        if ((flags & 8) != 0 || (flags & 4) == 0 ||
            At<int>(prim, 0x24) != 1) {
            continue;
        }
        const unsigned material = At<unsigned>(prim, 0x48);

        // 0x006BA670..0x006BA76B: rotation scaled by the dimension, the
        // offset with 1.0 in the last row, then into world space.
        ::nfs::math::QuaternionToAffine(prim + 0x08, ortho);
        for (unsigned row = 0; row < 3; ++row) {
            const float scale = At<float>(prim, 0x18 + row * 4);
            ortho[row * 4 + 0] = ortho[row * 4 + 0] * scale;
            ortho[row * 4 + 1] = ortho[row * 4 + 1] * scale;
            ortho[row * 4 + 2] = ortho[row * 4 + 2] * scale;
        }
        StoreWord(ortho, 0x30, At<unsigned>(prim, 0x28));
        StoreWord(ortho, 0x34, At<unsigned>(prim, 0x2c));
        StoreWord(ortho, 0x38, At<unsigned>(prim, 0x30));
        StoreWord(ortho, 0x3c, 0x3f800000u);
        ::nfs::Named<SampleGroundMultFn>(&::nfs::math::MultiplyMatricesBuffered)(ortho, data + 0x70, world);

        ::nfs::CodeAt<SampleGroundManyFn>(0x00689d10u)(
            kBoxCorners, world, arms, kBoxCornerCount);

        for (unsigned corner = 0; corner < kBoxCornerCount; ++corner) {
            if (counter >= 0x10) {
                break;
            }
            const unsigned offset = corner * kBoxCornerStride;
            const float* const arm = arms + offset;
            Probe_6ba510(frame, arm, point);
            if (!Accept_6ba510(frame, deepest)) {
                continue;
            }
            // 0x006BA8DA..0x006BA959.
            ::nfs::CodeAt<SampleGroundPointFn>(0x00486610u)(
                kBoxCorners + offset, ortho,
                packet + 0x20);
            const unsigned* const armWords =
                reinterpret_cast<const unsigned*>(arm);
            At<unsigned>(packet, 0x00) = armWords[0];
            At<unsigned>(packet, 0x04) = armWords[1];
            At<unsigned>(packet, 0x08) = armWords[2];
            At<unsigned>(packet, 0x10) = At<unsigned>(normal, 0x0);
            At<unsigned>(packet, 0x14) = At<unsigned>(normal, 0x4);
            At<unsigned>(packet, 0x18) = At<unsigned>(normal, 0x8);
            At<unsigned>(packet, 0x1c) = At<unsigned>(normal, 0xc);
            At<unsigned>(packet, 0x2c) = worldPos[14];
            At<unsigned>(packet, 0x0c) = material;
            packet += 0x30;
            ++counter;
        }
    }

    // 0x006BA984..0x006BABE1: the meshes.
    unsigned char* const meshEnd = static_cast<unsigned char*>(self) + 0x120;
    for (unsigned char* mesh = *reinterpret_cast<unsigned char**>(meshEnd);
         mesh != meshEnd; mesh = *reinterpret_cast<unsigned char**>(mesh)) {
        if (counter >= 0x10) {
            break;
        }
        if ((At<unsigned char>(mesh, 0x0e) & 1) != 0) {
            continue;
        }
        const int limit = At<unsigned short>(mesh, 0x0c);
        const unsigned material = At<unsigned>(mesh, 0x10);
        ::nfs::CodeAt<SampleGroundManyFn>(0x00689d10u)(
            At<void*>(mesh, 0x08), data + 0x70, arms, limit);
        if (limit <= 0) {
            continue;
        }
        for (int loop = 0; loop < limit; ++loop) {
            if (counter >= 0x10) {
                break;
            }
            const unsigned* const vertex = reinterpret_cast<const unsigned*>(
                At<unsigned char*>(mesh, 0x08) + loop * 0x10);
            const float* const arm = arms + loop * 4;
            Probe_6ba510(frame, arm, point);
            if (!Accept_6ba510(frame, deepest)) {
                continue;
            }
            // 0x006BAB3F..0x006BABAC.
            const unsigned* const armWords =
                reinterpret_cast<const unsigned*>(arm);
            At<unsigned>(packet, 0x00) = armWords[0];
            At<unsigned>(packet, 0x04) = armWords[1];
            At<unsigned>(packet, 0x08) = armWords[2];
            At<unsigned>(packet, 0x10) = At<unsigned>(normal, 0x0);
            At<unsigned>(packet, 0x14) = At<unsigned>(normal, 0x4);
            At<unsigned>(packet, 0x18) = At<unsigned>(normal, 0x8);
            At<unsigned>(packet, 0x1c) = At<unsigned>(normal, 0xc);
            At<unsigned>(packet, 0x20) = vertex[0];
            At<unsigned>(packet, 0x24) = vertex[1];
            At<unsigned>(packet, 0x28) = vertex[2];
            At<unsigned>(packet, 0x2c) = worldPos[14];
            At<unsigned>(packet, 0x0c) = material;
            packet += 0x30;
            ++counter;
        }
    }

    // 0x006BABE7..0x006BAC8C.
    if (counter == 0) {
        return;
    }
    At<unsigned char>(data, 0x5c) = static_cast<unsigned char>(counter);
    if (counter > 1) {
        CodeAt<SampleGroundSortFn>(0x006b9260u)(
            packets, packets + counter * 0x30, static_cast<int>(counter));
    }
    ::nfs::Named<SampleGroundHandFn>(&::nfs::attrib::SweepProbesForHit_697ce0)(
        self, packets, static_cast<int>(counter < 0x10 ? counter : 0x10));

    const float* const deep = deepest;
    if (!(deep[3] > 0.0f)) {
        return;
    }
    At<float>(data, 0x10) = Wide(deep[0]) * deep[3] + At<float>(data, 0x10);
    At<float>(data, 0x14) = Wide(deep[1]) * deep[3] + At<float>(data, 0x14);
    At<float>(data, 0x18) = Wide(deep[2]) * deep[3] + At<float>(data, 0x18);
}

}  // namespace nfs::math

NFS_BIND_CODE(0x006ba510, nfs::math::SampleGround_6ba510);
NFS_DIAGNOSTIC_CODE(0x006ba510, nfs::math::SampleGround_6ba510);
