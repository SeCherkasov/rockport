#include "game/containers/pair_range.h"
#include "game/memory/byte_memory.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"

namespace nfs::stl {

struct Pair;

}  // namespace nfs::stl

namespace nfs::shape14 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// One word taken out of a vector: everything above the erased slot slides down
// by four bytes, the end moves back by the same four, and the iterator that is
// given back points where the erased word used to be. The byte count is the
// original's own -- shifted right and left again, which rounds a partial word
// down and leaves a negative span negative -- and not a subtraction of counts.
//
// The move goes through CopyBytes by name. Its address is one we replace, and
// an OriginalAt on our own replacement would come back to us rather than to the
// game; `make abi` says so, which is how the rule was learnt in the first place.
void** NFS_THISCALL EraseWord(void* self, void** result, void* at) {
    unsigned char* const first = static_cast<unsigned char*>(at) + 4;
    const int span = static_cast<int>(At<unsigned char*>(self, 8) - first);
    ::nfs::memory::Copy(at, first, static_cast<unsigned>((span >> 2) << 2));
    At<unsigned char*>(self, 8) -= 4;
    *result = at;
    return result;
}


// A range of eight-byte pairs filled, and the end of the filled range given
// back. The original pushes five arguments: the three the fill reads, then the
// object, then the value a second time -- the allocator and the tag MSVC handed
// every one of these. Our restored fill takes the three it reads, so those two
// are not written, and the object never reaches it at all.
void* NFS_THISCALL FillRange8(void*, void* first, unsigned count, void* value) {
    ::nfs::containers::PairRange::FillCount(static_cast<::nfs::stl::Pair*>(first), count,
                                 static_cast<const ::nfs::stl::Pair*>(value));
    return static_cast<unsigned char*>(first) + count * 8u;
}

}  // namespace nfs::shape14

namespace {

NFS_BIND_CODE(0x0042cab0, nfs::shape14::EraseWord);
NFS_DIAGNOSTIC_CODE(0x0042cab0, nfs::shape14::EraseWord);
NFS_BIND_CODE(0x0042d260, nfs::shape14::FillRange8);
NFS_DIAGNOSTIC_CODE(0x0042d260, nfs::shape14::FillRange8);
NFS_BIND_CODE(0x0042d330, nfs::shape14::FillRange8);
NFS_DIAGNOSTIC_CODE(0x0042d330, nfs::shape14::FillRange8);
NFS_BIND_CODE(0x004c9640, nfs::shape14::FillRange8);
NFS_DIAGNOSTIC_CODE(0x004c9640, nfs::shape14::FillRange8);
NFS_BIND_CODE(0x00508470, nfs::shape14::FillRange8);
NFS_DIAGNOSTIC_CODE(0x00508470, nfs::shape14::FillRange8);
NFS_BIND_CODE(0x005d4850, nfs::shape14::FillRange8);
NFS_DIAGNOSTIC_CODE(0x005d4850, nfs::shape14::FillRange8);
NFS_BIND_CODE(0x005d5310, nfs::shape14::FillRange8);
NFS_DIAGNOSTIC_CODE(0x005d5310, nfs::shape14::FillRange8);
NFS_BIND_CODE(0x005d5340, nfs::shape14::FillRange8);
NFS_DIAGNOSTIC_CODE(0x005d5340, nfs::shape14::FillRange8);
NFS_BIND_CODE(0x005ec340, nfs::shape14::EraseWord);
NFS_DIAGNOSTIC_CODE(0x005ec340, nfs::shape14::EraseWord);
NFS_BIND_CODE(0x005ec540, nfs::shape14::EraseWord);
NFS_DIAGNOSTIC_CODE(0x005ec540, nfs::shape14::EraseWord);
NFS_BIND_CODE(0x0067dc30, nfs::shape14::FillRange8);
NFS_DIAGNOSTIC_CODE(0x0067dc30, nfs::shape14::FillRange8);
NFS_BIND_CODE(0x006f60f0, nfs::shape14::EraseWord);
NFS_DIAGNOSTIC_CODE(0x006f60f0, nfs::shape14::EraseWord);
NFS_BIND_CODE(0x006f61a0, nfs::shape14::EraseWord);
NFS_DIAGNOSTIC_CODE(0x006f61a0, nfs::shape14::EraseWord);
NFS_BIND_CODE(0x0070aed0, nfs::shape14::EraseWord);
NFS_DIAGNOSTIC_CODE(0x0070aed0, nfs::shape14::EraseWord);
NFS_BIND_CODE(0x0070afb0, nfs::shape14::EraseWord);
NFS_DIAGNOSTIC_CODE(0x0070afb0, nfs::shape14::EraseWord);
NFS_BIND_CODE(0x0070b0b0, nfs::shape14::EraseWord);
NFS_DIAGNOSTIC_CODE(0x0070b0b0, nfs::shape14::EraseWord);

}  // namespace
