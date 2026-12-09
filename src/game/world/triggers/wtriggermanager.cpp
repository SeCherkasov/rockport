#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/array/road_array_tables.h"
#include "game/world/spatial/wgrid.h"
#include "game/math/vectors/vector_constants.h"
#include "game/world/spatial/wgrid_publication.h"
#include "game/car/physics/collision_geometry.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/world/triggers/wtriggermanager.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::car {
}  // namespace nfs::car



// WTriggerManager, zWorld2.obj.

// zWorld2.obj: the trigger manager's rigid body test.

namespace nfs::world {
namespace {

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

long double Wide(float value) {
    return value;
}

}  // namespace

// 0x007669F0, 698 bytes. WTriggerManager::CheckCollideRB; `this` is never
// read. The body (first stack word) is moved ahead by its velocity (slot
// 0x24) times the step (third) from its position (slot 0x20); the reach is
// its speed (slot 0x2C) times the step plus its radius (slot 0x14) plus
// the trigger's (second) +0x3C, compared squared. A sphere trigger (kind
// 2 in bits 4..7 of +0x10) tests the 3D distance from its centre +0x30, any
// other the XZ distance; bit 0x80000 then also asks 0x00766960 with the
// velocity. A cylinder (kind 3) answers whether the moved body, widened by
// its radius, overlaps the height span +0x34 +- +0x14 * [0x008933D4]. A box
// (kind 1) builds the body's box (extents slot 0x4C, matrix slot 0x40,
// motion the step's velocity) and the trigger's (0x006200F0 matrix, half of
// +0xC/+0x14/+0x2C, still) as geometries (0x0048B5A0) and intersects them
// (0x0048C100). Other kinds answer 0. Thiscall, `ret 0xc`.
using CheckCollide7669f0WideFn = long double NFS_THISCALL(void* self);
using CheckCollide7669f0VectorFn = const float* NFS_THISCALL(void* self);
using CheckCollide7669f0OutFn = void NFS_THISCALL(void* self, float* out);
using CheckCollide7669f0VelocityFn = bool NFS_THISCALL(void* self,
                                                       const float* v);
using CheckCollide7669f0GeometryFn = void* NFS_THISCALL(void* geometry,
                                                        const float* basis,
                                                        const float* centre,
                                                        const float* extents,
                                                        int shape,
                                                        const float* motion);
using CheckCollide7669f0MatrixFn = void NFS_THISCALL(void* self,
                                                     float* matrix, int a,
                                                     int b);

bool NFS_THISCALL WTriggerManager::CheckRigidBody(WTriggerManager*, void* body, void* trigger,
                                        float step) {
    volatile float radius =
        Slot<CheckCollide7669f0WideFn>(body, 0x14)(body);
    const long double reach =
        Slot<CheckCollide7669f0WideFn>(body, 0x2c)(body) * step + radius +
        At<float>(trigger, 0x3c);
    float centre[3];
    ::nfs::CopyWords(centre, static_cast<unsigned char*>(trigger) + 0x30, 3);
    volatile float reach_squared = reach * reach;
    const float* const velocity =
        Slot<CheckCollide7669f0VectorFn>(body, 0x24)(body);
    float motion[3];
    motion[0] = Wide(step) * velocity[0];
    motion[1] = Wide(step) * velocity[1];
    motion[2] = Wide(step) * velocity[2];
    const float* const position =
        Slot<CheckCollide7669f0VectorFn>(body, 0x20)(body);
    float moved[3];
    moved[0] = Wide(motion[0]) + position[0];
    moved[1] = Wide(motion[1]) + position[1];
    moved[2] = Wide(motion[2]) + position[2];

    const unsigned flags = At<unsigned>(trigger, 0x10);
    if ((flags & 0xf0) == 0x20) {
        const long double dy = Wide(centre[1]) - moved[1];
        const long double dz = Wide(centre[2]) - moved[2];
        const long double dx = Wide(centre[0]) - moved[0];
        if (dx * dx + dz * dz + dy * dy > reach_squared) {
            return false;
        }
        if ((flags & 0x80000) != 0 &&
            !CodeAt<CheckCollide7669f0VelocityFn>(0x00766960u)(
                trigger, Slot<CheckCollide7669f0VectorFn>(body, 0x24)(body))) {
            return false;
        }
        return true;
    }

    const long double dz = Wide(centre[2]) - moved[2];
    const long double dx = Wide(centre[0]) - moved[0];
    if (dx * dx + dz * dz > reach_squared) {
        return false;
    }
    if ((flags & 0x80000) != 0 &&
        !CodeAt<CheckCollide7669f0VelocityFn>(0x00766960u)(
            trigger, Slot<CheckCollide7669f0VectorFn>(body, 0x24)(body))) {
        return false;
    }
    const unsigned kind = (At<unsigned>(trigger, 0x10) >> 4) & 0xf;
    if (kind == 3) {
        const long double half =
            Wide(At<float>(trigger, 0x14)) * NFS_OBJ(sharedGeneralHalf);
        if (!(Wide(At<float>(trigger, 0x34)) - half <=
              Wide(moved[1]) + radius)) {
            return false;
        }
        return half + At<float>(trigger, 0x34) > Wide(moved[1]) - radius;
    }
    if (kind != 1) {
        return false;
    }
    float extents[4];
    Slot<CheckCollide7669f0OutFn>(body, 0x4c)(body, extents);
    alignas(16) float basis[16];
    Slot<CheckCollide7669f0OutFn>(body, 0x40)(body, basis);
    alignas(4) unsigned char moving[0xb0];
    ::nfs::Named<CheckCollide7669f0GeometryFn>(&::nfs::car::DynamicsCollisionGeometry::ConstructEntry)(
        moving, basis, moved, extents, 1, motion);
    alignas(16) float frame[16];
    ::nfs::CodeAt<CheckCollide7669f0MatrixFn>(0x006200f0u)(trigger, frame, 0, 0);
    float half_extents[3];
    half_extents[0] =
        Wide(At<float>(trigger, 0xc)) * NFS_OBJ(sharedGeneralHalf);
    half_extents[1] =
        Wide(At<float>(trigger, 0x14)) * NFS_OBJ(sharedGeneralHalf);
    half_extents[2] =
        Wide(At<float>(trigger, 0x2c)) * NFS_OBJ(sharedGeneralHalf);
    alignas(4) unsigned middle[4];
    middle[0] = At<unsigned>(trigger, 0x30);
    middle[1] = At<unsigned>(trigger, 0x34);
    middle[2] = At<unsigned>(trigger, 0x38);
    middle[3] = 0x3f800000u;
    alignas(4) unsigned char still[0xb0];
    ::nfs::Named<CheckCollide7669f0GeometryFn>(&::nfs::car::DynamicsCollisionGeometry::ConstructEntry)(
        still, frame, reinterpret_cast<const float*>(middle), half_extents, 1,
        ::nfs::math::vectorConstants.zeroVector);
    return ::nfs::car::DynamicsCollisionGeometry::FindIntersection(
        moving, still, moving) != 0u;
}

}  // namespace nfs::world

namespace nfs::world {
namespace {
// The frame's cell list: {vtable 0x00891594, data, capacity, count}.
struct alignas(4) CellList781840 {
    unsigned words[4];
};
static_assert(sizeof(CellList781840) == 0x10);

// WGridNode::iterator as the frame lays it out at [esp+0x28]:
// {1, node, count, first, has, done, extra}.
struct alignas(4) GridIter781840 {
    unsigned char bytes[0x18];
};
static_assert(sizeof(GridIter781840) == 0x18);

}  // namespace

// 0x00781840, 437 bytes. WTriggerManager::ProcessRB (called by
// 0x00781C90). Bumps the pass counter (+0xC, a halfword), asks the rigid
// body for its trigger mask (slot +0x50; none, nothing to do), its
// radius (slot +0x14, rounded to float into the dead argument slot) and
// position (slot +0x20, no stack words: the two pushes before it belong
// to 0x0077AE20, `ret 0xC`), and collects the grid cells round it into a
// frame list (reserve 0x40, 0x0041B250; destroyed by 0x0042CBF0). For
// every trigger of every cell (the node from [grid+0x20], iterator
// 0x0077A740) not yet seen this pass, enabled (bit 8 of +0x10), not
// gated by bit 18 while +0x0 is clear, and sharing the mask, a hit by
// 0x007669F0 submits it for firing (0x007817B0) with the body's key
// (slot +0x4, then +0x8). The EH frame releases the cell list. Thiscall,
// `ret 0x8`.
using Process781840MaskFn = unsigned NFS_THISCALL(void* self);
using Process781840RadiusFn = float NFS_THISCALL(void* self);
using Process781840PointFn = const float* NFS_THISCALL(void* self);
using Process781840ReserveFn = void NFS_THISCALL(void* self,
                                                 unsigned capacity);
using Process781840NextFn = void** NFS_THISCALL(void* self);
using Process781840KeyFn = unsigned char* NFS_THISCALL(void* self);

struct __attribute__((may_alias)) WTriggerManager::BodyArguments {
    unsigned workWord;
    unsigned stepBits;
};

struct WTriggerManager::BodyPass {
    CellList781840 cells;
    WTriggerManager* manager;
    void* body;
    unsigned mask;
    volatile BodyArguments* arguments;
    bool simple;
    unsigned reply;

    static void Release(void* payload) {
        auto& state = *static_cast<BodyPass*>(payload);
        // Existing array destructor retains its full physical EAX reply.
        using Destroy = unsigned NFS_THISCALL(void*);
        state.reply = CodeAt<Destroy>(0x0042cbf0u)(&state.cells);
    }

    static void Run(void* payload) {
        auto& state = *static_cast<BodyPass*>(payload);
        auto& cells = state.cells;
        auto* const manager = state.manager;
        void* const body = state.body;
        CodeAt<Process781840ReserveFn>(0x0041b250u)(&cells, 0x40u);
        void* const grid = ::nfs::world::PublishedWGrid().activeGrid;
        // Native pushes this word before calling the body's position slot.
        const unsigned radiusBits = state.arguments->workWord;
        const float* const point = Slot<Process781840PointFn>(body, 0x20)(body);
        WGrid::CollectCellsAroundPoint(static_cast<WGrid*>(grid), point,
                                      __builtin_bit_cast(float, radiusBits), &cells);
        unsigned cursor = cells.words[1];
        const unsigned end = cursor + cells.words[3] * 4u;
        state.arguments->workWord = cursor;
        if (cursor == end) return;
        for (;;) {
            const unsigned cell = *reinterpret_cast<const unsigned*>(cursor);
            unsigned char* const node = At<unsigned char**>(grid, 0x20)[cell];
            if (node != nullptr) {
                GridIter781840 iter;
                const unsigned count = node[0x9];
                At<unsigned>(&iter, 0x0) = 1u;
                At<void*>(&iter, 0x4) = node;
                StoreWord(&iter, 0xc, 0u);
                At<unsigned char>(&iter, 0x10) = 0u;
                At<unsigned char>(&iter, 0x11) = 0u;
                At<unsigned>(&iter, 0x14) = 0u;
                At<unsigned>(&iter, 0x8) = count;
                if (static_cast<int>(count) > 0) {
                    At<unsigned char>(&iter, 0x10) = 1u;
                    At<void*>(&iter, 0xc) = node + At<unsigned short>(node, 0xe) + 0x14;
                }
                void* const first = At<void*>(node, 0x0);
                if (first != nullptr) {
                    At<unsigned>(&iter, 0x14) = *At<unsigned*>(first, 0x4);
                    At<unsigned char>(&iter, 0x10) = 1u;
                }
                for (void** entry = CodeAt<Process781840NextFn>(0x0077a740u)(&iter);
                     entry != nullptr;
                     entry = CodeAt<Process781840NextFn>(0x0077a740u)(&iter)) {
                    void* const trigger = *entry;
                    const unsigned short pass = manager->field_c;
                    if (At<unsigned short>(trigger, 0x1c) == pass) continue;
                    At<unsigned short>(trigger, 0x1c) = pass;
                    const unsigned flags = At<unsigned>(trigger, 0x10) >> 8;
                    if ((flags & 1u) == 0u) continue;
                    if ((flags & 0x400u) != 0u && manager->field_0 == 0u) continue;
                    if ((state.mask & flags) == 0u) continue;
                    if (state.simple) {
                        using Owner = void* NFS_THISCALL(void*);
                        using Ask = bool NFS_THISCALL(void*);
                        void* const owner = Slot<Owner>(body, 0x4)(body);
                        if (!Slot<Ask>(owner, 0x28)(owner) &&
                            (At<unsigned>(trigger, 0x10) & 0x8000u) != 0u) continue;
                    }
                    const unsigned step = state.arguments->stepBits;
                    const bool hit = state.simple
                        ? CheckSimpleBody(manager, body, trigger, __builtin_bit_cast(float, step))
                        : CheckRigidBody(manager, body, trigger, __builtin_bit_cast(float, step));
                    if (!hit) continue;
                    unsigned char* const owner = Slot<Process781840KeyFn>(body, 0x4)(body);
                    manager->SubmitForFire(trigger, At<unsigned>(owner, 0x8));
                }
            }
            // This public body home is now the iterator. Callbacks can change
            // it, the cell data pointer and the count before this next step.
            cursor = state.arguments->workWord;
            const auto* live = static_cast<volatile CellList781840*>(&cells);
            const unsigned first = live->words[1];
            const unsigned count = live->words[3];
            cursor += 4u;
            state.arguments->workWord = cursor;
            if (cursor == first + count * 4u) return;
        }
    }
};

unsigned WTriggerManager::ProcessBody(
    WTriggerManager* manager, volatile BodyArguments* arguments, bool simple) {
    static_assert(sizeof(BodyArguments) == 8);
    static_assert(offsetof(BodyArguments, workWord) == 0);
    static_assert(offsetof(BodyArguments, stepBits) == 4);
    ++manager->field_c;
    void* const body = reinterpret_cast<void*>(arguments->workWord);
    const unsigned mask = Slot<Process781840MaskFn>(body, 0x50)(body);
    if (mask == 0u) return 0u;
    float radius;
    if (simple) {
        using Radius = long double NFS_THISCALL(void*);
        const long double wide = Slot<Radius>(body, 0x14)(body);
        radius = NFS_OBJ(rdata_008B5A78, .field_00) > wide
            ? 1.5f : static_cast<float>(wide);
    } else {
        radius = Slot<Process781840RadiusFn>(body, 0x14)(body);
    }
    arguments->workWord = __builtin_bit_cast(unsigned, radius);
    BodyPass state{{{NFS_AT(roadCellArrayTable), 0, 0, 0}},
                   manager, body, mask, arguments, simple, 0};
    // Native arms the list cleanup before Reserve, then disarms before its
    // normal destruction; the common runtime helper releases exactly once.
    platform::RunWithRuntimeCleanup(BodyPass::Run, BodyPass::Release, &state);
    return state.reply;
}

#define BODY_ENTRY(Name, Simple)                                             \
    unsigned __attribute__((naked)) NFS_THISCALL WTriggerManager::Name(        \
        WTriggerManager*, void*, float) {                                    \
        asm volatile("lea 4(%%esp),%%eax\n\tpush %1\n\tpush %%eax\n\t"      \
                     "push %%ecx\n\tcall %P0\n\tadd $12,%%esp\n\tret $8" \
                     :: "i"(&WTriggerManager::ProcessBody), "i"(Simple));    \
    }
BODY_ENTRY(ProcessRigidBody, false)
BODY_ENTRY(ProcessSimpleBody, true)
#undef BODY_ENTRY

}  // namespace nfs::world

NFS_BIND_CODE(0x007669f0, nfs::world::WTriggerManager::CheckRigidBody);
NFS_DIAGNOSTIC_CODE(0x007669f0, nfs::world::WTriggerManager::CheckRigidBody);
NFS_BIND_CODE(0x00781840, nfs::world::WTriggerManager::ProcessRigidBody);
NFS_DIAGNOSTIC_CODE(0x00781840, nfs::world::WTriggerManager::ProcessRigidBody);
NFS_BIND_CODE(0x00781a00, nfs::world::WTriggerManager::ProcessSimpleBody);
NFS_DIAGNOSTIC_CODE(0x00781a00, nfs::world::WTriggerManager::ProcessSimpleBody);
