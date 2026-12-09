#include "game/runtime/flow/manager.h"
#include "game/world/scenery/screen_effect_views.h"
#include "game/render/scene/render_frame_stamp.h"
#include "game/world/scenery/visible_section_directory.h"
#include "game/world/streaming/track_streaming_prediction.h"
#include "game/world/streaming/track_streamer_memory_budget.h"
#include "game/world/streaming/track_streamer_sections.h"
#include "game/memory/runtime_memory.h"
#include "game/file/archives/chunk_loader.h"
#include "core/field.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/memory/allocation/heap.h"
#include "game/string/string.h"
#include "game/world/roads/trackstreamer.h"
#include "game/world/roads/trackstreamerqueuesafety.h"
#include "game/world/legacy/visiblesectionmanager.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"
#include <cstdlib>

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
void RenderVisibleSectionBoundary(void* outline, void* owner);
}  // namespace nfs::world


// The run from 0x0072B9C0 to 0x0072E0B0: the bookkeeping around the streamer's
// region tables. Nothing here is a subsystem of its own. What holds the run
// together is the handful of structures every body touches -- the six-byte
// records of the table behind the pointer at 0x009A3A64, the circular lists
// whose sentinels are the words at 0x009AB24C, 0x009A3B30, 0x009AA4D0 and
// 0x009AA380, the pool handles at 0x009A3AC4 and 0x009A3AC8, and the array of
// live requests at this+0x2C4 with its count at this+0x2C0. Each body is read
// off the disassembler on its own; three of them (0x0072BB80, 0x0072BC00 and
// 0x0072BC20) are not called by name at all but stored as a callback triple by
// 0x0072D670, which is why they are plain cdecl and why they hand their
// callee's answer straight back.
//
// Where the far side is already ours it is called by name and the declaration
// below is the definition's head, copied word for word, so that a convention
// drifting apart between the two links is a build error rather than a wrong
// call. Where the far side is still the game's, the address is used through
// OriginalAt with the convention read out of its prologue.
//
// The original calls allocation aliases at 0x00652AC0 and 0x00652B00.
// Here the allocation code uses their targets directly.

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

// The three-element sorting network the median builders are made of: the
// middle against the first, the last against the middle, the middle against
// the first again. The original writes all three compares out unconditionally
// rather than nesting the third inside the second.
inline void SortThree(int* first, int* middle, int* last) {
    if (*middle < *first) {
        const int carry = *first;
        *first = *middle;
        *middle = carry;
    }
    if (*last < *middle) {
        const int carry = *middle;
        *middle = *last;
        *last = carry;
    }
    if (*middle < *first) {
        const int carry = *first;
        *first = *middle;
        *middle = carry;
    }
}

}  // namespace

// ---------------------------------------------------------------------------
// The request queue: a table of regions at this+0x00 with a count at this+0x04
// and a stride of 0x5C, an array of live request pointers at this+0x2C4 with
// its count at this+0x2C0, and the reader object at this+0x844.
// ---------------------------------------------------------------------------


// Follow the frame counter, one behind: when the mode at 0x00925E90 is six and
// the recorded frame is not the one before the current, the far side is told
// about it and the recorded frame catches up.
void TickSFX() {
    if (Global<int>(NFS_AT(publishedGameFlow, __builtin_offsetof(::nfs::game::GameFlowManager, state))) != 6) {
        return;
    }
    if (Global<int>(NFS_AT(bss_009AE358)) != __builtin_bit_cast(int, ::nfs::render::RenderFrameStamp()) - 1) {
        ::nfs::world::ScreenEffectViews::Update();
    }
    Global<int>(NFS_AT(bss_009AE358)) = __builtin_bit_cast(int, ::nfs::render::RenderFrameStamp());
}

// ---------------------------------------------------------------------------
// The rest of the run.
// ---------------------------------------------------------------------------

// The pivot picker of the sort: over forty elements it is the median of the
// three medians a step apart, under that the plain median of first, middle and
// last. The step is an eighth of one past the count, rounded toward zero.
void PickMedian_72d2b0(int* first, int* middle, int* last) {
    const int count = static_cast<int>(last - first);
    if (count > 0x28) {
        const int step = (count + 1) / 8;
        SortThree(first, first + step, first + 2 * step);
        SortThree(middle - step, middle, middle + step);
        SortThree(last - 2 * step, last - step, last);
        SortThree(first + step, middle, last - step);
        return;
    }
    SortThree(first, middle, last);
}

// Tell the far side about the region the item's point at +0x40 falls in, but
// only while both switches at 0x009A3A50 and 0x009A3A6C are on.
void RenderVisibleZones(void* item) {
    if (NFS_OBJ(bss_009A3A50) == 0) {
        return;
    }
    if (Global<unsigned>(NFS_AT(bss_009A3A6C)) == 0) {
        return;
    }
    void* const region = FindVisibleSectionRegion(
        &::nfs::world::VisibleSectionManager::Shared(),
        reinterpret_cast<const float*>(
            static_cast<unsigned char*>(At<void*>(item, 0x40)) + 0x40));
    if (region == nullptr) {
        return;
    }
    ::nfs::Named<void(void*, void*)>(&::nfs::world::RenderVisibleSectionBoundary)(At<void*>(region, 0x8), item);
}

// 0x0072D9C0 opens an SEH frame of its own (`mov eax,fs:0x0` and the push of
// 0x00880604 onto the chain); it is replaced in world/initpool.cpp.
//
// Nine more addresses of this run -- 0x0072BC50, 0x0072BF00, 0x0072C2B0,
// 0x0072C660, 0x0072D040, 0x0072D080, 0x0072D3D0, 0x0072D470 and
// 0x0072D5A0 -- were once held back because our own code reached them
// through OriginalAt. All nine are replaced now, each in a file of its own
// under world/, stl/ and net/clan.cpp, and none is reached through
// OriginalAt any more.

}  // namespace nfs::world

NFS_BIND_CODE(0x0072cc50, nfs::world::TickSFX);
NFS_DIAGNOSTIC_CODE(0x0072cc50, nfs::world::TickSFX);
// The body for 0x0072d2b0 stays, but no hook goes on it: src/game/world/legacy/controller.cpp
// reaches that address by value, and a jump in its first byte
// would send those calls back into us instead of the original.
NFS_BIND_CODE(0x0072dfb0, nfs::world::RenderVisibleZones);
NFS_DIAGNOSTIC_CODE(0x0072dfb0, nfs::world::RenderVisibleZones);
