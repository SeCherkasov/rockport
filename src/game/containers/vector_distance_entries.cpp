#include "game/containers/vector_storage.h"
#include "core/hook.h"

namespace nfs::containers {
template<unsigned Identity, unsigned ElementShift>
struct VectorDistanceEntries {
    static_assert(ElementShift >= 2 && ElementShift <= 4);
    __attribute__((force_align_arg_pointer, noipa, no_icf,
                   optimize("no-optimize-sibling-calls")))
    static unsigned* Accumulate(const void* first, const void* last,
                                 unsigned* destination) {
        // All three original argument words are captured before the accumulator
        // can alias and overwrite any of their incoming stack cells.
        asm volatile("" : "+r"(first), "+r"(last), "+r"(destination) : : "memory");
        return VectorStorage::AccumulateElementCount(
            first, last, destination, ElementShift);
    }
};
}  // namespace nfs::containers

NFS_BIND_CODE(0x00453570, nfs::containers::VectorDistanceEntries<0x00453570u, 4u>::Accumulate);
NFS_DIAGNOSTIC_CODE(0x00453570, nfs::containers::VectorDistanceEntries<0x00453570u, 4u>::Accumulate);
NFS_BIND_CODE(0x004535d0, nfs::containers::VectorDistanceEntries<0x004535d0u, 3u>::Accumulate);
NFS_DIAGNOSTIC_CODE(0x004535d0, nfs::containers::VectorDistanceEntries<0x004535d0u, 3u>::Accumulate);
NFS_BIND_CODE(0x004555c0, nfs::containers::VectorDistanceEntries<0x004555c0u, 4u>::Accumulate);
NFS_DIAGNOSTIC_CODE(0x004555c0, nfs::containers::VectorDistanceEntries<0x004555c0u, 4u>::Accumulate);
NFS_BIND_CODE(0x00455600, nfs::containers::VectorDistanceEntries<0x00455600u, 3u>::Accumulate);
NFS_DIAGNOSTIC_CODE(0x00455600, nfs::containers::VectorDistanceEntries<0x00455600u, 3u>::Accumulate);
NFS_BIND_CODE(0x004b8490, nfs::containers::VectorDistanceEntries<0x004b8490u, 3u>::Accumulate);
NFS_DIAGNOSTIC_CODE(0x004b8490, nfs::containers::VectorDistanceEntries<0x004b8490u, 3u>::Accumulate);
NFS_BIND_CODE(0x004b84c0, nfs::containers::VectorDistanceEntries<0x004b84c0u, 3u>::Accumulate);
NFS_DIAGNOSTIC_CODE(0x004b84c0, nfs::containers::VectorDistanceEntries<0x004b84c0u, 3u>::Accumulate);
NFS_BIND_CODE(0x004c1840, nfs::containers::VectorDistanceEntries<0x004c1840u, 3u>::Accumulate);
NFS_DIAGNOSTIC_CODE(0x004c1840, nfs::containers::VectorDistanceEntries<0x004c1840u, 3u>::Accumulate);
NFS_BIND_CODE(0x004c1860, nfs::containers::VectorDistanceEntries<0x004c1860u, 3u>::Accumulate);
NFS_DIAGNOSTIC_CODE(0x004c1860, nfs::containers::VectorDistanceEntries<0x004c1860u, 3u>::Accumulate);
NFS_BIND_CODE(0x004c1a60, nfs::containers::VectorDistanceEntries<0x004c1a60u, 3u>::Accumulate);
NFS_DIAGNOSTIC_CODE(0x004c1a60, nfs::containers::VectorDistanceEntries<0x004c1a60u, 3u>::Accumulate);
NFS_BIND_CODE(0x004c7350, nfs::containers::VectorDistanceEntries<0x004c7350u, 3u>::Accumulate);
NFS_DIAGNOSTIC_CODE(0x004c7350, nfs::containers::VectorDistanceEntries<0x004c7350u, 3u>::Accumulate);
NFS_BIND_CODE(0x00504ba0, nfs::containers::VectorDistanceEntries<0x00504ba0u, 3u>::Accumulate);
NFS_DIAGNOSTIC_CODE(0x00504ba0, nfs::containers::VectorDistanceEntries<0x00504ba0u, 3u>::Accumulate);
NFS_BIND_CODE(0x005068b0, nfs::containers::VectorDistanceEntries<0x005068b0u, 3u>::Accumulate);
NFS_DIAGNOSTIC_CODE(0x005068b0, nfs::containers::VectorDistanceEntries<0x005068b0u, 3u>::Accumulate);
NFS_BIND_CODE(0x005cdf00, nfs::containers::VectorDistanceEntries<0x005cdf00u, 3u>::Accumulate);
NFS_DIAGNOSTIC_CODE(0x005cdf00, nfs::containers::VectorDistanceEntries<0x005cdf00u, 3u>::Accumulate);
NFS_BIND_CODE(0x005d16f0, nfs::containers::VectorDistanceEntries<0x005d16f0u, 3u>::Accumulate);
NFS_DIAGNOSTIC_CODE(0x005d16f0, nfs::containers::VectorDistanceEntries<0x005d16f0u, 3u>::Accumulate);
NFS_BIND_CODE(0x005d18b0, nfs::containers::VectorDistanceEntries<0x005d18b0u, 3u>::Accumulate);
NFS_DIAGNOSTIC_CODE(0x005d18b0, nfs::containers::VectorDistanceEntries<0x005d18b0u, 3u>::Accumulate);
NFS_BIND_CODE(0x005d18d0, nfs::containers::VectorDistanceEntries<0x005d18d0u, 3u>::Accumulate);
NFS_DIAGNOSTIC_CODE(0x005d18d0, nfs::containers::VectorDistanceEntries<0x005d18d0u, 3u>::Accumulate);
NFS_BIND_CODE(0x005d1950, nfs::containers::VectorDistanceEntries<0x005d1950u, 3u>::Accumulate);
NFS_DIAGNOSTIC_CODE(0x005d1950, nfs::containers::VectorDistanceEntries<0x005d1950u, 3u>::Accumulate);
NFS_BIND_CODE(0x005d36c0, nfs::containers::VectorDistanceEntries<0x005d36c0u, 3u>::Accumulate);
NFS_DIAGNOSTIC_CODE(0x005d36c0, nfs::containers::VectorDistanceEntries<0x005d36c0u, 3u>::Accumulate);
NFS_BIND_CODE(0x005d36e0, nfs::containers::VectorDistanceEntries<0x005d36e0u, 3u>::Accumulate);
NFS_DIAGNOSTIC_CODE(0x005d36e0, nfs::containers::VectorDistanceEntries<0x005d36e0u, 3u>::Accumulate);
NFS_BIND_CODE(0x005d3700, nfs::containers::VectorDistanceEntries<0x005d3700u, 3u>::Accumulate);
NFS_DIAGNOSTIC_CODE(0x005d3700, nfs::containers::VectorDistanceEntries<0x005d3700u, 3u>::Accumulate);
NFS_BIND_CODE(0x0062a320, nfs::containers::VectorDistanceEntries<0x0062a320u, 2u>::Accumulate);
NFS_DIAGNOSTIC_CODE(0x0062a320, nfs::containers::VectorDistanceEntries<0x0062a320u, 2u>::Accumulate);
NFS_BIND_CODE(0x0062a370, nfs::containers::VectorDistanceEntries<0x0062a370u, 2u>::Accumulate);
NFS_DIAGNOSTIC_CODE(0x0062a370, nfs::containers::VectorDistanceEntries<0x0062a370u, 2u>::Accumulate);
NFS_BIND_CODE(0x00637800, nfs::containers::VectorDistanceEntries<0x00637800u, 2u>::Accumulate);
NFS_DIAGNOSTIC_CODE(0x00637800, nfs::containers::VectorDistanceEntries<0x00637800u, 2u>::Accumulate);
NFS_BIND_CODE(0x00637840, nfs::containers::VectorDistanceEntries<0x00637840u, 2u>::Accumulate);
NFS_DIAGNOSTIC_CODE(0x00637840, nfs::containers::VectorDistanceEntries<0x00637840u, 2u>::Accumulate);
NFS_BIND_CODE(0x00676a40, nfs::containers::VectorDistanceEntries<0x00676a40u, 3u>::Accumulate);
NFS_DIAGNOSTIC_CODE(0x00676a40, nfs::containers::VectorDistanceEntries<0x00676a40u, 3u>::Accumulate);
NFS_BIND_CODE(0x0067b040, nfs::containers::VectorDistanceEntries<0x0067b040u, 3u>::Accumulate);
NFS_DIAGNOSTIC_CODE(0x0067b040, nfs::containers::VectorDistanceEntries<0x0067b040u, 3u>::Accumulate);
NFS_BIND_CODE(0x006f0a70, nfs::containers::VectorDistanceEntries<0x006f0a70u, 4u>::Accumulate);
NFS_DIAGNOSTIC_CODE(0x006f0a70, nfs::containers::VectorDistanceEntries<0x006f0a70u, 4u>::Accumulate);
NFS_BIND_CODE(0x006f0a90, nfs::containers::VectorDistanceEntries<0x006f0a90u, 2u>::Accumulate);
NFS_DIAGNOSTIC_CODE(0x006f0a90, nfs::containers::VectorDistanceEntries<0x006f0a90u, 2u>::Accumulate);
NFS_BIND_CODE(0x006f42e0, nfs::containers::VectorDistanceEntries<0x006f42e0u, 4u>::Accumulate);
NFS_DIAGNOSTIC_CODE(0x006f42e0, nfs::containers::VectorDistanceEntries<0x006f42e0u, 4u>::Accumulate);
NFS_BIND_CODE(0x006f4300, nfs::containers::VectorDistanceEntries<0x006f4300u, 2u>::Accumulate);
NFS_DIAGNOSTIC_CODE(0x006f4300, nfs::containers::VectorDistanceEntries<0x006f4300u, 2u>::Accumulate);
NFS_BIND_CODE(0x0040fa20, nfs::containers::VectorDistanceEntries<0x004535d0u, 3u>::Accumulate);
NFS_DIAGNOSTIC_CODE(0x0040fa20, nfs::containers::VectorDistanceEntries<0x004535d0u, 3u>::Accumulate);
NFS_BIND_CODE(0x0041e180, nfs::containers::VectorDistanceEntries<0x004535d0u, 3u>::Accumulate);
NFS_DIAGNOSTIC_CODE(0x0041e180, nfs::containers::VectorDistanceEntries<0x004535d0u, 3u>::Accumulate);
NFS_BIND_CODE(0x0041e690, nfs::containers::VectorDistanceEntries<0x004535d0u, 3u>::Accumulate);
NFS_DIAGNOSTIC_CODE(0x0041e690, nfs::containers::VectorDistanceEntries<0x004535d0u, 3u>::Accumulate);
NFS_BIND_CODE(0x00425dd0, nfs::containers::VectorDistanceEntries<0x004535d0u, 3u>::Accumulate);
NFS_DIAGNOSTIC_CODE(0x00425dd0, nfs::containers::VectorDistanceEntries<0x004535d0u, 3u>::Accumulate);
