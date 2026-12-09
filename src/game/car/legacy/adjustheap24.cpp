#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep23 {
}  // namespace nfs::sweep23



// AdjustHeap, zPhysics.obj.

// Heap sift-down for 24-byte records from zPhysicsBehaviors.obj.

namespace nfs::car {
namespace {

struct Record676ac0 {
    unsigned words[6];
};

}  // namespace

// 0x00676AC0, 235 bytes. std::_Adjust_heap over 24-byte records with a
// predicate: cdecl, ten stack words (first, hole, bottom, the record by
// value, the predicate), bare `ret`.
//
// The child 2*hole + 2 walks down while below bottom (signed `jl`/`jge`):
// the predicate (cdecl, two pointers, byte answer read by `test al,al`)
// is asked with the child and its left sibling, and a nonzero answer
// takes the sibling; the chosen
// record is copied word by word into the hole, which moves to it. When the
// child lands exactly on bottom, the last record (bottom - 1) fills the
// hole and the hole becomes bottom - 1. The value is then pushed back up
// by 0x0066F7F0 (std::_Push_heap, cdecl, ten words) with first, the hole,
// the starting hole as top, the record and the predicate.
using AdjustHeap676ac0Pred = unsigned char(const Record676ac0* left,
                                           const Record676ac0* right);
using AdjustHeap676ac0PushFn = void(Record676ac0* first, int hole, int top,
                                    Record676ac0 value,
                                    AdjustHeap676ac0Pred* predicate);

void AdjustHeap_676ac0(Record676ac0* first, int hole, int bottom,
                       Record676ac0 value, AdjustHeap676ac0Pred* predicate) {
    const int top = hole;
    int child = 2 * hole + 2;
    while (child < bottom) {
        if (predicate(&first[child], &first[child - 1]) != 0) {
            --child;
        }
        first[hole] = first[child];
        hole = child;
        child = 2 * child + 2;
    }
    if (child == bottom) {
        first[hole] = first[bottom - 1];
        hole = bottom - 1;
    }
    ::nfs::CodeAt<AdjustHeap676ac0PushFn>(0x0066f7f0u)(first, hole, top, value,
                                                 predicate);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00676ac0, nfs::car::AdjustHeap_676ac0);
NFS_DIAGNOSTIC_CODE(0x00676ac0, nfs::car::AdjustHeap_676ac0);
