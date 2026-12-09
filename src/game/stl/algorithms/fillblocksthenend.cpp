#include "core/hook.h"
#include "game/stl/algorithms/fillrecords.h"
#include "core/original.h"

// Shapes, seventeenth file of them. Fourteen of the functions reached from here
// we have already restored; those are called by name, because their first five
// bytes hold our own jump now and an OriginalAt on one of them would arrive back
// in this module instead of in the game. Every declaration below is its
// definition's own, copied word for word, so a signature that drifts is a
// compiler error here rather than a silent one during a race.
//
// The freeing calls go to 0x007c7250 and not to 0x00652b00: the latter is a
// five-byte relay whose whole body is a jump to the former, and we have
// replaced it. Calling a relay by name would put our jump in front of our own
// implementation; calling its far end one hop earlier is what the original
// does anyway once the jump is taken.

namespace nfs::shape19 {

// Nothing here stands at an address any more: the three copies that did now go
// through FillRecordsThenEndVia below, which is the same shape reached by
// address. The body stays because stl/vectorinsertrecords.cpp and
// stl/vectorinsert12.cpp call it by name as a helper of their own, and the
// instantiation they link against is spelled out under it.
template <unsigned Elem, void* (*Target)(void*, unsigned, const void*)>
void* NFS_STDCALL FillBlocksThenEnd(void* dest, unsigned count,
                                    const void* value) {
    Target(dest, count, value);
    return static_cast<unsigned char*>(dest) + count * Elem;
}

template void* NFS_STDCALL
FillBlocksThenEnd<0xcu, &::nfs::stl::FillThreeWordRecords>(void*, unsigned,
                                                   const void*);

}  // namespace nfs::shape19
