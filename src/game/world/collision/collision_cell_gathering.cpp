#include "game/array/road_array_tables.h"
#include "game/world/collision/wcollisionmgr.h"
#include "game/world/spatial/wgrid_publication.h"

#include "core/hook.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"
#include <cstddef>

namespace nfs::world {
namespace {
using ReserveCells = void NFS_THISCALL(void*, unsigned);
using CollectCells = void NFS_THISCALL(void*, const void*, void*);
using VisitCells = void NFS_THISCALL(void*, void*, void*, void*, unsigned, unsigned);
using DestroyCells = void NFS_THISCALL(void*);

// These are the four original incoming homes, not copies of C++ formals.
struct __attribute__((may_alias)) GatheringArguments {
    void* volatile sink;
    void* volatile origin;
    volatile unsigned slack;
    volatile unsigned last;
};
static_assert(offsetof(GatheringArguments, origin) == 4);
static_assert(offsetof(GatheringArguments, slack) == 8);
static_assert(offsetof(GatheringArguments, last) == 12);
static_assert(sizeof(GatheringArguments) == 16);

struct CellArray {
    volatile unsigned table;
    volatile unsigned begin;
    volatile unsigned end;
    volatile unsigned capacity;
};
static_assert(sizeof(CellArray) == 16);
struct CornerBox { float lower[4]; float upper[4]; };
static_assert(offsetof(CornerBox, upper) == 16);
static_assert(sizeof(CornerBox) == 32);

}  // namespace

struct WCollisionMgr::CellGathering {
    void* owner;
    GatheringArguments& original;
    CellArray cells;
    CornerBox corners; // Native leaves both fourth words untouched.
    void* origin;
    volatile bool armed = false;

    CellGathering(void* heldOwner, GatheringArguments& input)
        : owner(heldOwner), original(input) {}

    void InitializeCellArray() {
        cells.begin = 0;
        cells.end = 0;
        cells.capacity = 0;
        cells.table = NFS_AT(roadCellArrayTable);
        armed = true; // Native state0 precedes Reserve, including its failure path.
        CodeAt<ReserveCells>(0x0041b250u)(&cells, 0x40u);
    }
    void* BuildSearchSquare() {
        origin = original.origin; // Held after Reserve through the final visit.
        auto* point = static_cast<const float*>(origin);
        void* grid;
        // Native783DB5..DFB: every slack use rereads the genuine third home.
        // Preserve the grid read between the first subtraction and its FST32,
        // upperY before lowerY, operand order, and all four rounding points.
        asm volatile(
            "flds 0(%[point])\n\tfsubs %[slack]\n\t"
            "movl %[global], %[grid]\n\tfstps %[lx]\n\t"
            "flds 8(%[point])\n\tmovl $0, %[uy]\n\tfsubs %[slack]\n\t"
            "movl $0, %[ly]\n\tfstps %[lz]\n\t"
            "flds %[slack]\n\tfadds 0(%[point])\n\tfstps %[ux]\n\t"
            "flds %[slack]\n\tfadds 8(%[point])\n\tfstps %[uz]"
            : [grid] "=&r"(grid), [lx] "=m"(corners.lower[0]),
              [ly] "=m"(corners.lower[1]), [lz] "=m"(corners.lower[2]),
              [ux] "=m"(corners.upper[0]), [uy] "=m"(corners.upper[1]),
              [uz] "=m"(corners.upper[2])
            : [point] "r"(point), [slack] "m"(original.slack),
              [global] "m"(static_cast<WGrid* const volatile&>(
                  PublishedWGrid().activeGrid))
            : "memory", "st");
        return grid;
    }
    void CollectAndVisit() {
        void* grid = BuildSearchSquare();
        CodeAt<CollectCells>(0x007736e0u)(grid, &corners, &cells);
        // These homes remain late, after the collection callback. Native reads
        // last, slack, sink in that order; the origin remains the held pointer.
        unsigned last = original.last;
        unsigned slack = original.slack;
        void* sink = original.sink;
        asm volatile("" : "+r"(last), "+r"(slack), "+r"(sink) : : "memory");
        CodeAt<VisitCells>(0x00783b80u)(owner, &cells, sink, origin, slack, last);
    }
    void ReleaseCellArray() {
        armed = false;
        asm volatile("" ::: "memory");
        CodeAt<DestroyCells>(0x0042cbf0u)(&cells);
    }
    __attribute__((noipa, force_align_arg_pointer))
    static void Run(void* payload) {
        auto& gathering = *static_cast<CellGathering*>(payload);
        gathering.InitializeCellArray();
        gathering.CollectAndVisit();
        gathering.ReleaseCellArray();
    }
    __attribute__((noipa, force_align_arg_pointer))
    static void Unwind(void* payload) {
        auto& gathering = *static_cast<CellGathering*>(payload);
        if (gathering.armed) gathering.ReleaseCellArray();
    }
};

__attribute__((noipa, force_align_arg_pointer))
void WCollisionMgr::GatherBorrowed(void* owner, void* original) {
    asm volatile("" : "+r"(owner) : : "memory");
    CellGathering gathering(owner, *static_cast<GatheringArguments*>(original));
    platform::RunWithRuntimeCleanup(&CellGathering::Run, &CellGathering::Unwind, &gathering);
}

__attribute__((naked)) void NFS_THISCALL
WCollisionMgr::GatherInstancesInSquare(void*, void*, void*, unsigned, unsigned) {
    asm volatile(
        "leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "leal 8(%%esp), %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $16"
        : : "i"(&GatherBorrowed) : "memory");
}
}  // namespace nfs::world

NFS_BIND_CODE(0x00783D70, nfs::world::WCollisionMgr::GatherInstancesInSquare);
NFS_DIAGNOSTIC_CODE(0x00783D70, nfs::world::WCollisionMgr::GatherInstancesInSquare);
