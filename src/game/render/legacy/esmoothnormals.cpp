#include "game/memory/runtime_memory.h"
#include "core/hook.h"
#include "core/original.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::render {
void NFS_THISCALL AverageKeyedDirections_4fbb20(void* self, void** items, int count);
}  // namespace nfs::render
namespace nfs::time {
}  // namespace nfs::time



// eSmoothNormals, zEcstasy.obj.

// 0x004FBD30 -- merge the runs of several lists into one ordered array and
// hand that array back to every list that took part. Its only caller is
// 0x004FB840.
//
// cdecl, two arguments, bare `ret` (four of them): nothing is taken off the
// stack by the body and both arguments are read out of the incoming frame at
// [esp+0x20] and [esp+0x24]. The answer is 1 when the merge ran or the count
// was nought, and 0 when there is no array or the count is negative.
//
// A list entry carries its run at +0x84, and a run carries the element count
// as a signed word at +0x08 and the elements themselves through the pointer at
// +0x00, eight bytes apiece. The order is by the first word of an element,
// compared unsigned (`cmp ecx,[edx]; jae`).
//
// Two blocks come out of 0x00652AD0 -- a thunk onto the C allocator -- and go
// back to 0x00652B00. The first holds one cursor per list and the second the
// merged elements; the merge is the plain k-way pass, one element a turn, each
// turn picking the smallest element standing under any cursor and stepping
// that cursor. A list whose entry is missing, or whose entry has no run, is
// struck out of the array in the counting pass and takes no part.
//
// 0x0045CE40 Timer_Read is called between the two allocations and its answer
// goes nowhere. The call is kept because the original makes it.

namespace nfs::render {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x00652AD0 and 0x00652B00 -- five-byte thunks onto the C allocator and its
// free; cdecl, one argument.
using FreeFn = void* (void* block);
// 0x0045CE40 Timer_Read -- cdecl, no arguments, bare `ret`.
using TimeFn = int();
// 0x004FBB20 -- thiscall, two stack arguments, `ret 0x8`.
using FeedFn = void NFS_THISCALL(void* self, void** merged, int count);

}  // namespace

int eSmoothNormals(void** lists, int count) {
    if (lists == nullptr) {
        return 0;
    }
    if (count < 0) {
        return 0;
    }
    if (count == 0) {
        return 1;
    }

    int* const cursors = static_cast<int*>(::nfs::memory::runtime::Allocate(
        static_cast<unsigned>(count) * 4u));

    int total = 0;
    for (int index = 0; index < count; ++index) {
        void* const entry = lists[index];
        void* const run = (entry != nullptr) ? At<void*>(entry, 0x84) : nullptr;
        if (run == nullptr) {
            lists[index] = nullptr;
        } else {
            total += At<short>(run, 0x08);
        }
        cursors[index] = 0;
    }

    ::nfs::CodeAt<TimeFn>(0x0045ce40u)();

    void** const merged = static_cast<void**>(::nfs::memory::runtime::Allocate(
        static_cast<unsigned>(total) * 4u));

    int out = 0;
    for (int left = total; left > 0; --left) {
        void* best = nullptr;
        int bestIndex = 0;
        for (int index = 0; index < count; ++index) {
            void* const entry = lists[index];
            if (entry == nullptr) {
                continue;
            }
            void* const run = At<void*>(entry, 0x84);
            const int at = cursors[index];
            if (at >= At<short>(run, 0x08)) {
                continue;
            }
            void* const candidate =
                static_cast<unsigned char*>(At<void*>(run, 0x00)) + at * 8;
            if (best == nullptr ||
                At<unsigned>(candidate, 0x00) < At<unsigned>(best, 0x00)) {
                best = candidate;
                bestIndex = index;
            }
        }
        if (best == nullptr) {
            continue;
        }
        merged[out] = best;
        ++out;
        ++cursors[bestIndex];
    }

    for (int index = 0; index < count; ++index) {
        void* const entry = lists[index];
        if (entry != nullptr) {
            ::nfs::Named<FeedFn>(&::nfs::render::AverageKeyedDirections_4fbb20)(entry, merged, out);
        }
    }

    ::nfs::memory::runtime::Release(cursors);
    ::nfs::memory::runtime::Release(merged);
    return 1;
}

}  // namespace nfs::render

NFS_BIND_CODE(0x004fbd30, nfs::render::eSmoothNormals);
NFS_DIAGNOSTIC_CODE(0x004fbd30, nfs::render::eSmoothNormals);
