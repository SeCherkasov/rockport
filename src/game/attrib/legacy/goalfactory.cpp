#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/legacy/goalfactory.h"
#include "game/ai/pursuit/box_in_formation.h"
#include "game/memory/legacy/memory.h"

#include <cstdint>

// 0x00440330, 412 bytes, thiscall, `ret 0x4` -- `this` in ecx (`mov esi,ecx`
// at 0x00440347) and one stack word handed on to whichever constructor runs.
// Two callers, 0x00442D00 and 0x00443BA0; neither reads eax.
//
// One goal object lives at +0xC8 and one word at +0x108 says which kind it
// should be. The body throws the old one away and builds the new one.
//
// The throw-away at 0x00440357 is vtable slot zero with a one -- MSVC's scalar
// deleting destructor, that is a delete. It runs before the kind is even
// looked at, so an unknown kind leaves the field pointing at freed memory:
// 0x00440363 jumps straight to the epilogue without touching +0xC8. That is
// the original's order and it is kept.
//
// The kinds are one to seven. `dec eax` then `cmp eax,6`/`ja` at 0x0044035F
// makes zero wrap to 0xFFFFFFFF and fall out with everything else, so only
// those seven reach the table at 0x004404CC. Read from the image, the table
// is 0x440370, 0x4403A3, 0x4403DA, 0x440411, 0x440459, 0x44042D, 0x440485 --
// note that kinds five and six are not in address order, and that kind four
// falls into kind five's constructor by the `jmp 0x440473` at 0x0044042B.
//
// Every arm allocates from the small-block pool at 0x00925B30 directly rather
// than through the current allocator -- `mov ecx,0x925b30` is written out in
// each of them -- with a null tag. Sizes are 0x20 except the two that also
// take the sub-object at +0x48, which are 0x28. A refused allocation leaves
// +0xC8 null (0x004404B1) instead of skipping the write.
//
// The seven state words written at 0x00440384, 0x004403B7 and their siblings
// belong to the MSVC exception frame -- the `push -1`, the scope table at
// 0x008696C9 and the fs:0 link -- and are not reproduced: their one job is to
// take a half-built object apart on a throw this build cannot produce.

namespace nfs::attrib {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

void** VtableOf(void* self) { return *reinterpret_cast<void***>(self); }

// MSVC's scalar deleting destructor: vtable slot zero, thiscall, one word.
using DeleteFn = void NFS_THISCALL(void* self, int flags);

// The seven constructors. All thiscall, all `ret` their own arguments, all
// answering the object they were given.
using MakeOneFn = void* NFS_THISCALL(void* self, void* context);
using MakeWordFn = void* NFS_THISCALL(void* self, unsigned context);
using MakeTwoFn = void* NFS_THISCALL(void* self, void* context,
                                     void* provider);

}  // namespace

void NFS_THISCALL RemakeGoalByKind_440330(void* self, void* context) {
    void* const previous = At<void*>(self, 0xc8);
    if (previous != nullptr) {
        reinterpret_cast<DeleteFn*>(VtableOf(previous)[0])(previous, 1);
    }

    void* const provider = &At<unsigned char>(self, 0x48);
    void* made = nullptr;

    switch (At<unsigned>(self, 0x108)) {
        case 1: {
            // 0x0043FE90, ours since attrib/pitformation.cpp.
            void* const block = ::nfs::memory::PoolAlloc(0x20u, nullptr);
            if (block == nullptr) {
                break;
            }
            made = ::nfs::Named<MakeOneFn>(&::nfs::attrib::PitFormation_PitFormation)(block, context);
            break;
        }
        case 2: {
            // BoxInFormation owns its attribute setup and four formation points.
            void* const block = ::nfs::memory::PoolAlloc(0x28u, nullptr);
            if (block == nullptr) {
                break;
            }
            made = ::nfs::ai::BoxInFormation::Construct(
                static_cast<::nfs::ai::BoxInFormation*>(block), context, provider);
            break;
        }
        case 3: {
            // 0x0043F520, ours since attrib/ramgoal.cpp.
            void* const block = ::nfs::memory::PoolAlloc(0x28u, nullptr);
            if (block == nullptr) {
                break;
            }
            made = ::nfs::Named<MakeTwoFn>(&::nfs::attrib::RollingBlockFormation_RollingBlockFormation)(block, context,
                                                         provider);
            break;
        }
        case 4:
        case 5: {
            // 0x0043F770, ours since attrib/followformationfollow.cpp. Kind
            // four jumps into kind five's tail at 0x0044042B and shares the
            // constructor.
            void* const block = ::nfs::memory::PoolAlloc(0x20u, nullptr);
            if (block == nullptr) {
                break;
            }
            made = ::nfs::Named<MakeWordFn>(
                &::nfs::attrib::FollowFormation_FollowFormation)(
                block, static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(context)));
            break;
        }
        case 6: {
            // 0x00440050, ours since attrib/herdformationherd.cpp.
            void* const block = ::nfs::memory::PoolAlloc(0x20u, nullptr);
            if (block == nullptr) {
                break;
            }
            made = ::nfs::Named<MakeWordFn>(
                &::nfs::attrib::HerdFormation_HerdFormation)(
                block, static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(context)));
            break;
        }
        case 7: {
            // 0x0043FB00, ours since attrib/staggerfollowformation.cpp.
            void* const block = ::nfs::memory::PoolAlloc(0x20u, nullptr);
            if (block == nullptr) {
                break;
            }
            made = ::nfs::Named<MakeWordFn>(
                &::nfs::attrib::StaggerFollowFormation_StaggerFollowFormation)(
                block, static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(context)));
            break;
        }
        default:
            // 0x00440363: the field keeps the pointer just deleted.
            return;
    }

    At<void*>(self, 0xc8) = made;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00440330, nfs::attrib::RemakeGoalByKind_440330);
NFS_DIAGNOSTIC_CODE(0x00440330, nfs::attrib::RemakeGoalByKind_440330);
