#include "game/containers/word_range.h"
#include "core/hook.h"

namespace nfs::containers {

template<unsigned Identity>
void* MoveWordsForwardNative(const void* first, const void* last, void* destination)
    __attribute__((no_icf, force_align_arg_pointer,
                   optimize("no-optimize-sibling-calls")));

template<unsigned Identity>
void* MoveWordsForwardNative(const void* first, const void* last, void* destination) {
    return MoveWordsForward(first, last, destination);
}

}  // namespace nfs::containers

NFS_BIND_CODE(0x004b7fa0, nfs::containers::MoveWordsForwardNative<0x004b7fa0>);
NFS_DIAGNOSTIC_CODE(0x004b7fa0, nfs::containers::MoveWordsForwardNative<0x004b7fa0>);
NFS_BIND_CODE(0x004c1200, nfs::containers::MoveWordsForwardNative<0x004c1200>);
NFS_DIAGNOSTIC_CODE(0x004c1200, nfs::containers::MoveWordsForwardNative<0x004c1200>);
NFS_BIND_CODE(0x00579320, nfs::containers::MoveWordsForwardNative<0x00579320>);
NFS_DIAGNOSTIC_CODE(0x00579320, nfs::containers::MoveWordsForwardNative<0x00579320>);
NFS_BIND_CODE(0x0058b9c0, nfs::containers::MoveWordsForwardNative<0x0058b9c0>);
NFS_DIAGNOSTIC_CODE(0x0058b9c0, nfs::containers::MoveWordsForwardNative<0x0058b9c0>);
NFS_BIND_CODE(0x005e1de0, nfs::containers::MoveWordsForwardNative<0x005e1de0>);
NFS_DIAGNOSTIC_CODE(0x005e1de0, nfs::containers::MoveWordsForwardNative<0x005e1de0>);
NFS_BIND_CODE(0x005e1e20, nfs::containers::MoveWordsForwardNative<0x005e1e20>);
NFS_DIAGNOSTIC_CODE(0x005e1e20, nfs::containers::MoveWordsForwardNative<0x005e1e20>);
NFS_BIND_CODE(0x005e7870, nfs::containers::MoveWordsForwardNative<0x005e7870>);
NFS_DIAGNOSTIC_CODE(0x005e7870, nfs::containers::MoveWordsForwardNative<0x005e7870>);
NFS_BIND_CODE(0x005e78a0, nfs::containers::MoveWordsForwardNative<0x005e78a0>);
NFS_DIAGNOSTIC_CODE(0x005e78a0, nfs::containers::MoveWordsForwardNative<0x005e78a0>);
NFS_BIND_CODE(0x00609d50, nfs::containers::MoveWordsForwardNative<0x00609d50>);
NFS_DIAGNOSTIC_CODE(0x00609d50, nfs::containers::MoveWordsForwardNative<0x00609d50>);
NFS_BIND_CODE(0x0060cf40, nfs::containers::MoveWordsForwardNative<0x0060cf40>);
NFS_DIAGNOSTIC_CODE(0x0060cf40, nfs::containers::MoveWordsForwardNative<0x0060cf40>);
NFS_BIND_CODE(0x006ec0d0, nfs::containers::MoveWordsForwardNative<0x006ec0d0>);
NFS_DIAGNOSTIC_CODE(0x006ec0d0, nfs::containers::MoveWordsForwardNative<0x006ec0d0>);
NFS_BIND_CODE(0x006ec110, nfs::containers::MoveWordsForwardNative<0x006ec110>);
NFS_DIAGNOSTIC_CODE(0x006ec110, nfs::containers::MoveWordsForwardNative<0x006ec110>);
NFS_BIND_CODE(0x006f03b0, nfs::containers::MoveWordsForwardNative<0x006f03b0>);
NFS_DIAGNOSTIC_CODE(0x006f03b0, nfs::containers::MoveWordsForwardNative<0x006f03b0>);
NFS_BIND_CODE(0x006f03e0, nfs::containers::MoveWordsForwardNative<0x006f03e0>);
NFS_DIAGNOSTIC_CODE(0x006f03e0, nfs::containers::MoveWordsForwardNative<0x006f03e0>);
NFS_BIND_CODE(0x007037d0, nfs::containers::MoveWordsForwardNative<0x007037d0>);
NFS_DIAGNOSTIC_CODE(0x007037d0, nfs::containers::MoveWordsForwardNative<0x007037d0>);
NFS_BIND_CODE(0x00703800, nfs::containers::MoveWordsForwardNative<0x00703800>);
NFS_DIAGNOSTIC_CODE(0x00703800, nfs::containers::MoveWordsForwardNative<0x00703800>);
NFS_BIND_CODE(0x00703840, nfs::containers::MoveWordsForwardNative<0x00703840>);
NFS_DIAGNOSTIC_CODE(0x00703840, nfs::containers::MoveWordsForwardNative<0x00703840>);
NFS_BIND_CODE(0x00703880, nfs::containers::MoveWordsForwardNative<0x00703880>);
NFS_DIAGNOSTIC_CODE(0x00703880, nfs::containers::MoveWordsForwardNative<0x00703880>);
NFS_BIND_CODE(0x00703900, nfs::containers::MoveWordsForwardNative<0x00703900>);
NFS_DIAGNOSTIC_CODE(0x00703900, nfs::containers::MoveWordsForwardNative<0x00703900>);
NFS_BIND_CODE(0x00706840, nfs::containers::MoveWordsForwardNative<0x00706840>);
NFS_DIAGNOSTIC_CODE(0x00706840, nfs::containers::MoveWordsForwardNative<0x00706840>);
NFS_BIND_CODE(0x00706870, nfs::containers::MoveWordsForwardNative<0x00706870>);
NFS_DIAGNOSTIC_CODE(0x00706870, nfs::containers::MoveWordsForwardNative<0x00706870>);
NFS_BIND_CODE(0x007068a0, nfs::containers::MoveWordsForwardNative<0x007068a0>);
NFS_DIAGNOSTIC_CODE(0x007068a0, nfs::containers::MoveWordsForwardNative<0x007068a0>);
NFS_BIND_CODE(0x007068d0, nfs::containers::MoveWordsForwardNative<0x007068d0>);
NFS_DIAGNOSTIC_CODE(0x007068d0, nfs::containers::MoveWordsForwardNative<0x007068d0>);
NFS_BIND_CODE(0x00706940, nfs::containers::MoveWordsForwardNative<0x00706940>);
NFS_DIAGNOSTIC_CODE(0x00706940, nfs::containers::MoveWordsForwardNative<0x00706940>);
NFS_BIND_CODE(0x0076bf10, nfs::containers::MoveWordsForwardNative<0x0076bf10>);
NFS_DIAGNOSTIC_CODE(0x0076bf10, nfs::containers::MoveWordsForwardNative<0x0076bf10>);
NFS_BIND_CODE(0x0076bf70, nfs::containers::MoveWordsForwardNative<0x0076bf70>);
NFS_DIAGNOSTIC_CODE(0x0076bf70, nfs::containers::MoveWordsForwardNative<0x0076bf70>);
NFS_BIND_CODE(0x00772470, nfs::containers::MoveWordsForwardNative<0x00772470>);
NFS_DIAGNOSTIC_CODE(0x00772470, nfs::containers::MoveWordsForwardNative<0x00772470>);
NFS_BIND_CODE(0x007724d0, nfs::containers::MoveWordsForwardNative<0x007724d0>);
NFS_DIAGNOSTIC_CODE(0x007724d0, nfs::containers::MoveWordsForwardNative<0x007724d0>);
