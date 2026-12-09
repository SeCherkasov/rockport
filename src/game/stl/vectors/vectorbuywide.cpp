#include "game/stl/vectors/vector.h"

#include "game/stl/legacy/xlen.h"

#include "core/hook.h"
#include "game/memory/legacy/memory.h"

// vector::_Buy(n) once more, for the element widths vectorbuy.cpp does not
// cover. The body is the same forty instructions; two things separate one
// instantiation from another and both are read off the disassembly.
//
// The width is read twice over, which is what makes it a reading and not a
// guess: once from the multiplication that turns the count into bytes -- a
// `shl` by five for thirty-two, an `imul` by 0x1C for twenty-eight, a
// `lea [eax+eax*8]` and `shl 2` for thirty-six, a `lea [eax+eax*4]` and
// `shl 3` for forty, a `lea [eax+eax*2]` and `shl 4` for forty-eight -- and
// once from the limit the count is compared against before the
// multiplication, which is 0xFFFFFFFF / width exactly in every one of the
// fourteen.
//
// The tag is the second argument of the pool allocation and is either the
// image's "STL" at 0x00890F10 or a nought the body has zeroed a register for.
// It is pushed before the size, so it is the instruction two or three ahead
// of the `push` that carries the byte count, not the one beside it.
//
// The overflow answer is _Xlen, and it is never ours: this module has no
// unwinding. Each instantiation has its own _Xlen address in the original --
// 0x00434380, 0x00435A60, 0x00435C70, 0x004CCF20, 0x005D65A0, 0x005D6670,
// 0x00661DB0, 0x006E2BB0, 0x006E3200, 0x006E3270, 0x006FA130, 0x00710370,
// 0x0077D4A0 and 0x0077D580 -- and all fourteen build the same "vector<T> too
// long" over the same vtable and throw-info, which is what
// ThrowVectorTooLong does here.

namespace nfs::stl {

// Not in an anonymous namespace: a traits type with internal linkage would
// give the instantiation below internal linkage too, and `make abi` would
// then report the replacement as a symbol the module does not carry.
template <unsigned W, bool Tagged>
struct BuyWidth {
    static constexpr unsigned kWidth = W;
    static const char* Tag() {
        return Tagged ? memory::kStlTag : nullptr;
    }
};

// The traits are derived types rather than aliases of BuyWidth, for the reason
// game/stl/legacy/nodetraits.h gives: an alias is gone by the time the symbol is
// demangled, and `make abi` matches the demangled argument against the text
// inside NFS_BIND_CODE.
struct Buy_435ad0 : BuyWidth<0x20u, false> {};
struct Buy_439390 : BuyWidth<0x20u, true> {};
struct Buy_439550 : BuyWidth<0x1cu, false> {};
struct Buy_4cd690 : BuyWidth<0x04u, true> {};
struct Buy_5d7560 : BuyWidth<0x08u, true> {};
struct Buy_5d7660 : BuyWidth<0x04u, true> {};
struct Buy_663840 : BuyWidth<0x24u, false> {};
struct Buy_6e32e0 : BuyWidth<0x18u, true> {};
struct Buy_6e3d40 : BuyWidth<0x08u, true> {};
struct Buy_6e3e10 : BuyWidth<0x0cu, true> {};
struct Buy_6fb690 : BuyWidth<0x10u, false> {};
struct Buy_712880 : BuyWidth<0x2cu, false> {};
struct Buy_7809d0 : BuyWidth<0x28u, false> {};
struct Buy_780b00 : BuyWidth<0x30u, false> {};

// The three pointers are emptied before the count is looked at, so _Buy(0) on
// a vector that already owned a buffer loses the buffer rather than freeing
// it; the callers all pair it with a _Tidy, which is what makes that safe.
template <class T>
bool NFS_THISCALL BuyWide(Vector* self, unsigned count) {
    self->first = nullptr;
    self->last = nullptr;
    self->end = nullptr;

    if (count == 0) {
        return false;
    }
    if (count > 0xffffffffu / T::kWidth) {
        ::nfs::stl::ThrowVectorTooLong();
    }

    const unsigned bytes = count * T::kWidth;
    unsigned char* const buffer =
        static_cast<unsigned char*>(memory::PoolAlloc(bytes, T::Tag()));
    self->end = reinterpret_cast<unsigned*>(buffer + bytes);
    self->first = reinterpret_cast<unsigned*>(buffer);
    self->last = reinterpret_cast<unsigned*>(buffer);
    return true;
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x00435ad0, nfs::stl::BuyWide<nfs::stl::Buy_435ad0>);
NFS_DIAGNOSTIC_CODE(0x00435ad0, nfs::stl::BuyWide<nfs::stl::Buy_435ad0>);
NFS_BIND_CODE(0x00439390, nfs::stl::BuyWide<nfs::stl::Buy_439390>);
NFS_DIAGNOSTIC_CODE(0x00439390, nfs::stl::BuyWide<nfs::stl::Buy_439390>);
NFS_BIND_CODE(0x00439550, nfs::stl::BuyWide<nfs::stl::Buy_439550>);
NFS_DIAGNOSTIC_CODE(0x00439550, nfs::stl::BuyWide<nfs::stl::Buy_439550>);
NFS_BIND_CODE(0x004cd690, nfs::stl::BuyWide<nfs::stl::Buy_4cd690>);
NFS_DIAGNOSTIC_CODE(0x004cd690, nfs::stl::BuyWide<nfs::stl::Buy_4cd690>);
NFS_BIND_CODE(0x005d7560, nfs::stl::BuyWide<nfs::stl::Buy_5d7560>);
NFS_DIAGNOSTIC_CODE(0x005d7560, nfs::stl::BuyWide<nfs::stl::Buy_5d7560>);
NFS_BIND_CODE(0x005d7660, nfs::stl::BuyWide<nfs::stl::Buy_5d7660>);
NFS_DIAGNOSTIC_CODE(0x005d7660, nfs::stl::BuyWide<nfs::stl::Buy_5d7660>);
NFS_BIND_CODE(0x00663840, nfs::stl::BuyWide<nfs::stl::Buy_663840>);
NFS_DIAGNOSTIC_CODE(0x00663840, nfs::stl::BuyWide<nfs::stl::Buy_663840>);
NFS_BIND_CODE(0x006e32e0, nfs::stl::BuyWide<nfs::stl::Buy_6e32e0>);
NFS_DIAGNOSTIC_CODE(0x006e32e0, nfs::stl::BuyWide<nfs::stl::Buy_6e32e0>);
NFS_BIND_CODE(0x006e3d40, nfs::stl::BuyWide<nfs::stl::Buy_6e3d40>);
NFS_DIAGNOSTIC_CODE(0x006e3d40, nfs::stl::BuyWide<nfs::stl::Buy_6e3d40>);
NFS_BIND_CODE(0x006e3e10, nfs::stl::BuyWide<nfs::stl::Buy_6e3e10>);
NFS_DIAGNOSTIC_CODE(0x006e3e10, nfs::stl::BuyWide<nfs::stl::Buy_6e3e10>);
NFS_BIND_CODE(0x006fb690, nfs::stl::BuyWide<nfs::stl::Buy_6fb690>);
NFS_DIAGNOSTIC_CODE(0x006fb690, nfs::stl::BuyWide<nfs::stl::Buy_6fb690>);
NFS_BIND_CODE(0x00712880, nfs::stl::BuyWide<nfs::stl::Buy_712880>);
NFS_DIAGNOSTIC_CODE(0x00712880, nfs::stl::BuyWide<nfs::stl::Buy_712880>);
NFS_BIND_CODE(0x007809d0, nfs::stl::BuyWide<nfs::stl::Buy_7809d0>);
NFS_DIAGNOSTIC_CODE(0x007809d0, nfs::stl::BuyWide<nfs::stl::Buy_7809d0>);
NFS_BIND_CODE(0x00780b00, nfs::stl::BuyWide<nfs::stl::Buy_780b00>);
NFS_DIAGNOSTIC_CODE(0x00780b00, nfs::stl::BuyWide<nfs::stl::Buy_780b00>);
