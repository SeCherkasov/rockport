#include "game/array/road_array_tables.h"
#include "game/containers/word_range.h"
#include "game/world/spatial/wgrid_publication.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/world/triggers/wtriggermanager.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
void NFS_THISCALL CollectCellsInBox_7736e0(void* self, const float* corners, void* sink);
}  // namespace nfs::world



// 0x00784C50, 555 bytes, thiscall with `ret 0xC`: the trigger manager in ecx
// and three stack words -- a point, a radius and the vector the answer goes
// into. The map at config/SPEED_EXE_1_3 calls it
// WTriggerManager::GetIntersectingTriggers, its object is zWorld2.obj, and its
// one caller is 0x004FA1A0.
//
// It walks the world grid's cells over the square around the point, and for
// every trigger those cells hold, keeps the ones whose own circle meets the
// circle asked about. Only x and z are looked at: the y of both corners is
// written nought and the height of neither circle is read.
//
// Six of its callees are already ours, so every call here is by address:
//
//   0x0041B250  array/grow.cpp, Reserve(array, room)
//   0x007736E0  world/cellbox.cpp, CollectCellsInBox(grid, corners, sink)
//   0x0077A740  world/bisslotpoolfull.cpp, WGridNode::iterator::GetIndPtr
//   0x00772920  containers/word_range.cpp, FillWords(dest, count, value)
//   0x0077F670  stl/vectorinsert.cpp, InsertN<Ops_77f670>
//   0x0042CBF0  array/destroy.cpp, Destroy(array)
//
// Five readings are worth setting down, because each of them looks like
// something else in the listing:
//
//   0x00784C6F  `inc WORD PTR [edi+0xc]` is not a reference count. It is the
//               stamp this pass is marked with: a trigger sits in every cell
//               it overlaps, and its own `+0x1C` carries the stamp of the last
//               pass that took it. Equal means it has already been answered.
//
//   0x00784C83  the array of cell indices is a local, and the frame slots it
//               lives in are reused for the grid iterator once the cells have
//               been collected: 0x00784CB4 writes a corner where 0x00784D21
//               later writes the iterator's first word.
//
//   0x00784DBD  `test ah,0x41` with `jne`. The mask takes C3 and C0, and both
//               are clear on one outcome only -- "greater" -- so the branch
//               that is NOT taken is the strictly greater one. An unordered
//               compare sets both and is skipped, which is what `>` does in
//               C++ on a NaN as well, so the test is written plainly.
//
//   0x00784DEE  `mov BYTE PTR [esp+0x64],bl` writes into the slot the third
//               argument arrived in, and `mov ecx,[esp+0x64]` reads the whole
//               word back. That is MSVC building an empty allocator object on
//               top of a dead argument: the slot is dead because the loop's
//               back edge is 0x00784D07 and the argument was taken into esi at
//               0x00784D03, above it. The two words the original pushes for
//               0x00772920 past the third are that object and the vector, and
//               the body reads neither, so they are not written here.
//
//   0x00784DC9  the same trick one slot lower: the trigger is parked in the
//               slot the first argument arrived in, which is dead for the same
//               reason -- the point itself rides in ebp for the whole body.
//
// The MSVC exception frame (scope table 0x00882148, the fs:0 link and the try
// level at [E+0x50]) is not reproduced; this module is built -fno-exceptions.

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

long double Wide(float value) { return value; }

// 0x0041B250, ours: array/grow.cpp.
using ReserveFn = void NFS_THISCALL(void* array, unsigned room);
// 0x0042CBF0, ours: array/destroy.cpp.
using DestroyFn = void NFS_THISCALL(void* array);
// 0x007736E0, ours: world/cellbox.cpp. The corners are two points four floats
// apart.
using CellsFn = void NFS_THISCALL(void* grid, const float* corners,
                                  void* sink);
// 0x0077A740, ours: world/bisslotpoolfull.cpp. One step of the iterator; it
// answers
// the element it had before the step, and nought when it is spent.
using StepFn = void** NFS_THISCALL(void* iterator);
// 0x0077F670, ours: stl/vectorinsert.cpp.
using InsertFn = void NFS_THISCALL(void* self, void** where, unsigned count,
                                   void* const* value);

constexpr auto kArrayVtable = NFS_DATA_LOCATION(roadCellArrayTable);

// The cell iterator the original builds in its frame, 0x00784D1B..0x00784D63.
// The fields are the ones 0x0077A740 reads; the names say where they live.
struct Walk {
    void* sentinel;   // +0x00, the word a node's +0x0C is matched against
    void* node;       // +0x04
    int left;         // +0x08
    void** cursor;    // +0x0C
    unsigned char alive;   // +0x10
    unsigned char walking; // +0x11
    unsigned char pad[2];
    void* place;      // +0x14
};

__attribute__((always_inline)) inline void OpenWalk(Walk* walk,
                                                   void* node) {
    walk->sentinel = reinterpret_cast<void*>(1u);
    walk->node = node;
    walk->left = At<unsigned char>(node, 0x9);
    walk->cursor = nullptr;
    walk->alive = 0u;
    walk->walking = 0u;
    walk->place = nullptr;
    if (walk->left > 0) {
        walk->cursor = reinterpret_cast<void**>(
            static_cast<unsigned char*>(node) + 0x14 +
            At<unsigned short>(node, 0xe));
        walk->alive = 1u;
    }
    void* const outer = At<void*>(node, 0x0);
    if (outer != nullptr) {
        walk->place = At<void*>(At<void*>(outer, 0x4), 0x0);
        walk->alive = 1u;
    }
}

}  // namespace

void NFS_THISCALL WTriggerManager_GetIntersectingTriggers(void* self,
                                                          const float* point,
                                                          float radius,
                                                          void* answer) {
    auto* const wTriggerManager = static_cast<::nfs::world::WTriggerManager*>(self);
    const unsigned short stamp =
        static_cast<unsigned short>(wTriggerManager->field_c + 1u);
    wTriggerManager->field_c = stamp;

    // The local array of cell indices: its table, its words, its room and its
    // count, and room for sixty-four before the first cell is taken.
    unsigned cells[4];
    At<unsigned>(cells, 0x0) = NFS_LOCATION_ADDRESS(kArrayVtable);
    // The table word is cleared here and read back as `const int*` below,
    // after 0x007736E0 has filled it; a plain store would be two types at one
    // place and strict aliasing lets -O3 keep the older of them.
    ::nfs::StoreWord(cells, 0x4u, static_cast<const int*>(nullptr));
    At<unsigned>(cells, 0x8) = 0u;
    At<unsigned>(cells, 0xc) = 0u;
    ::nfs::CodeAt<ReserveFn>(0x0041b250u)(cells, 0x40u);

    void* const grid = ::nfs::world::PublishedWGrid().activeGrid;

    float corners[8];
    corners[0] = point[0] - radius;
    corners[1] = 0.0f;
    corners[2] = point[2] - radius;
    corners[4] = radius + point[0];
    corners[5] = 0.0f;
    corners[6] = radius + point[2];
    ::nfs::Named<CellsFn>(&::nfs::world::CollectCellsInBox_7736e0)(grid, corners, cells);

    const int* const first = At<const int*>(cells, 0x4);
    const int* const last = first + At<unsigned>(cells, 0xc);
    for (const int* taken = first; taken != last; ++taken) {
        void* const node = At<void**>(grid, 0x20)[*taken];
        if (node == nullptr) {
            continue;
        }

        Walk walk;
        OpenWalk(&walk, node);

        for (void** held = ::nfs::CodeAt<StepFn>(0x0077a740u)(&walk);
             held != nullptr;
             held = ::nfs::CodeAt<StepFn>(0x0077a740u)(&walk)) {
            void* const trigger = *held;
            if (At<unsigned short>(trigger, 0x1c) == stamp) {
                continue;
            }
            At<unsigned short>(trigger, 0x1c) = stamp;

            const long double dx = Wide(point[0]) - At<float>(trigger, 0x30);
            const long double dz = Wide(point[2]) - At<float>(trigger, 0x38);
            const long double reach = Wide(radius) + At<float>(trigger, 0x3c);
            if (!(reach * reach > dz * dz + dx * dx)) {
                continue;
            }

            void* kept = trigger;
            void** const begin = At<void**>(answer, 0x4);
            void** const end = At<void**>(answer, 0x8);
            const unsigned held_now =
                begin != nullptr ? static_cast<unsigned>(end - begin) : 0u;
            const unsigned room =
                begin != nullptr
                    ? static_cast<unsigned>(At<void**>(answer, 0xc) - begin)
                    : 0u;
            if (begin != nullptr && held_now < room) {
                ::nfs::containers::FillWords(
                    reinterpret_cast<unsigned*>(end), 1u,
                    reinterpret_cast<const unsigned*>(&kept));
                At<void**>(answer, 0x8) = end + 1;
            } else {
                ::nfs::CodeAt<InsertFn>(0x0077f670u)(answer, end, 1u, &kept);
            }
        }
    }

    ::nfs::CodeAt<DestroyFn>(0x0042cbf0u)(cells);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00784c50, nfs::world::WTriggerManager_GetIntersectingTriggers);
NFS_DIAGNOSTIC_CODE(0x00784c50, nfs::world::WTriggerManager_GetIntersectingTriggers);
