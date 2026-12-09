#include "game/sim/interface_list_storage.h"
#include "game/containers/record_sequence32.h"
#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"
#include "game/stl/algorithms/range_rotation.h"
#include "game/containers/record_range32.h"
#include "game/array/wordvector.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/attrib/database/database.h"
#include "game/memory/legacy/memory.h"
#include "game/stl/legacy/nodetraits.h"
#include "game/stl/trees/tree.h"
#include "game/stl/legacy/xlen.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
}  // namespace nfs::stl



// Forty-six shapes out of 0x00400000..0x00470000, a hundred and ten bodies.
//
// The file is a sweep rather than a subsystem: what these have in common is
// the address range and the fact that each shape repeats two to four times
// with nothing but an offset, a table address or a callee changed. Where the
// callee is a function this tree has already restored, it is called by name
// -- a call by address would land on our own jump and `make abi` would be
// right to refuse it.
//
// Three things are deliberately not reproduced, each for a reason the project
// has already paid for:
//   * the SEH frame of the four constructors at 0x0042E1E0 and its neighbours
//     (push -1 / push handler / fs:0), because the module is built with
//     -fno-exceptions and there is nothing for it to unwind;
//   * MSVC's inlined construct() null tests are kept as null tests rather than
//     folded away, because the branch that answers them still raises the count;
//   * the four-element loops are written as loops and the fixed-size copies
//     unrolled, so that -O3 has no run long enough to turn into a memset.



namespace nfs::sweep25 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) +
                                       offset);
}

}  // namespace

namespace registerdetail {

// ---------------------------------------------------------------------------
// 0x00425220, 0x00425290, 0x00425300: put the object into one of three global
// four-byte-element lists. What goes in is the object's own base, eight bytes
// below the pointer the member runs on, and a null pointer stays null rather
// than becoming -8.
//
// The push is the list's own, inlined: the capacity test, slot 3 of the table
// for how much to ask for, Reserve, and the store. The count is read again
// after Reserve because Reserve may have moved the block, and the store is
// guarded by the null test MSVC emits for construct() -- the branch that
// answers it raises the count anyway, so a list with no block at all loses the
// entry and counts it.

struct List {
    void** vtable;      // +0x00
    unsigned* elements; // +0x04
    unsigned capacity;  // +0x08
    int count;          // +0x0c
};

using GrowToFn = unsigned NFS_THISCALL(List*, unsigned);

}  // namespace registerdetail

template <auto Container>
void* NFS_THISCALL RegisterOwner(void* self) {
    registerdetail::List* const list =
        reinterpret_cast<registerdetail::List*>(Container.Address());

    const unsigned entry =
        self != nullptr ? reinterpret_cast<unsigned>(
                              static_cast<unsigned char*>(self) - 8)
                        : 0u;

    unsigned count = static_cast<unsigned>(list->count);
    if (count >= list->capacity) {
        const unsigned wanted =
            reinterpret_cast<registerdetail::GrowToFn*>(list->vtable[3])(
                list, count + 1u);
        ::nfs::array::WordVecReserve(
            reinterpret_cast<::nfs::array::wordvecdetail::WordVec*>(list),
            wanted);
        count = static_cast<unsigned>(list->count);
    }

    unsigned* const slot = list->elements + count;
    if (slot != nullptr) {
        *slot = entry;
        list->count = list->count + 1;
    } else {
        list->count = static_cast<int>(count + 1u);
    }
    return self;
}

// ---------------------------------------------------------------------------
// 0x0040DC40 / 0x0040EA10 (eight dwords) and 0x0040DC90 / 0x0040EA60 (seven).
// A field-by-field copy MSVC emitted as three separate runs; written out
// straight, because at -O3 a loop here would become a memset the original
// does not call.
template <unsigned Words>
void* NFS_THISCALL CopyWords(void* self, const void* source) {
    unsigned* const dest = static_cast<unsigned*>(self);
    const unsigned* const from = static_cast<const unsigned*>(source);
    dest[0] = from[0];
    dest[1] = from[1];
    dest[2] = from[2];
    dest[3] = from[3];
    dest[4] = from[4];
    dest[5] = from[5];
    dest[6] = from[6];
    if (Words > 7u) {
        dest[7] = from[7];
    }
    return self;
}

// ---------------------------------------------------------------------------
// 0x00439500 and 0x00439640: give a vector of twelve-byte elements its block.
// The three pointers are blanked before anything else, so a request for none
// leaves an empty vector rather than the old one. The overflow limit is
// 0xFFFFFFFF / 12, and past it the original throws length_error -- the module
// has no unwinding, and the call is left in because the throw helper at
// 0x00435C00 is already ours.
bool NFS_THISCALL ReserveTwelve(void* self, unsigned count) {
    ::nfs::StoreWord<unsigned>(self, 0x4, 0u);
    ::nfs::StoreWord<unsigned>(self, 0x8, 0u);
    ::nfs::StoreWord<unsigned>(self, 0xc, 0u);
    if (count == 0u) {
        return false;
    }
    if (count > 0x15555555u) {
        ::nfs::stl::ThrowVectorTooLong();
    }
    const unsigned bytes = count * 12u;
    unsigned char* const block =
        static_cast<unsigned char*>(::nfs::memory::PoolAlloc(bytes, nullptr));
    At<unsigned char*>(self, 0xc) = block + bytes;
    At<unsigned char*>(self, 0x4) = block;
    At<unsigned char*>(self, 0x8) = block;
    return true;
}

// ---------------------------------------------------------------------------
// 0x00436490 and 0x00439340: where a position lands once one 0x20-byte element
// has been inserted at it. The index is taken before the insert, because the
// insert may move the block, and turned back into a pointer after it. An empty
// vector answers position zero whatever the position was.
template <unsigned Insert>
void** NFS_THISCALL InsertOneWide(void* self, void** result,
                                  unsigned char* position, const void* value) {
    using InsertFn = void NFS_THISCALL(void*, unsigned char*, unsigned,
                                       const void*);

    unsigned char* const first = At<unsigned char*>(self, 0x4);
    int index = 0;
    if (first != nullptr &&
        ((At<unsigned char*>(self, 0x8) - first) >> 5) != 0) {
        index = static_cast<int>((position - first) >> 5);
    }
    if constexpr (Insert == 0x00434bf0u) {
        static_cast<::nfs::containers::RecordSequence32*>(self)->Insert(position, 1u, value);
    } else {
        CodeAt<InsertFn>(Insert)(self, position, 1u, value);
    }
    *result = At<unsigned char*>(self, 0x4) + index * 32;
    return result;
}

// 0x00453190 and 0x004531E0: take the other list's two links and leave it
// empty -- empty here meaning a null first and a self-pointing second.
void* NFS_THISCALL StealList(void* self, void* other) {
    At<void*>(self, 0x0) = At<void*>(other, 0x0);
    At<void*>(self, 0x4) = At<void*>(other, 0x4);
    At<unsigned>(other, 0x0) = 0u;
    At<void*>(other, 0x4) = other;
    return other;
}




// ---------------------------------------------------------------------------
// 0x004260A0 and 0x0042E020: rotate three positions, unless two of them are
// the same. The two copies rotate through two different workers; the first of
// them is ours by name, the second is still the game's. The two zeros the
// original pushes past the third argument are not passed on -- our worker
// takes three.
void RotateUnlessEqual_4260a0(void* first, void* middle, void* last) {
    if (first == middle) {
        return;
    }
    if (middle == last) {
        return;
    }
    (void)::nfs::stl::RotateWordRange(
        static_cast<unsigned*>(first), static_cast<unsigned*>(middle),
        static_cast<unsigned*>(last));
}

void RotateUnlessEqual_42e020(void* first, void* middle, void* last) {
    if (first == middle) {
        return;
    }
    if (middle == last) {
        return;
    }
    ::nfs::containers::RecordRange32::Rotate(
        reinterpret_cast<::nfs::containers::RawRecord32*>(first),
        reinterpret_cast<::nfs::containers::RawRecord32*>(middle),
        reinterpret_cast<::nfs::containers::RawRecord32*>(last));
}

// ---------------------------------------------------------------------------
// 0x004524F0 and 0x00452510: one field of an eight-byte element, with the
// index checked against the count first. The comparison is unsigned, so a
// negative index answers null rather than reading behind the array.
template <unsigned Offset>
void* NFS_THISCALL ElementField(void* self, unsigned index) {
    if (index >= At<unsigned>(self, 0x8)) {
        return nullptr;
    }
    unsigned char* const elements = At<unsigned char*>(self, 0x0);
    return At<void*>(elements + index * 8u, Offset);
}

}  // namespace nfs::sweep25

NFS_BIND_CODE(0x00425220,
            nfs::sweep25::RegisterOwner<NFS_COPY_LOCATION(pursuitParticipantRegistry)>);
NFS_DIAGNOSTIC_CODE(0x00425220,
            nfs::sweep25::RegisterOwner<NFS_COPY_LOCATION(pursuitParticipantRegistry)>);
NFS_BIND_CODE(0x00425290,
            nfs::sweep25::RegisterOwner<NFS_COPY_LOCATION(roadBlockRegistry)>);
NFS_DIAGNOSTIC_CODE(0x00425290,
            nfs::sweep25::RegisterOwner<NFS_COPY_LOCATION(roadBlockRegistry)>);

NFS_BIND_CODE(0x00439300, nfs::stl::Tidy<nfs::stl::Node10>);
NFS_DIAGNOSTIC_CODE(0x00439300, nfs::stl::Tidy<nfs::stl::Node10>);
NFS_BIND_CODE(0x0043c330, nfs::stl::Tidy<nfs::stl::Node10>);
NFS_DIAGNOSTIC_CODE(0x0043c330, nfs::stl::Tidy<nfs::stl::Node10>);
NFS_BIND_CODE(0x0043cfb0, nfs::stl::Tidy<nfs::stl::Node10>);
NFS_DIAGNOSTIC_CODE(0x0043cfb0, nfs::stl::Tidy<nfs::stl::Node10>);
NFS_BIND_CODE(0x0043f0e0, nfs::stl::Tidy<nfs::stl::Node10>);
NFS_DIAGNOSTIC_CODE(0x0043f0e0, nfs::stl::Tidy<nfs::stl::Node10>);


NFS_BIND_CODE(0x0040dc40, nfs::sweep25::CopyWords<8u>);
NFS_DIAGNOSTIC_CODE(0x0040dc40, nfs::sweep25::CopyWords<8u>);
NFS_BIND_CODE(0x0040ea10, nfs::sweep25::CopyWords<8u>);
NFS_DIAGNOSTIC_CODE(0x0040ea10, nfs::sweep25::CopyWords<8u>);
NFS_BIND_CODE(0x0040dc90, nfs::sweep25::CopyWords<7u>);
NFS_DIAGNOSTIC_CODE(0x0040dc90, nfs::sweep25::CopyWords<7u>);
NFS_BIND_CODE(0x0040ea60, nfs::sweep25::CopyWords<7u>);
NFS_DIAGNOSTIC_CODE(0x0040ea60, nfs::sweep25::CopyWords<7u>);

NFS_BIND_CODE(0x00439500, nfs::sweep25::ReserveTwelve);
NFS_DIAGNOSTIC_CODE(0x00439500, nfs::sweep25::ReserveTwelve);
NFS_BIND_CODE(0x00439640, nfs::sweep25::ReserveTwelve);
NFS_DIAGNOSTIC_CODE(0x00439640, nfs::sweep25::ReserveTwelve);

NFS_BIND_CODE(0x00436490, nfs::sweep25::InsertOneWide<0x00434bf0u>);
NFS_DIAGNOSTIC_CODE(0x00436490, nfs::sweep25::InsertOneWide<0x00434bf0u>);
NFS_BIND_CODE(0x00439340, nfs::sweep25::InsertOneWide<0x00436210u>);
NFS_DIAGNOSTIC_CODE(0x00439340, nfs::sweep25::InsertOneWide<0x00436210u>);
NFS_BIND_CODE(0x00453190, nfs::sweep25::StealList);
NFS_DIAGNOSTIC_CODE(0x00453190, nfs::sweep25::StealList);
NFS_BIND_CODE(0x004531e0, nfs::sweep25::StealList);
NFS_DIAGNOSTIC_CODE(0x004531e0, nfs::sweep25::StealList);

NFS_BIND_CODE(0x004260a0, nfs::sweep25::RotateUnlessEqual_4260a0);
NFS_DIAGNOSTIC_CODE(0x004260a0, nfs::sweep25::RotateUnlessEqual_4260a0);
NFS_BIND_CODE(0x0042e020, nfs::sweep25::RotateUnlessEqual_42e020);
NFS_DIAGNOSTIC_CODE(0x0042e020, nfs::sweep25::RotateUnlessEqual_42e020);

NFS_BIND_CODE(0x004524f0, nfs::sweep25::ElementField<0x4u>);
NFS_DIAGNOSTIC_CODE(0x004524f0, nfs::sweep25::ElementField<0x4u>);
NFS_BIND_CODE(0x00452510, nfs::sweep25::ElementField<0x0u>);
NFS_DIAGNOSTIC_CODE(0x00452510, nfs::sweep25::ElementField<0x0u>);
