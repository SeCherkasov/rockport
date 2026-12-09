#include "game/memory/pools/fast_memory.h"
#include "game/stl/original_data/low_rdata.h"
#include "game/memory/byte_memory.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Four shapes of the vector itself. Three of them are parameterised by the
// address of the neighbour they hand the growing or the inserting to; the
// fourth carries the element size in its arithmetic and needs nothing.
//
// As in stl/sortshapes.cpp, the neighbour is reached by its address, and some
// of those addresses are already ours. The call wants what stands there, not
// the original specifically.

namespace nfs::memory {
struct FastMem;
// memory/fastmem.cpp
void NFS_THISCALL FastMemFree(FastMem* self, void* block, unsigned size,
                              const char* tag);
}  // namespace nfs::memory


namespace nfs::stl {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

void** VtableOf(void* self) { return *reinterpret_cast<void***>(self); }

}  // namespace

namespace {

nfs::memory::FastMem* Fast() {
    return reinterpret_cast<nfs::memory::FastMem*>(NFS_AT(fastMemoryPool));
}

}  // namespace

// 0x004C9600 and five copies: the tail from `last` moved down onto `first`,
// and the stored end brought down by as much. The answer is the out-pointer,
// as MSVC returns an iterator.
unsigned char** NFS_THISCALL EraseRangeOut(void* self, unsigned char** out,
                                        unsigned char* first,
                                        unsigned char* last) {
    if (first != last) {
        const unsigned bytes = static_cast<unsigned>(
            ((At<unsigned char*>(self, 0x8) - last) >> 2) * 4);
        unsigned char* const moved = static_cast<unsigned char*>(
            ::nfs::memory::Copy(first, last, bytes));
        At<unsigned char*>(self, 0x8) = moved + bytes;
    }
    *out = first;
    return out;
}

// 0x0042D0B0 and six copies: the whole block given back to gFastMem and the
// three words of the vector cleared. The element is twelve bytes wide, which
// is why the original divides by twelve and multiplies back -- the size it
// gives back is the rounded one, not the difference. Six of the seven pass no
// tag; the seventh passes the string at 0x00890F10, and that is the whole of
// the difference between them.
template <unsigned Tag>
void NFS_THISCALL FreeVector12(void* self) {
    unsigned char* const first = At<unsigned char*>(self, 0x4);
    if (first != nullptr) {
        const int count =
            static_cast<int>(At<unsigned char*>(self, 0xc) - first) / 12;
        ::nfs::memory::FastMemFree(Fast(), first,
                                   static_cast<unsigned>(count * 12),
                                   reinterpret_cast<const char*>([]() -> unsigned {
                                       if constexpr (Tag == 0x00890f10u) {
                                           return NFS_AT(stlPoolTag);
                                       } else {
                                           static_assert(Tag == 0x00000000u);
                                           return Tag;
                                       }
                                   }()));
    }
    At<unsigned char*>(self, 0x4) = nullptr;
    At<unsigned>(self, 0x8) = 0u;
    At<unsigned char*>(self, 0xc) = nullptr;
}

// 0x0041B6C0 and seven copies: one eight-byte element appended. Slot 3 of the
// vtable answers how much room to ask for, and the neighbour does the asking.
// The null test on the slot is the original's: with a null base and a zero
// count the address comes out zero.
template <unsigned Grow>
void NFS_THISCALL PushBack8(void* self, const unsigned* value) {
    const unsigned count = At<unsigned>(self, 0xc);
    if (count >= At<unsigned>(self, 0x8)) {
        using WantedFn = unsigned NFS_THISCALL(void*, unsigned);
        using GrowFn = void NFS_THISCALL(void*, unsigned);
        const unsigned wanted =
            reinterpret_cast<WantedFn*>(VtableOf(self)[3])(self, count + 1u);
        CodeAddress<GrowFn*>(Grow)(self, wanted);
    }
    unsigned* const slot = reinterpret_cast<unsigned*>(
        At<unsigned char*>(self, 0x4) + At<unsigned>(self, 0xc) * 8u);
    if (slot != nullptr) {
        slot[0] = value[0];
        slot[1] = value[1];
    }
    ++At<unsigned>(self, 0xc);
}

// 0x004360B0 and five copies: one four-byte element inserted at `where`. The
// index is taken before the insert and the answer built from the base after
// it, because the insert may have moved the base. An empty vector keeps the
// index at zero rather than measuring against a base that is not there.
template <unsigned Insert>
unsigned char** NFS_THISCALL InsertAt(void* self, unsigned char** out,
                                      unsigned char* where,
                                      const void* value) {
    unsigned char* const first = At<unsigned char*>(self, 0x4);
    int index = 0;
    if (first != nullptr &&
        (At<unsigned char*>(self, 0x8) - first) / 4 != 0) {
        index = static_cast<int>((where - first) / 4);
    }
    using InsertFn = void NFS_THISCALL(void*, unsigned char*, unsigned,
                                       const void*);
    CodeAddress<InsertFn*>(Insert)(self, where, 1u, value);
    *out = At<unsigned char*>(self, 0x4) + index * 4;
    return out;
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x004c9600, nfs::stl::EraseRangeOut);
NFS_DIAGNOSTIC_CODE(0x004c9600, nfs::stl::EraseRangeOut);
NFS_BIND_CODE(0x00612b70, nfs::stl::EraseRangeOut);
NFS_DIAGNOSTIC_CODE(0x00612b70, nfs::stl::EraseRangeOut);
NFS_BIND_CODE(0x0070ae00, nfs::stl::EraseRangeOut);
NFS_DIAGNOSTIC_CODE(0x0070ae00, nfs::stl::EraseRangeOut);
NFS_BIND_CODE(0x0070afe0, nfs::stl::EraseRangeOut);
NFS_DIAGNOSTIC_CODE(0x0070afe0, nfs::stl::EraseRangeOut);
NFS_BIND_CODE(0x00779f50, nfs::stl::EraseRangeOut);
NFS_DIAGNOSTIC_CODE(0x00779f50, nfs::stl::EraseRangeOut);
NFS_BIND_CODE(0x00779f90, nfs::stl::EraseRangeOut);
NFS_DIAGNOSTIC_CODE(0x00779f90, nfs::stl::EraseRangeOut);

NFS_BIND_CODE(0x0042d0b0, nfs::stl::FreeVector12<0u>);
NFS_DIAGNOSTIC_CODE(0x0042d0b0, nfs::stl::FreeVector12<0u>);
NFS_BIND_CODE(0x0042d170, nfs::stl::FreeVector12<0u>);
NFS_DIAGNOSTIC_CODE(0x0042d170, nfs::stl::FreeVector12<0u>);
NFS_BIND_CODE(0x0042ff90, nfs::stl::FreeVector12<0u>);
NFS_DIAGNOSTIC_CODE(0x0042ff90, nfs::stl::FreeVector12<0u>);
NFS_BIND_CODE(0x00430030, nfs::stl::FreeVector12<0u>);
NFS_DIAGNOSTIC_CODE(0x00430030, nfs::stl::FreeVector12<0u>);
NFS_BIND_CODE(0x004326f0, nfs::stl::FreeVector12<0u>);
NFS_DIAGNOSTIC_CODE(0x004326f0, nfs::stl::FreeVector12<0u>);
NFS_BIND_CODE(0x00432740, nfs::stl::FreeVector12<0u>);
NFS_DIAGNOSTIC_CODE(0x00432740, nfs::stl::FreeVector12<0u>);
NFS_BIND_CODE(0x006e2870, nfs::stl::FreeVector12<0x00890f10u>);
NFS_DIAGNOSTIC_CODE(0x006e2870, nfs::stl::FreeVector12<0x00890f10u>);
NFS_BIND_CODE(0x006e2a30, nfs::stl::FreeVector12<0x00890f10u>);
NFS_DIAGNOSTIC_CODE(0x006e2a30, nfs::stl::FreeVector12<0x00890f10u>);

NFS_BIND_CODE(0x0041b6c0, nfs::stl::PushBack8<0x0041c080u>);
NFS_DIAGNOSTIC_CODE(0x0041b6c0, nfs::stl::PushBack8<0x0041c080u>);
NFS_BIND_CODE(0x004bfd20, nfs::stl::PushBack8<0x004c01d0u>);
NFS_DIAGNOSTIC_CODE(0x004bfd20, nfs::stl::PushBack8<0x004c01d0u>);
NFS_BIND_CODE(0x004ea7b0, nfs::stl::PushBack8<0x004eab00u>);
NFS_DIAGNOSTIC_CODE(0x004ea7b0, nfs::stl::PushBack8<0x004eab00u>);
NFS_BIND_CODE(0x004ea810, nfs::stl::PushBack8<0x004ead20u>);
NFS_DIAGNOSTIC_CODE(0x004ea810, nfs::stl::PushBack8<0x004ead20u>);

NFS_BIND_CODE(0x004360b0, nfs::stl::InsertAt<0x004343f0u>);
NFS_DIAGNOSTIC_CODE(0x004360b0, nfs::stl::InsertAt<0x004343f0u>);
NFS_BIND_CODE(0x00436100, nfs::stl::InsertAt<0x00434680u>);
NFS_DIAGNOSTIC_CODE(0x00436100, nfs::stl::InsertAt<0x00434680u>);
NFS_BIND_CODE(0x00439730, nfs::stl::InsertAt<0x004369f0u>);
NFS_DIAGNOSTIC_CODE(0x00439730, nfs::stl::InsertAt<0x004369f0u>);
NFS_BIND_CODE(0x00439780, nfs::stl::InsertAt<0x00436c80u>);
NFS_DIAGNOSTIC_CODE(0x00439780, nfs::stl::InsertAt<0x00436c80u>);
NFS_BIND_CODE(0x004398b0, nfs::stl::InsertAt<0x00437550u>);
NFS_DIAGNOSTIC_CODE(0x004398b0, nfs::stl::InsertAt<0x00437550u>);
NFS_BIND_CODE(0x00439900, nfs::stl::InsertAt<0x004377e0u>);
NFS_DIAGNOSTIC_CODE(0x00439900, nfs::stl::InsertAt<0x004377e0u>);
