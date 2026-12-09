#include "game/memory/byte_memory.h"
#include "game/memory/pools/fast_memory.h"
#include "game/audio/banks/sound_load_record.h"
#include "game/containers/word_range.h"
#include "game/stl/vectors/vector.h"

#include "game/stl/legacy/xlen.h"

#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
void NFS_THISCALL InsertNThroughPool_5aac30(Vector* self, unsigned* where, unsigned count, const unsigned* value);
}  // namespace nfs::stl



// vector<T>::insert(where, count, value), twenty-three instantiations.
//
// The body is in vector.h. All twenty-three are the same six hundred and
// fifty-two bytes down to the last register apart from the addresses they call,
// so each one here is nothing but the list of those addresses.
//
// Nearly all of them are already restored — the copies, the fills, the
// deallocates, and both of the members from vectorops.cpp — so what stays
// behind as a call into the original is _Xlen, plus one instantiation's fill
// and copy_backward that no earlier batch happened to reach.
//
// _Xlen will not be restored: it builds a std::string out of "vector<T> too
// long" and throws length_error, and this module is compiled without unwinding.
// It is a boundary, not an omission. The path that reaches it is a vector asked
// to hold more than a quarter of the address space in four-byte elements.
//
// The exception frame the original carries around all of this is not
// reproduced for the same reason. Its only job is to give the buffer back if a
// copy constructor throws, and the element type here is four bytes wide with no
// constructor at all.

namespace nfs::stl {
namespace {

// _Xlen, one per instantiation. None of them returns.
void NFS_THISCALL Xlen_4f9d90(Vector*) {
    ::nfs::stl::ThrowVectorTooLong();
}
void NFS_THISCALL Xlen_5ef710(Vector*) {
    ::nfs::stl::ThrowVectorTooLong();
}
void NFS_THISCALL Xlen_5ef780(Vector*) {
    ::nfs::stl::ThrowVectorTooLong();
}
void NFS_THISCALL Xlen_5f0040(Vector*) {
    ::nfs::stl::ThrowVectorTooLong();
}
void NFS_THISCALL Xlen_6167e0(Vector*) {
    ::nfs::stl::ThrowVectorTooLong();
}
void NFS_THISCALL Xlen_616850(Vector*) {
    ::nfs::stl::ThrowVectorTooLong();
}
void NFS_THISCALL Xlen_6fa050(Vector*) {
    ::nfs::stl::ThrowVectorTooLong();
}
void NFS_THISCALL Xlen_6fa0c0(Vector*) {
    ::nfs::stl::ThrowVectorTooLong();
}
void NFS_THISCALL Xlen_70f900(Vector*) {
    ::nfs::stl::ThrowVectorTooLong();
}
void NFS_THISCALL Xlen_710150(Vector*) {
    ::nfs::stl::ThrowVectorTooLong();
}
void NFS_THISCALL Xlen_7101c0(Vector*) {
    ::nfs::stl::ThrowVectorTooLong();
}
void NFS_THISCALL Xlen_710280(Vector*) {
    ::nfs::stl::ThrowVectorTooLong();
}
void NFS_THISCALL Xlen_710590(Vector*) {
    ::nfs::stl::ThrowVectorTooLong();
}
void NFS_THISCALL Xlen_710600(Vector*) {
    ::nfs::stl::ThrowVectorTooLong();
}
void NFS_THISCALL Xlen_75c950(Vector*) {
    ::nfs::stl::ThrowVectorTooLong();
}
void NFS_THISCALL Xlen_75cb70(Vector*) {
    ::nfs::stl::ThrowVectorTooLong();
}
void NFS_THISCALL Xlen_77d510(Vector*) {
    ::nfs::stl::ThrowVectorTooLong();
}
void NFS_THISCALL Xlen_77d5f0(Vector*) {
    ::nfs::stl::ThrowVectorTooLong();
}
void NFS_THISCALL Xlen_77d660(Vector*) {
    ::nfs::stl::ThrowVectorTooLong();
}

// Four of the callees below are reached through their address rather than by
// name, and the reason is that each of them is one body standing under
// several NFS_BIND_CODE: msvc folded the per-instantiation copies of
// uninitialized_copy, uninitialized_fill_n, fill and copy_backward into a
// single body each, so none of them has an address of its own for the
// uninstalled relay to jump to. A call by name would enter our code even at
// an address a neighbouring plugin has patched; through the address it enters
// whatever stands there. Every instantiation below carries the address its
// own original calls, read off that original's `call rel32`.
using FillRangeFn = decltype(::nfs::containers::FillWordRange);
using MoveFn = decltype(::nfs::containers::MoveWordsBackward);


template <unsigned Target>
unsigned* FillRangeAt(unsigned* first, unsigned* last,
                      const unsigned* value) {
    return CodeAt<FillRangeFn>(Target)(first, last, value);
}

// copy_backward for 0x004343F0, 0x00436760 and 0x00711630, all three of which
// call it at the same address: msvc/ranges.cpp holds one body for the whole
// family of copy_backward twins.
void* CopyBackward_41d4c0(const unsigned* first, const unsigned* last,
                             unsigned char* dest_end) {
    return ::nfs::containers::MoveWordsBackward(first, last, dest_end);
}


// Восемь оставшихся инстанциаций vector::insert_n: то же тело в 652 байта,
// что и у двадцати трёх выше. Проверено не на глаз -- у всех девяти тел
// четырнадцать call стоят на одних и тех же смещениях, и различаются только
// их цели, так что инстанциация здесь опять сводится к списку адресов.
//
// The range fills and iterator entries already use their named providers.
// Чужими остались _Xlen, deallocate и copy_backward. У 0x00646D60 чужим
// остался один _Xlen.
//
// _Xlen не восстанавливается по той же причине, что и раньше: он строит
// std::string и бросает length_error, а модуль собран без раскрутки.

// _Xlen, thiscall, не возвращается.
void NFS_THISCALL Xlen_434020(Vector*) {
    ::nfs::stl::ThrowVectorTooLong();
}
void NFS_THISCALL Xlen_434090(Vector*) {
    ::nfs::stl::ThrowVectorTooLong();
}
void NFS_THISCALL Xlen_435840(Vector*) {
    ::nfs::stl::ThrowVectorTooLong();
}
void NFS_THISCALL Xlen_435b20(Vector*) {
    ::nfs::stl::ThrowVectorTooLong();
}
void NFS_THISCALL Xlen_435b90(Vector*) {
    ::nfs::stl::ThrowVectorTooLong();
}
void NFS_THISCALL Xlen_435ce0(Vector*) {
    ::nfs::stl::ThrowVectorTooLong();
}
void NFS_THISCALL Xlen_435d50(Vector*) {
    ::nfs::stl::ThrowVectorTooLong();
}
void NFS_THISCALL Xlen_616b20(Vector*) {
    ::nfs::stl::ThrowVectorTooLong();
}
void NFS_THISCALL Xlen_5efa10(Vector*) {
    ::nfs::stl::ThrowVectorTooLong();
}

// Deallocation uses the fixed global pool through its typed array protocol.

// copy_backward, cdecl, an ordinary ret. One body for all of them --
// msvc/ranges.cpp -- and that body answers to many addresses, so each of
// these names the one its own original calls.
void* Move_41d4f0(const unsigned* first, const unsigned* last,
                  unsigned char* dest_end) {
    return ::nfs::containers::MoveWordsBackward(first, last, dest_end);
}
void* Move_41d5a0(const unsigned* first, const unsigned* last,
                  unsigned char* dest_end) {
    return ::nfs::containers::MoveWordsBackward(first, last, dest_end);
}
void* Move_41d5d0(const unsigned* first, const unsigned* last,
                  unsigned char* dest_end) {
    return ::nfs::containers::MoveWordsBackward(first, last, dest_end);
}
void* Move_41d6a0(const unsigned* first, const unsigned* last,
                  unsigned char* dest_end) {
    return ::nfs::containers::MoveWordsBackward(first, last, dest_end);
}
void* Move_5e79d0(const unsigned* first, const unsigned* last,
                  unsigned char* dest_end) {
    return ::nfs::CodeAt<MoveFn>(0x005e79d0u)(first, last, dest_end);
}

}  // namespace

// 0x005F01A0
struct Ops_5f01a0
    : VectorOps<Xlen_5ef710, ::nfs::containers::CopyWords, ::nfs::containers::FillWords,
                nfs::memory::FastMem::ReleaseDwordArray, nfs::stl::Ucopy<::nfs::containers::CopyWords>,
                nfs::stl::Ufill<::nfs::containers::FillWords>, ::nfs::containers::FillWordRange,
                ::nfs::containers::MoveWordsBackward> {};
// 0x005F06F0
struct Ops_5f06f0
    : VectorOps<Xlen_5ef780, ::nfs::containers::CopyWords, ::nfs::containers::FillWords,
                nfs::memory::FastMem::ReleaseDwordArray, nfs::stl::Ucopy<::nfs::containers::CopyWords>,
                nfs::stl::Ufill<::nfs::containers::FillWords>, ::nfs::containers::FillWordRange,
                ::nfs::containers::MoveWordsBackward> {};
// 0x005F0C70
struct Ops_5f0c70
    : VectorOps<Xlen_5f0040, ::nfs::containers::CopyWords, ::nfs::containers::FillWords,
                nfs::memory::FastMem::ReleaseDwordArray, nfs::stl::Ucopy<::nfs::containers::CopyWords>,
                nfs::stl::Ufill<::nfs::containers::FillWords>, ::nfs::containers::FillWordRange,
                ::nfs::containers::MoveWordsBackward> {};
// 0x006170D0
struct Ops_6170d0
    : VectorOps<Xlen_6167e0, ::nfs::containers::CopyWords, ::nfs::containers::FillWords,
                nfs::memory::FastMem::ReleaseDwordArray, nfs::stl::Ucopy<::nfs::containers::CopyWords>,
                nfs::stl::Ufill<::nfs::containers::FillWords>, ::nfs::containers::FillWordRange,
                ::nfs::containers::MoveWordsBackward> {};
// 0x00617620
struct Ops_617620
    : VectorOps<Xlen_616850, ::nfs::containers::CopyWords, ::nfs::containers::FillWords,
                nfs::memory::FastMem::ReleaseDwordArray, nfs::stl::Ucopy<::nfs::containers::CopyWords>,
                nfs::stl::Ufill<::nfs::containers::FillWords>, nfs::containers::FillWordRange,
                nfs::containers::MoveWordsBackward> {};
// 0x006FA240
struct Ops_6fa240
    : VectorOps<Xlen_6fa0c0, ::nfs::containers::CopyWords, ::nfs::containers::FillWords,
                nfs::memory::FastMem::ReleaseDwordArray, nfs::stl::Ucopy<::nfs::containers::CopyWords>,
                nfs::stl::Ufill<::nfs::containers::FillWords>, ::nfs::containers::FillWordRange,
                ::nfs::containers::MoveWordsBackward> {};
// 0x006FA920
struct Ops_6fa920
    : VectorOps<Xlen_6fa050, ::nfs::containers::CopyWords, ::nfs::containers::FillWords,
                nfs::memory::FastMem::ReleaseDwordArray, nfs::stl::Ucopy<::nfs::containers::CopyWords>,
                nfs::stl::Ufill<::nfs::containers::FillWords>, ::nfs::containers::FillWordRange,
                ::nfs::containers::MoveWordsBackward> {};
// 0x00710670
struct Ops_710670
    : VectorOps<Xlen_70f900, ::nfs::containers::CopyWords, ::nfs::containers::FillWords,
                nfs::memory::FastMem::ReleaseDwordArray, nfs::stl::Ucopy<::nfs::containers::CopyWords>,
                nfs::stl::Ufill<::nfs::containers::FillWords>, ::nfs::containers::FillWordRange,
                ::nfs::containers::MoveWordsBackward> {};
// 0x00710900
struct Ops_710900
    : VectorOps<Xlen_710150, ::nfs::containers::CopyWords, ::nfs::containers::FillWords,
                nfs::memory::FastMem::ReleaseDwordArray, nfs::stl::Ucopy<::nfs::containers::CopyWords>,
                nfs::stl::Ufill<::nfs::containers::FillWords>, ::nfs::containers::FillWordRange,
                ::nfs::containers::MoveWordsBackward> {};
// 0x00710B90
struct Ops_710b90
    : VectorOps<Xlen_7101c0, ::nfs::containers::CopyWords, ::nfs::containers::FillWords,
                nfs::memory::FastMem::ReleaseDwordArray, nfs::stl::Ucopy<::nfs::containers::CopyWords>,
                nfs::stl::Ufill<::nfs::containers::FillWords>, ::nfs::containers::FillWordRange,
                ::nfs::containers::MoveWordsBackward> {};
// 0x00710E20
struct Ops_710e20
    : VectorOps<Xlen_710280, ::nfs::containers::CopyWords, ::nfs::containers::FillWords,
                nfs::memory::FastMem::ReleaseDwordArray, nfs::stl::Ucopy<::nfs::containers::CopyWords>,
                nfs::stl::Ufill<::nfs::containers::FillWords>, ::nfs::containers::FillWordRange,
                ::nfs::containers::MoveWordsBackward> {};
// 0x007113A0
struct Ops_7113a0
    : VectorOps<Xlen_710590, ::nfs::containers::CopyWords, ::nfs::containers::FillWords,
                nfs::memory::FastMem::ReleaseDwordArray, nfs::stl::Ucopy<::nfs::containers::CopyWords>,
                nfs::stl::Ufill<::nfs::containers::FillWords>, ::nfs::containers::FillWordRange,
                ::nfs::containers::MoveWordsBackward> {};
// 0x00711630
struct Ops_711630
    : VectorOps<Xlen_710600, ::nfs::containers::CopyWords, ::nfs::containers::FillWords,
                nfs::memory::FastMem::ReleaseDwordArray, nfs::stl::Ucopy<::nfs::containers::CopyWords>,
                nfs::stl::Ufill<::nfs::containers::FillWords>,
                FillRangeAt<0x0040e870u>,
                CopyBackward_41d4c0> {};
// 0x0075CBE0
struct Ops_75cbe0
    : VectorOps<Xlen_75c950, ::nfs::containers::CopyWords, ::nfs::containers::FillWords,
                nfs::memory::FastMem::ReleaseDwordArray, nfs::stl::Ucopy<::nfs::containers::CopyWords>,
                nfs::stl::Ufill<::nfs::containers::FillWords>, ::nfs::containers::FillWordRange,
                ::nfs::containers::MoveWordsBackward> {};
// 0x0075CE70
struct Ops_75ce70
    : VectorOps<Xlen_75cb70, ::nfs::containers::CopyWords, ::nfs::containers::FillWords,
                nfs::memory::FastMem::ReleaseDwordArray, nfs::stl::Ucopy<::nfs::containers::CopyWords>,
                nfs::stl::Ufill<::nfs::containers::FillWords>, ::nfs::containers::FillWordRange,
                ::nfs::containers::MoveWordsBackward> {};
// 0x0077DD30
struct Ops_77dd30
    : VectorOps<Xlen_77d510, ::nfs::containers::CopyWords, ::nfs::containers::FillWords,
                nfs::memory::FastMem::ReleaseDwordArray, nfs::stl::Ucopy<::nfs::containers::CopyWords>,
                nfs::stl::Ufill<::nfs::containers::FillWords>, ::nfs::containers::FillWordRange,
                ::nfs::containers::MoveWordsBackward> {};
// 0x0077DFC0
struct Ops_77dfc0
    : VectorOps<Xlen_77d660, ::nfs::containers::CopyWords, ::nfs::containers::FillWords,
                nfs::memory::FastMem::ReleaseDwordArray, nfs::stl::Ucopy<::nfs::containers::CopyWords>,
                nfs::stl::Ufill<::nfs::containers::FillWords>, ::nfs::containers::FillWordRange,
                ::nfs::containers::MoveWordsBackward> {};
// 0x0077EBA0
struct Ops_77eba0
    : VectorOps<Xlen_77d5f0, ::nfs::containers::CopyWords, ::nfs::containers::FillWords,
                nfs::memory::FastMem::ReleaseDwordArray, nfs::stl::Ucopy<::nfs::containers::CopyWords>,
                nfs::stl::Ufill<::nfs::containers::FillWords>, ::nfs::containers::FillWordRange,
                ::nfs::containers::MoveWordsBackward> {};
// 0x0077F670
struct Ops_77f670
    : VectorOps<Xlen_4f9d90, ::nfs::containers::CopyWords, ::nfs::containers::FillWords,
                nfs::memory::FastMem::ReleaseDwordArray, nfs::stl::Ucopy<::nfs::containers::CopyWords>,
                nfs::stl::Ufill<::nfs::containers::FillWords>, ::nfs::containers::FillWordRange,
                ::nfs::containers::MoveWordsBackward> {};

// 0x004343F0
struct Ops_4343f0
    : VectorOps<Xlen_434020, ::nfs::containers::CopyWords, ::nfs::containers::FillWords,
                nfs::memory::FastMem::ReleaseDwordArray, nfs::stl::Ucopy<::nfs::containers::CopyWords>,
                nfs::stl::Ufill<::nfs::containers::FillWords>,
                FillRangeAt<0x0040e870u>, CopyBackward_41d4c0> {};
// 0x00434680
struct Ops_434680
    : VectorOps<Xlen_434090, ::nfs::containers::CopyWords, ::nfs::containers::FillWords,
                nfs::memory::FastMem::ReleaseDwordArray, nfs::stl::Ucopy<::nfs::containers::CopyWords>,
                nfs::stl::Ufill<::nfs::containers::FillWords>,
                FillRangeAt<0x0040e890u>, Move_41d4f0> {};
// 0x00436760
struct Ops_436760
    : VectorOps<Xlen_435840, ::nfs::containers::CopyWords, ::nfs::containers::FillWords,
                nfs::memory::FastMem::ReleaseDwordArray, nfs::stl::Ucopy<::nfs::containers::CopyWords>,
                nfs::stl::Ufill<::nfs::containers::FillWords>,
                FillRangeAt<0x0040e870u>, CopyBackward_41d4c0> {};
// 0x004369F0
struct Ops_4369f0
    : VectorOps<Xlen_435b20, ::nfs::containers::CopyWords, ::nfs::containers::FillWords,
                nfs::memory::FastMem::ReleaseDwordArray, nfs::stl::Ucopy<::nfs::containers::CopyWords>,
                nfs::stl::Ufill<::nfs::containers::FillWords>,
                FillRangeAt<0x0040e900u>, Move_41d5a0> {};
// 0x00436C80
struct Ops_436c80
    : VectorOps<Xlen_435b90, ::nfs::containers::CopyWords, ::nfs::containers::FillWords,
                nfs::memory::FastMem::ReleaseDwordArray, nfs::stl::Ucopy<::nfs::containers::CopyWords>,
                nfs::stl::Ufill<::nfs::containers::FillWords>,
                FillRangeAt<0x0040e920u>, Move_41d5d0> {};
// 0x00437550
struct Ops_437550
    : VectorOps<Xlen_435ce0, ::nfs::containers::CopyWords, ::nfs::containers::FillWords,
                nfs::memory::FastMem::ReleaseDwordArray, nfs::stl::Ucopy<::nfs::containers::CopyWords>,
                nfs::stl::Ufill<::nfs::containers::FillWords>,
                FillRangeAt<0x0040e980u>, Move_41d6a0> {};
// 0x004377E0
struct Ops_4377e0
    : VectorOps<Xlen_435d50, ::nfs::containers::CopyWords, ::nfs::containers::FillWords,
                nfs::memory::FastMem::ReleaseDwordArray, nfs::stl::Ucopy<::nfs::containers::CopyWords>,
                nfs::stl::Ufill<::nfs::containers::FillWords>,
                FillRangeAt<0x0040e980u>, Move_41d6a0> {};
// 0x00646D60. Чужим остался один _Xlen.
struct Ops_646d60
    : VectorOps<Xlen_616b20, ::nfs::containers::CopyWords,
                ::nfs::containers::FillWords, nfs::memory::FastMem::ReleaseDwordArray,
                nfs::stl::Ucopy<::nfs::containers::CopyWords>,
                nfs::stl::Ufill<::nfs::containers::FillWords>, ::nfs::containers::FillWordRange,
                ::nfs::containers::MoveWordsBackward> {};

// 0x005F1450, 624 байта. Копия и copy_backward у неё общие со многими
// адресами -- 0x005E2040 отвечает ещё и ::nfs::containers::CopyWords, 0x005E79D0
// стоит за shape25::CopyWordsBackward, -- поэтому обе идут по адресу, а не
// по имени. Чужим остался один _Xlen.
struct Ops_5f1450
    : VectorOps<Xlen_5efa10, ::nfs::containers::CopyWords, ::nfs::containers::FillWords,
                nfs::memory::FastMem::ReleaseDwordArray, nfs::stl::Ucopy<::nfs::containers::CopyWords>,
                nfs::stl::Ufill<::nfs::containers::FillWords>, ::nfs::containers::FillWordRange,
                Move_5e79d0> {};


// insert(where, value) — the single-element insert, and push_back, which is
// the same thing with the position pinned to the end.
//
// Twenty-eight of the first and twenty-two of the second, and both are thin
// over _Insert_n above. What they add is the part _Insert_n does not do.
//
// insert() has to answer with an iterator, and it cannot simply hand back the
// position it was given: _Insert_n may have moved the whole buffer. So it
// records the offset first, inserts, and rebuilds the iterator from the new
// _First. The offset is taken as zero when the vector is empty rather than as
// where - begin(), which is the STL's own wording and matters when `where` is
// a null iterator into a vector that has never allocated.
//
// The return goes through a hidden pointer the caller supplies and gets back,
// which is how MSVC returns a class by value; the pointer is popped by the
// caller here, so these are plain thiscall with three stack arguments.
//
// push_back takes the fast path only when there is room, and then it does not
// go through insert at all: it constructs one element at _Last through the
// same uninitialized_fill_n the insert family uses and steps _Last on by one.
// Otherwise it falls back on _Insert_n at the end, which reallocates. The
// capacity test is written the way the original writes it — _First non-null
// and size below capacity — and the null test is not redundant, because both
// spans answer zero on a null _First and zero is not below zero.

// The _Insert_n of an instantiation that is not ours yet, reached by address.
using InsertNFn = void NFS_THISCALL(Vector*, unsigned*, unsigned,
                                    const unsigned*);

template <class T>
unsigned** NFS_THISCALL Insert1(Vector* self, unsigned** result,
                                unsigned* where, const unsigned* value) {
    const unsigned offset =
        Span(self->first, self->last) != 0
            ? static_cast<unsigned>(where - self->first)
            : 0;
    T::Insert(self, where, 1, value);
    *result = self->first + offset;
    return result;
}

template <class T>
void NFS_THISCALL PushBack(Vector* self, const unsigned* value) {
    if (self->first != nullptr &&
        Span(self->first, self->last) < Span(self->first, self->end)) {
        unsigned* const last = self->last;
        T::Fill(last, 1, value);
        self->last = last + 1;
        return;
    }
    T::Insert(self, self->last, 1, value);
}


// 0x004396E0 -> 0x00436760, ours now. Byte-for-byte the body at
// 0x0061A050 below, only the call goes elsewhere; the target ends on ret 0xc
// and takes its this in ecx, so InsertNFn describes it as written.
struct Ins_4396e0 {
    static void NFS_THISCALL Insert(Vector* self, unsigned* where,
                                    unsigned count, const unsigned* value) {
        InsertN<nfs::stl::Ops_436760>(self, where, count, value);
    }
};

// 0x004CE8B0 -> 0x004CDE30, ours
struct Ins_4ce8b0 {
    static void NFS_THISCALL Insert(Vector* self, unsigned* where,
                                    unsigned count, const unsigned* value) {
        reinterpret_cast<audio::SoundLoadWords*>(self)->InsertResidentBlocks(
            reinterpret_cast<unsigned char*>(where), count, value);
    }
};

// 0x004CE900 -> 0x004CE0C0, ours
struct Ins_4ce900 {
    static void NFS_THISCALL Insert(Vector* self, unsigned* where,
                                    unsigned count, const unsigned* value) {
        reinterpret_cast<audio::SoundLoadWords*>(self)->InsertUnk4c(
            reinterpret_cast<unsigned char*>(where), count, value);
    }
};

// 0x005AB230 -> 0x005AAC30, ours as nfs::stl::InsertNThroughPool_5aac30
struct Ins_5ab230 {
    static void NFS_THISCALL Insert(Vector* self, unsigned* where,
                                    unsigned count, const unsigned* value) {
        ::nfs::Named<InsertNFn>(&::nfs::stl::InsertNThroughPool_5aac30)(self, where, count, value);
    }
};

// 0x005D7610 -> 0x005D6E40, not ours yet
struct Ins_5d7610 {
    static void NFS_THISCALL Insert(Vector* self, unsigned* where,
                                    unsigned count, const unsigned* value) {
        ::nfs::CodeAt<InsertNFn>(0x005d6e40u)(self, where, count, value);
    }
};

// 0x005F2670 -> 0x005F01A0, ours
struct Ins_5f2670 {
    static void NFS_THISCALL Insert(Vector* self, unsigned* where,
                                    unsigned count, const unsigned* value) {
        InsertN<nfs::stl::Ops_5f01a0>(self, where, count, value);
    }
};

// 0x005F2B40 -> 0x005F06F0, ours
struct Ins_5f2b40 {
    static void NFS_THISCALL Insert(Vector* self, unsigned* where,
                                    unsigned count, const unsigned* value) {
        InsertN<nfs::stl::Ops_5f06f0>(self, where, count, value);
    }
};

// 0x005F2B90 -> 0x005F0C70, ours
struct Ins_5f2b90 {
    static void NFS_THISCALL Insert(Vector* self, unsigned* where,
                                    unsigned count, const unsigned* value) {
        InsertN<nfs::stl::Ops_5f0c70>(self, where, count, value);
    }
};

// 0x005F2C80 -> 0x005F0F00, ours
struct Ins_5f2c80 {
    static void NFS_THISCALL Insert(Vector* self, unsigned* where,
                                    unsigned count, const unsigned* value) {
        self->InsertWords(where, count, value);
    }
};

// 0x005F2D90 -> 0x005F1450, not ours yet
struct Ins_5f2d90 {
    static void NFS_THISCALL Insert(Vector* self, unsigned* where,
                                    unsigned count, const unsigned* value) {
        CodeAt<InsertNFn>(0x005f1450)(self, where, count, value);
    }
};

// 0x0061A050 -> 0x006170D0, ours
struct Ins_61a050 {
    static void NFS_THISCALL Insert(Vector* self, unsigned* where,
                                    unsigned count, const unsigned* value) {
        InsertN<nfs::stl::Ops_6170d0>(self, where, count, value);
    }
};

// 0x0061A220 -> 0x00617620, ours
struct Ins_61a220 {
    static void NFS_THISCALL Insert(Vector* self, unsigned* where,
                                    unsigned count, const unsigned* value) {
        InsertN<nfs::stl::Ops_617620>(self, where, count, value);
    }
};

// 0x00647850 -> 0x00646D60, ours now
struct Ins_647850 {
    static void NFS_THISCALL Insert(Vector* self, unsigned* where,
                                    unsigned count, const unsigned* value) {
        InsertN<nfs::stl::Ops_646d60>(self, where, count, value);
    }
};

// 0x006FB5A0 -> 0x006FA240, ours
struct Ins_6fb5a0 {
    static void NFS_THISCALL Insert(Vector* self, unsigned* where,
                                    unsigned count, const unsigned* value) {
        InsertN<nfs::stl::Ops_6fa240>(self, where, count, value);
    }
};

// 0x006FB6E0 -> 0x006FA920, ours
struct Ins_6fb6e0 {
    static void NFS_THISCALL Insert(Vector* self, unsigned* where,
                                    unsigned count, const unsigned* value) {
        InsertN<nfs::stl::Ops_6fa920>(self, where, count, value);
    }
};

// 0x006FBAC0 -> 0x006FA240, ours
struct Ins_6fbac0 {
    static void NFS_THISCALL Insert(Vector* self, unsigned* where,
                                    unsigned count, const unsigned* value) {
        InsertN<nfs::stl::Ops_6fa240>(self, where, count, value);
    }
};

// 0x007127E0 -> 0x00710670, ours
struct Ins_7127e0 {
    static void NFS_THISCALL Insert(Vector* self, unsigned* where,
                                    unsigned count, const unsigned* value) {
        InsertN<nfs::stl::Ops_710670>(self, where, count, value);
    }
};

// 0x00712970 -> 0x00710900, ours
struct Ins_712970 {
    static void NFS_THISCALL Insert(Vector* self, unsigned* where,
                                    unsigned count, const unsigned* value) {
        InsertN<nfs::stl::Ops_710900>(self, where, count, value);
    }
};

// 0x007129C0 -> 0x00710B90, ours
struct Ins_7129c0 {
    static void NFS_THISCALL Insert(Vector* self, unsigned* where,
                                    unsigned count, const unsigned* value) {
        InsertN<nfs::stl::Ops_710b90>(self, where, count, value);
    }
};

// 0x00712A10 -> 0x00710E20, ours
struct Ins_712a10 {
    static void NFS_THISCALL Insert(Vector* self, unsigned* where,
                                    unsigned count, const unsigned* value) {
        InsertN<nfs::stl::Ops_710e20>(self, where, count, value);
    }
};

// 0x00712AD0 -> 0x007113A0, ours
struct Ins_712ad0 {
    static void NFS_THISCALL Insert(Vector* self, unsigned* where,
                                    unsigned count, const unsigned* value) {
        InsertN<nfs::stl::Ops_7113a0>(self, where, count, value);
    }
};

// 0x00712B20 -> 0x00711630, ours
struct Ins_712b20 {
    static void NFS_THISCALL Insert(Vector* self, unsigned* where,
                                    unsigned count, const unsigned* value) {
        InsertN<nfs::stl::Ops_711630>(self, where, count, value);
    }
};

// 0x00713570 -> 0x00710670, ours
struct Ins_713570 {
    static void NFS_THISCALL Insert(Vector* self, unsigned* where,
                                    unsigned count, const unsigned* value) {
        InsertN<nfs::stl::Ops_710670>(self, where, count, value);
    }
};

// 0x0075E0B0 -> 0x0075CBE0, ours
struct Ins_75e0b0 {
    static void NFS_THISCALL Insert(Vector* self, unsigned* where,
                                    unsigned count, const unsigned* value) {
        InsertN<nfs::stl::Ops_75cbe0>(self, where, count, value);
    }
};

// 0x0075E1C0 -> 0x0075CE70, ours
struct Ins_75e1c0 {
    static void NFS_THISCALL Insert(Vector* self, unsigned* where,
                                    unsigned count, const unsigned* value) {
        InsertN<nfs::stl::Ops_75ce70>(self, where, count, value);
    }
};

// 0x00780D00 -> 0x0077DD30, ours
struct Ins_780d00 {
    static void NFS_THISCALL Insert(Vector* self, unsigned* where,
                                    unsigned count, const unsigned* value) {
        InsertN<nfs::stl::Ops_77dd30>(self, where, count, value);
    }
};

// 0x00780DC0 -> 0x0077EBA0, ours
struct Ins_780dc0 {
    static void NFS_THISCALL Insert(Vector* self, unsigned* where,
                                    unsigned count, const unsigned* value) {
        InsertN<nfs::stl::Ops_77eba0>(self, where, count, value);
    }
};

// 0x00780E10 -> 0x0077DFC0, ours
struct Ins_780e10 {
    static void NFS_THISCALL Insert(Vector* self, unsigned* where,
                                    unsigned count, const unsigned* value) {
        InsertN<nfs::stl::Ops_77dfc0>(self, where, count, value);
    }
};

// 0x007812E0 -> 0x0077F670, ours
struct Ins_7812e0 {
    static void NFS_THISCALL Insert(Vector* self, unsigned* where,
                                    unsigned count, const unsigned* value) {
        InsertN<nfs::stl::Ops_77f670>(self, where, count, value);
    }
};

// 0x004CEF20 -> fill 0x004C1980, insert 0x004CE0C0, ours
struct Push_4cef20 {
    static unsigned* Fill(unsigned* dest, unsigned count,
                          const unsigned* value) {
        return containers::FillWords(dest, count, value);
    }
    static void NFS_THISCALL Insert(Vector* self, unsigned* where,
                                    unsigned count, const unsigned* value) {
        reinterpret_cast<audio::SoundLoadWords*>(self)->InsertUnk4c(
            reinterpret_cast<unsigned char*>(where), count, value);
    }
};

// 0x005F3480 -> fill 0x005E7B20, insert 0x005F01A0, ours
struct Push_5f3480 {
    static unsigned* Fill(unsigned* dest, unsigned count,
                          const unsigned* value) {
        return ::nfs::containers::FillWords(dest, count, value);
    }
    static void NFS_THISCALL Insert(Vector* self, unsigned* where,
                                    unsigned count, const unsigned* value) {
        InsertN<nfs::stl::Ops_5f01a0>(self, where, count, value);
    }
};

// 0x005F3A00 -> fill 0x005E7B50, insert 0x005F06F0, ours
struct Push_5f3a00 {
    static unsigned* Fill(unsigned* dest, unsigned count,
                          const unsigned* value) {
        return ::nfs::containers::FillWords(dest, count, value);
    }
    static void NFS_THISCALL Insert(Vector* self, unsigned* where,
                                    unsigned count, const unsigned* value) {
        InsertN<nfs::stl::Ops_5f06f0>(self, where, count, value);
    }
};

// 0x005F3A70 -> fill 0x005E7B80, insert 0x005F0C70, ours
struct Push_5f3a70 {
    static unsigned* Fill(unsigned* dest, unsigned count,
                          const unsigned* value) {
        return ::nfs::containers::FillWords(dest, count, value);
    }
    static void NFS_THISCALL Insert(Vector* self, unsigned* where,
                                    unsigned count, const unsigned* value) {
        InsertN<nfs::stl::Ops_5f0c70>(self, where, count, value);
    }
};

// 0x0061C9C0 -> fill 0x0060D6B0, insert 0x006170D0, ours
struct Push_61c9c0 {
    static unsigned* Fill(unsigned* dest, unsigned count,
                          const unsigned* value) {
        return ::nfs::containers::FillWords(dest, count, value);
    }
    static void NFS_THISCALL Insert(Vector* self, unsigned* where,
                                    unsigned count, const unsigned* value) {
        InsertN<nfs::stl::Ops_6170d0>(self, where, count, value);
    }
};

// 0x0061CBE0 -> fill 0x0060D6E0, insert 0x00617620, ours
struct Push_61cbe0 {
    static unsigned* Fill(unsigned* dest, unsigned count,
                          const unsigned* value) {
        return ::nfs::containers::FillWords(dest, count, value);
    }
    static void NFS_THISCALL Insert(Vector* self, unsigned* where,
                                    unsigned count, const unsigned* value) {
        InsertN<nfs::stl::Ops_617620>(self, where, count, value);
    }
};

// 0x00647F30 -> fill 0x006378C0, insert 0x00646D60, ours now
struct Push_647f30 {
    static unsigned* Fill(unsigned* dest, unsigned count,
                          const unsigned* value) {
        return ::nfs::containers::FillWords(dest, count, value);
    }
    static void NFS_THISCALL Insert(Vector* self, unsigned* where,
                                    unsigned count, const unsigned* value) {
        InsertN<nfs::stl::Ops_646d60>(self, where, count, value);
    }
};

// 0x006FBB80 -> fill 0x006F0930, insert 0x006FA920, ours
struct Push_6fbb80 {
    static unsigned* Fill(unsigned* dest, unsigned count,
                          const unsigned* value) {
        return ::nfs::containers::FillWords(dest, count, value);
    }
    static void NFS_THISCALL Insert(Vector* self, unsigned* where,
                                    unsigned count, const unsigned* value) {
        InsertN<nfs::stl::Ops_6fa920>(self, where, count, value);
    }
};

// 0x00713600 -> fill 0x00706D70, insert 0x00710900, ours
struct Push_713600 {
    static unsigned* Fill(unsigned* dest, unsigned count,
                          const unsigned* value) {
        return ::nfs::containers::FillWords(dest, count, value);
    }
    static void NFS_THISCALL Insert(Vector* self, unsigned* where,
                                    unsigned count, const unsigned* value) {
        InsertN<nfs::stl::Ops_710900>(self, where, count, value);
    }
};

// 0x00713670 -> fill 0x00706DA0, insert 0x00710B90, ours
struct Push_713670 {
    static unsigned* Fill(unsigned* dest, unsigned count,
                          const unsigned* value) {
        return ::nfs::containers::FillWords(dest, count, value);
    }
    static void NFS_THISCALL Insert(Vector* self, unsigned* where,
                                    unsigned count, const unsigned* value) {
        InsertN<nfs::stl::Ops_710b90>(self, where, count, value);
    }
};

// 0x007136E0 -> fill 0x00706DD0, insert 0x00710670, ours
struct Push_7136e0 {
    static unsigned* Fill(unsigned* dest, unsigned count,
                          const unsigned* value) {
        return ::nfs::containers::FillWords(dest, count, value);
    }
    static void NFS_THISCALL Insert(Vector* self, unsigned* where,
                                    unsigned count, const unsigned* value) {
        InsertN<nfs::stl::Ops_710670>(self, where, count, value);
    }
};

// 0x00713750 -> fill 0x00706E00, insert 0x00710E20, ours
struct Push_713750 {
    static unsigned* Fill(unsigned* dest, unsigned count,
                          const unsigned* value) {
        return ::nfs::containers::FillWords(dest, count, value);
    }
    static void NFS_THISCALL Insert(Vector* self, unsigned* where,
                                    unsigned count, const unsigned* value) {
        InsertN<nfs::stl::Ops_710e20>(self, where, count, value);
    }
};

// 0x00713850 -> fill 0x00706E30, insert 0x007113A0, ours
struct Push_713850 {
    static unsigned* Fill(unsigned* dest, unsigned count,
                          const unsigned* value) {
        return ::nfs::containers::FillWords(dest, count, value);
    }
    static void NFS_THISCALL Insert(Vector* self, unsigned* where,
                                    unsigned count, const unsigned* value) {
        InsertN<nfs::stl::Ops_7113a0>(self, where, count, value);
    }
};

// 0x007138C0 -> fill 0x00706E60, insert 0x00711630, ours
struct Push_7138c0 {
    static unsigned* Fill(unsigned* dest, unsigned count,
                          const unsigned* value) {
        return ::nfs::containers::FillWords(dest, count, value);
    }
    static void NFS_THISCALL Insert(Vector* self, unsigned* where,
                                    unsigned count, const unsigned* value) {
        InsertN<nfs::stl::Ops_711630>(self, where, count, value);
    }
};

// 0x0075EC00 -> fill 0x0074CF90, insert 0x0075CBE0, ours
struct Push_75ec00 {
    static unsigned* Fill(unsigned* dest, unsigned count,
                          const unsigned* value) {
        return ::nfs::containers::FillWords(dest, count, value);
    }
    static void NFS_THISCALL Insert(Vector* self, unsigned* where,
                                    unsigned count, const unsigned* value) {
        InsertN<nfs::stl::Ops_75cbe0>(self, where, count, value);
    }
};

// 0x0075ECB0 -> fill 0x0074CFC0, insert 0x0075CE70, ours
struct Push_75ecb0 {
    static unsigned* Fill(unsigned* dest, unsigned count,
                          const unsigned* value) {
        return ::nfs::containers::FillWords(dest, count, value);
    }
    static void NFS_THISCALL Insert(Vector* self, unsigned* where,
                                    unsigned count, const unsigned* value) {
        InsertN<nfs::stl::Ops_75ce70>(self, where, count, value);
    }
};

// 0x00782150 -> fill 0x00772870, insert 0x0077DD30, ours
struct Push_782150 {
    static unsigned* Fill(unsigned* dest, unsigned count,
                          const unsigned* value) {
        return ::nfs::containers::FillWords(dest, count, value);
    }
    static void NFS_THISCALL Insert(Vector* self, unsigned* where,
                                    unsigned count, const unsigned* value) {
        InsertN<nfs::stl::Ops_77dd30>(self, where, count, value);
    }
};

// 0x00782250 -> fill 0x007728A0, insert 0x0077EBA0, ours
struct Push_782250 {
    static unsigned* Fill(unsigned* dest, unsigned count,
                          const unsigned* value) {
        return ::nfs::containers::FillWords(dest, count, value);
    }
    static void NFS_THISCALL Insert(Vector* self, unsigned* where,
                                    unsigned count, const unsigned* value) {
        InsertN<nfs::stl::Ops_77eba0>(self, where, count, value);
    }
};

// 0x007822C0 -> fill 0x007728F0, insert 0x0077DFC0, ours
struct Push_7822c0 {
    static unsigned* Fill(unsigned* dest, unsigned count,
                          const unsigned* value) {
        return ::nfs::containers::FillWords(dest, count, value);
    }
    static void NFS_THISCALL Insert(Vector* self, unsigned* where,
                                    unsigned count, const unsigned* value) {
        InsertN<nfs::stl::Ops_77dfc0>(self, where, count, value);
    }
};

// 0x00782710 -> fill 0x00772920, insert 0x0077F670, ours
struct Push_782710 {
    static unsigned* Fill(unsigned* dest, unsigned count,
                          const unsigned* value) {
        return ::nfs::containers::FillWords(dest, count, value);
    }
    static void NFS_THISCALL Insert(Vector* self, unsigned* where,
                                    unsigned count, const unsigned* value) {
        InsertN<nfs::stl::Ops_77f670>(self, where, count, value);
    }
};


// The seven push_back copies share the FillWords implementation at 0x004C1950.
//
// 0x004391D0 -> fill 0x0041E2F0, insert 0x004343F0, ours
struct Push_4391d0 {
    static unsigned* Fill(unsigned* dest, unsigned count,
                          const unsigned* value) {
        return ::nfs::containers::FillWords(dest, count, value);
    }
    static void NFS_THISCALL Insert(Vector* self, unsigned* where,
                                    unsigned count, const unsigned* value) {
        InsertN<nfs::stl::Ops_4343f0>(self, where, count, value);
    }
};

// 0x00439240 -> fill 0x0041E320, insert 0x00434680, ours
struct Push_439240 {
    static unsigned* Fill(unsigned* dest, unsigned count,
                          const unsigned* value) {
        return ::nfs::containers::FillWords(dest, count, value);
    }
    static void NFS_THISCALL Insert(Vector* self, unsigned* where,
                                    unsigned count, const unsigned* value) {
        InsertN<nfs::stl::Ops_434680>(self, where, count, value);
    }
};

// 0x0043C4E0 -> fill 0x0041E350, insert 0x00436760, ours
struct Push_43c4e0 {
    static unsigned* Fill(unsigned* dest, unsigned count,
                          const unsigned* value) {
        return ::nfs::containers::FillWords(dest, count, value);
    }
    static void NFS_THISCALL Insert(Vector* self, unsigned* where,
                                    unsigned count, const unsigned* value) {
        InsertN<nfs::stl::Ops_436760>(self, where, count, value);
    }
};

void NFS_THISCALL AppendPointerToVector(Vector* self, const unsigned* value) {
    PushBack<Push_43c4e0>(self, value);
}

// 0x0043C550 -> fill 0x0041E3B0, insert 0x004369F0, ours
struct Push_43c550 {
    static unsigned* Fill(unsigned* dest, unsigned count,
                          const unsigned* value) {
        return ::nfs::containers::FillWords(dest, count, value);
    }
    static void NFS_THISCALL Insert(Vector* self, unsigned* where,
                                    unsigned count, const unsigned* value) {
        InsertN<nfs::stl::Ops_4369f0>(self, where, count, value);
    }
};

// 0x0043C5C0 -> fill 0x0041E3E0, insert 0x00436C80, ours
struct Push_43c5c0 {
    static unsigned* Fill(unsigned* dest, unsigned count,
                          const unsigned* value) {
        return ::nfs::containers::FillWords(dest, count, value);
    }
    static void NFS_THISCALL Insert(Vector* self, unsigned* where,
                                    unsigned count, const unsigned* value) {
        InsertN<nfs::stl::Ops_436c80>(self, where, count, value);
    }
};

// 0x0043C740 -> fill 0x0041E410, insert 0x00437550, ours
struct Push_43c740 {
    static unsigned* Fill(unsigned* dest, unsigned count,
                          const unsigned* value) {
        return ::nfs::containers::FillWords(dest, count, value);
    }
    static void NFS_THISCALL Insert(Vector* self, unsigned* where,
                                    unsigned count, const unsigned* value) {
        InsertN<nfs::stl::Ops_437550>(self, where, count, value);
    }
};

// 0x0043C7B0 -> fill 0x0041E440, insert 0x004377E0, ours
struct Push_43c7b0 {
    static unsigned* Fill(unsigned* dest, unsigned count,
                          const unsigned* value) {
        return ::nfs::containers::FillWords(dest, count, value);
    }
    static void NFS_THISCALL Insert(Vector* self, unsigned* where,
                                    unsigned count, const unsigned* value) {
        InsertN<nfs::stl::Ops_4377e0>(self, where, count, value);
    }
};

// resize(n, value): 0x004CE820, 0x00780A20 and 0x00780BA0.
//
// Growing is _Insert_n at the end, and the count is asked for twice -- the
// original recomputes size() rather than keeping it, and so does this.
//
// Shrinking is where the spelling has to be read rather than glanced at. What
// MSVC emitted is
//
//     _Copy(_Last, _Last, _First + n)
//
// -- a move of the range from _Last to _Last, which is empty. On the way in it
// computes the length as `mov ecx,eax; sub ecx,eax`, one register from itself,
// and that is what makes it zero; the bytes never move. What pulls the end
// back is that _Copy answers its destination, and the answer is stored. The
// call is left standing because it is the original's and because
// msvc/copybytes.cpp answers the same thing.
//
// The three guards before it are the original's own and are kept in its order:
// a null _First, a count already at or below the wanted one, and a cut that
// lands exactly on the end.
//
// The filler is taken BY VALUE, not by reference: all three copies open the
// insert with `lea edx,[esp+0x10]; push edx` (0x004CE852, 0x00780A52 and
// 0x00780BD2), handing the insert the address of their own argument slot.
// Only the insert below it takes `const _Ty&`. Declared as a pointer, the
// value itself went in as one -- resize(0x0091234C, 7, 0) reached
// the repeated-word insert with a null filler and faulted on its first
// instruction, which dereferences the filler before any of the guards.
template <class T>
void NFS_THISCALL Resize(Vector* self, unsigned wanted, unsigned value) {
    if (Span(self->first, self->last) < wanted) {
        T::Insert(self, self->last, wanted - Span(self->first, self->last),
                  &value);
        return;
    }
    if (self->first == nullptr) {
        return;
    }
    unsigned* const last = self->last;
    if (wanted >= Span(self->first, last)) {
        return;
    }
    unsigned* const where = self->first + wanted;
    if (where == last) {
        return;
    }
    const unsigned bytes =
        static_cast<unsigned>(last - last) * sizeof(unsigned);
    unsigned char* const moved = static_cast<unsigned char*>(
        ::nfs::memory::Copy(where, last, bytes));
    self->last = reinterpret_cast<unsigned*>(moved + bytes);
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x005f01a0, nfs::stl::InsertN<nfs::stl::Ops_5f01a0>);
NFS_DIAGNOSTIC_CODE(0x005f01a0, nfs::stl::InsertN<nfs::stl::Ops_5f01a0>);
NFS_BIND_CODE(0x005f06f0, nfs::stl::InsertN<nfs::stl::Ops_5f06f0>);
NFS_DIAGNOSTIC_CODE(0x005f06f0, nfs::stl::InsertN<nfs::stl::Ops_5f06f0>);
NFS_BIND_CODE(0x005f0c70, nfs::stl::InsertN<nfs::stl::Ops_5f0c70>);
NFS_DIAGNOSTIC_CODE(0x005f0c70, nfs::stl::InsertN<nfs::stl::Ops_5f0c70>);
NFS_BIND_CODE(0x006170d0, nfs::stl::InsertN<nfs::stl::Ops_6170d0>);
NFS_DIAGNOSTIC_CODE(0x006170d0, nfs::stl::InsertN<nfs::stl::Ops_6170d0>);
NFS_BIND_CODE(0x00617620, nfs::stl::InsertN<nfs::stl::Ops_617620>);
NFS_DIAGNOSTIC_CODE(0x00617620, nfs::stl::InsertN<nfs::stl::Ops_617620>);
NFS_BIND_CODE(0x006fa240, nfs::stl::InsertN<nfs::stl::Ops_6fa240>);
NFS_DIAGNOSTIC_CODE(0x006fa240, nfs::stl::InsertN<nfs::stl::Ops_6fa240>);
NFS_BIND_CODE(0x006fa920, nfs::stl::InsertN<nfs::stl::Ops_6fa920>);
NFS_DIAGNOSTIC_CODE(0x006fa920, nfs::stl::InsertN<nfs::stl::Ops_6fa920>);
NFS_BIND_CODE(0x00710670, nfs::stl::InsertN<nfs::stl::Ops_710670>);
NFS_DIAGNOSTIC_CODE(0x00710670, nfs::stl::InsertN<nfs::stl::Ops_710670>);
NFS_BIND_CODE(0x00710900, nfs::stl::InsertN<nfs::stl::Ops_710900>);
NFS_DIAGNOSTIC_CODE(0x00710900, nfs::stl::InsertN<nfs::stl::Ops_710900>);
NFS_BIND_CODE(0x00710b90, nfs::stl::InsertN<nfs::stl::Ops_710b90>);
NFS_DIAGNOSTIC_CODE(0x00710b90, nfs::stl::InsertN<nfs::stl::Ops_710b90>);
NFS_BIND_CODE(0x00710e20, nfs::stl::InsertN<nfs::stl::Ops_710e20>);
NFS_DIAGNOSTIC_CODE(0x00710e20, nfs::stl::InsertN<nfs::stl::Ops_710e20>);
NFS_BIND_CODE(0x007113a0, nfs::stl::InsertN<nfs::stl::Ops_7113a0>);
NFS_DIAGNOSTIC_CODE(0x007113a0, nfs::stl::InsertN<nfs::stl::Ops_7113a0>);
NFS_BIND_CODE(0x00711630, nfs::stl::InsertN<nfs::stl::Ops_711630>);
NFS_DIAGNOSTIC_CODE(0x00711630, nfs::stl::InsertN<nfs::stl::Ops_711630>);
NFS_BIND_CODE(0x0075cbe0, nfs::stl::InsertN<nfs::stl::Ops_75cbe0>);
NFS_DIAGNOSTIC_CODE(0x0075cbe0, nfs::stl::InsertN<nfs::stl::Ops_75cbe0>);
NFS_BIND_CODE(0x0075ce70, nfs::stl::InsertN<nfs::stl::Ops_75ce70>);
NFS_DIAGNOSTIC_CODE(0x0075ce70, nfs::stl::InsertN<nfs::stl::Ops_75ce70>);
NFS_BIND_CODE(0x0077dd30, nfs::stl::InsertN<nfs::stl::Ops_77dd30>);
NFS_DIAGNOSTIC_CODE(0x0077dd30, nfs::stl::InsertN<nfs::stl::Ops_77dd30>);
NFS_BIND_CODE(0x0077dfc0, nfs::stl::InsertN<nfs::stl::Ops_77dfc0>);
NFS_DIAGNOSTIC_CODE(0x0077dfc0, nfs::stl::InsertN<nfs::stl::Ops_77dfc0>);
NFS_BIND_CODE(0x0077eba0, nfs::stl::InsertN<nfs::stl::Ops_77eba0>);
NFS_DIAGNOSTIC_CODE(0x0077eba0, nfs::stl::InsertN<nfs::stl::Ops_77eba0>);
NFS_BIND_CODE(0x0077f670, nfs::stl::InsertN<nfs::stl::Ops_77f670>);
NFS_DIAGNOSTIC_CODE(0x0077f670, nfs::stl::InsertN<nfs::stl::Ops_77f670>);

NFS_BIND_CODE(0x004396e0, nfs::stl::Insert1<nfs::stl::Ins_4396e0>);
NFS_DIAGNOSTIC_CODE(0x004396e0, nfs::stl::Insert1<nfs::stl::Ins_4396e0>);
NFS_BIND_CODE(0x004ce8b0, nfs::stl::Insert1<nfs::stl::Ins_4ce8b0>);
NFS_DIAGNOSTIC_CODE(0x004ce8b0, nfs::stl::Insert1<nfs::stl::Ins_4ce8b0>);
NFS_BIND_CODE(0x004ce900, nfs::stl::Insert1<nfs::stl::Ins_4ce900>);
NFS_DIAGNOSTIC_CODE(0x004ce900, nfs::stl::Insert1<nfs::stl::Ins_4ce900>);
NFS_BIND_CODE(0x005ab230, nfs::stl::Insert1<nfs::stl::Ins_5ab230>);
NFS_DIAGNOSTIC_CODE(0x005ab230, nfs::stl::Insert1<nfs::stl::Ins_5ab230>);
NFS_BIND_CODE(0x005d7610, nfs::stl::Insert1<nfs::stl::Ins_5d7610>);
NFS_DIAGNOSTIC_CODE(0x005d7610, nfs::stl::Insert1<nfs::stl::Ins_5d7610>);
NFS_BIND_CODE(0x005f2670, nfs::stl::Insert1<nfs::stl::Ins_5f2670>);
NFS_DIAGNOSTIC_CODE(0x005f2670, nfs::stl::Insert1<nfs::stl::Ins_5f2670>);
NFS_BIND_CODE(0x005f2b40, nfs::stl::Insert1<nfs::stl::Ins_5f2b40>);
NFS_DIAGNOSTIC_CODE(0x005f2b40, nfs::stl::Insert1<nfs::stl::Ins_5f2b40>);
NFS_BIND_CODE(0x005f2b90, nfs::stl::Insert1<nfs::stl::Ins_5f2b90>);
NFS_DIAGNOSTIC_CODE(0x005f2b90, nfs::stl::Insert1<nfs::stl::Ins_5f2b90>);
NFS_BIND_CODE(0x005f2c80, nfs::stl::Insert1<nfs::stl::Ins_5f2c80>);
NFS_DIAGNOSTIC_CODE(0x005f2c80, nfs::stl::Insert1<nfs::stl::Ins_5f2c80>);
NFS_BIND_CODE(0x005f2d90, nfs::stl::Insert1<nfs::stl::Ins_5f2d90>);
NFS_DIAGNOSTIC_CODE(0x005f2d90, nfs::stl::Insert1<nfs::stl::Ins_5f2d90>);
NFS_BIND_CODE(0x0061a050, nfs::stl::Insert1<nfs::stl::Ins_61a050>);
NFS_DIAGNOSTIC_CODE(0x0061a050, nfs::stl::Insert1<nfs::stl::Ins_61a050>);
NFS_BIND_CODE(0x0061a220, nfs::stl::Insert1<nfs::stl::Ins_61a220>);
NFS_DIAGNOSTIC_CODE(0x0061a220, nfs::stl::Insert1<nfs::stl::Ins_61a220>);
NFS_BIND_CODE(0x00647850, nfs::stl::Insert1<nfs::stl::Ins_647850>);
NFS_DIAGNOSTIC_CODE(0x00647850, nfs::stl::Insert1<nfs::stl::Ins_647850>);
NFS_BIND_CODE(0x006fb5a0, nfs::stl::Insert1<nfs::stl::Ins_6fb5a0>);
NFS_DIAGNOSTIC_CODE(0x006fb5a0, nfs::stl::Insert1<nfs::stl::Ins_6fb5a0>);
NFS_BIND_CODE(0x006fb6e0, nfs::stl::Insert1<nfs::stl::Ins_6fb6e0>);
NFS_DIAGNOSTIC_CODE(0x006fb6e0, nfs::stl::Insert1<nfs::stl::Ins_6fb6e0>);
NFS_BIND_CODE(0x006fbac0, nfs::stl::Insert1<nfs::stl::Ins_6fbac0>);
NFS_DIAGNOSTIC_CODE(0x006fbac0, nfs::stl::Insert1<nfs::stl::Ins_6fbac0>);
NFS_BIND_CODE(0x007127e0, nfs::stl::Insert1<nfs::stl::Ins_7127e0>);
NFS_DIAGNOSTIC_CODE(0x007127e0, nfs::stl::Insert1<nfs::stl::Ins_7127e0>);
NFS_BIND_CODE(0x00712970, nfs::stl::Insert1<nfs::stl::Ins_712970>);
NFS_DIAGNOSTIC_CODE(0x00712970, nfs::stl::Insert1<nfs::stl::Ins_712970>);
NFS_BIND_CODE(0x007129c0, nfs::stl::Insert1<nfs::stl::Ins_7129c0>);
NFS_DIAGNOSTIC_CODE(0x007129c0, nfs::stl::Insert1<nfs::stl::Ins_7129c0>);
NFS_BIND_CODE(0x00712a10, nfs::stl::Insert1<nfs::stl::Ins_712a10>);
NFS_DIAGNOSTIC_CODE(0x00712a10, nfs::stl::Insert1<nfs::stl::Ins_712a10>);
NFS_BIND_CODE(0x00712ad0, nfs::stl::Insert1<nfs::stl::Ins_712ad0>);
NFS_DIAGNOSTIC_CODE(0x00712ad0, nfs::stl::Insert1<nfs::stl::Ins_712ad0>);
NFS_BIND_CODE(0x00712b20, nfs::stl::Insert1<nfs::stl::Ins_712b20>);
NFS_DIAGNOSTIC_CODE(0x00712b20, nfs::stl::Insert1<nfs::stl::Ins_712b20>);
NFS_BIND_CODE(0x00713570, nfs::stl::Insert1<nfs::stl::Ins_713570>);
NFS_DIAGNOSTIC_CODE(0x00713570, nfs::stl::Insert1<nfs::stl::Ins_713570>);
NFS_BIND_CODE(0x0075e0b0, nfs::stl::Insert1<nfs::stl::Ins_75e0b0>);
NFS_DIAGNOSTIC_CODE(0x0075e0b0, nfs::stl::Insert1<nfs::stl::Ins_75e0b0>);
NFS_BIND_CODE(0x0075e1c0, nfs::stl::Insert1<nfs::stl::Ins_75e1c0>);
NFS_DIAGNOSTIC_CODE(0x0075e1c0, nfs::stl::Insert1<nfs::stl::Ins_75e1c0>);
NFS_BIND_CODE(0x00780d00, nfs::stl::Insert1<nfs::stl::Ins_780d00>);
NFS_DIAGNOSTIC_CODE(0x00780d00, nfs::stl::Insert1<nfs::stl::Ins_780d00>);
NFS_BIND_CODE(0x00780dc0, nfs::stl::Insert1<nfs::stl::Ins_780dc0>);
NFS_DIAGNOSTIC_CODE(0x00780dc0, nfs::stl::Insert1<nfs::stl::Ins_780dc0>);
NFS_BIND_CODE(0x00780e10, nfs::stl::Insert1<nfs::stl::Ins_780e10>);
NFS_DIAGNOSTIC_CODE(0x00780e10, nfs::stl::Insert1<nfs::stl::Ins_780e10>);
NFS_BIND_CODE(0x007812e0, nfs::stl::Insert1<nfs::stl::Ins_7812e0>);
NFS_DIAGNOSTIC_CODE(0x007812e0, nfs::stl::Insert1<nfs::stl::Ins_7812e0>);
NFS_BIND_CODE(0x004cef20, nfs::stl::PushBack<nfs::stl::Push_4cef20>);
NFS_DIAGNOSTIC_CODE(0x004cef20, nfs::stl::PushBack<nfs::stl::Push_4cef20>);
NFS_BIND_CODE(0x005f3480, nfs::stl::PushBack<nfs::stl::Push_5f3480>);
NFS_DIAGNOSTIC_CODE(0x005f3480, nfs::stl::PushBack<nfs::stl::Push_5f3480>);
NFS_BIND_CODE(0x005f3a00, nfs::stl::PushBack<nfs::stl::Push_5f3a00>);
NFS_DIAGNOSTIC_CODE(0x005f3a00, nfs::stl::PushBack<nfs::stl::Push_5f3a00>);
NFS_BIND_CODE(0x005f3a70, nfs::stl::PushBack<nfs::stl::Push_5f3a70>);
NFS_DIAGNOSTIC_CODE(0x005f3a70, nfs::stl::PushBack<nfs::stl::Push_5f3a70>);
NFS_BIND_CODE(0x0061c9c0, nfs::stl::PushBack<nfs::stl::Push_61c9c0>);
NFS_DIAGNOSTIC_CODE(0x0061c9c0, nfs::stl::PushBack<nfs::stl::Push_61c9c0>);
NFS_BIND_CODE(0x0061cbe0, nfs::stl::PushBack<nfs::stl::Push_61cbe0>);
NFS_DIAGNOSTIC_CODE(0x0061cbe0, nfs::stl::PushBack<nfs::stl::Push_61cbe0>);
NFS_BIND_CODE(0x00647f30, nfs::stl::PushBack<nfs::stl::Push_647f30>);
NFS_DIAGNOSTIC_CODE(0x00647f30, nfs::stl::PushBack<nfs::stl::Push_647f30>);
NFS_BIND_CODE(0x006fbb80, nfs::stl::PushBack<nfs::stl::Push_6fbb80>);
NFS_DIAGNOSTIC_CODE(0x006fbb80, nfs::stl::PushBack<nfs::stl::Push_6fbb80>);
NFS_BIND_CODE(0x00713600, nfs::stl::PushBack<nfs::stl::Push_713600>);
NFS_DIAGNOSTIC_CODE(0x00713600, nfs::stl::PushBack<nfs::stl::Push_713600>);
NFS_BIND_CODE(0x00713670, nfs::stl::PushBack<nfs::stl::Push_713670>);
NFS_DIAGNOSTIC_CODE(0x00713670, nfs::stl::PushBack<nfs::stl::Push_713670>);
NFS_BIND_CODE(0x007136e0, nfs::stl::PushBack<nfs::stl::Push_7136e0>);
NFS_DIAGNOSTIC_CODE(0x007136e0, nfs::stl::PushBack<nfs::stl::Push_7136e0>);
NFS_BIND_CODE(0x00713750, nfs::stl::PushBack<nfs::stl::Push_713750>);
NFS_DIAGNOSTIC_CODE(0x00713750, nfs::stl::PushBack<nfs::stl::Push_713750>);
NFS_BIND_CODE(0x00713850, nfs::stl::PushBack<nfs::stl::Push_713850>);
NFS_DIAGNOSTIC_CODE(0x00713850, nfs::stl::PushBack<nfs::stl::Push_713850>);
NFS_BIND_CODE(0x007138c0, nfs::stl::PushBack<nfs::stl::Push_7138c0>);
NFS_DIAGNOSTIC_CODE(0x007138c0, nfs::stl::PushBack<nfs::stl::Push_7138c0>);
NFS_BIND_CODE(0x0075ec00, nfs::stl::PushBack<nfs::stl::Push_75ec00>);
NFS_DIAGNOSTIC_CODE(0x0075ec00, nfs::stl::PushBack<nfs::stl::Push_75ec00>);
NFS_BIND_CODE(0x0075ecb0, nfs::stl::PushBack<nfs::stl::Push_75ecb0>);
NFS_DIAGNOSTIC_CODE(0x0075ecb0, nfs::stl::PushBack<nfs::stl::Push_75ecb0>);
NFS_BIND_CODE(0x00782150, nfs::stl::PushBack<nfs::stl::Push_782150>);
NFS_DIAGNOSTIC_CODE(0x00782150, nfs::stl::PushBack<nfs::stl::Push_782150>);
NFS_BIND_CODE(0x00782250, nfs::stl::PushBack<nfs::stl::Push_782250>);
NFS_DIAGNOSTIC_CODE(0x00782250, nfs::stl::PushBack<nfs::stl::Push_782250>);
NFS_BIND_CODE(0x007822c0, nfs::stl::PushBack<nfs::stl::Push_7822c0>);
NFS_DIAGNOSTIC_CODE(0x007822c0, nfs::stl::PushBack<nfs::stl::Push_7822c0>);
NFS_BIND_CODE(0x00782710, nfs::stl::PushBack<nfs::stl::Push_782710>);
NFS_DIAGNOSTIC_CODE(0x00782710, nfs::stl::PushBack<nfs::stl::Push_782710>);

// Bare-jmp thunks onto instantiations above: same body, new address.
NFS_BIND_CODE(0x004cf710, nfs::stl::PushBack<nfs::stl::Push_4cef20>);
NFS_DIAGNOSTIC_CODE(0x004cf710, nfs::stl::PushBack<nfs::stl::Push_4cef20>);
NFS_BIND_CODE(0x005f5230, nfs::stl::PushBack<nfs::stl::Push_5f3480>);
NFS_DIAGNOSTIC_CODE(0x005f5230, nfs::stl::PushBack<nfs::stl::Push_5f3480>);
NFS_BIND_CODE(0x005f5490, nfs::stl::PushBack<nfs::stl::Push_5f3a00>);
NFS_DIAGNOSTIC_CODE(0x005f5490, nfs::stl::PushBack<nfs::stl::Push_5f3a00>);
NFS_BIND_CODE(0x005f54a0, nfs::stl::PushBack<nfs::stl::Push_5f3a70>);
NFS_DIAGNOSTIC_CODE(0x005f54a0, nfs::stl::PushBack<nfs::stl::Push_5f3a70>);
NFS_BIND_CODE(0x0061d410, nfs::stl::PushBack<nfs::stl::Push_61c9c0>);
NFS_DIAGNOSTIC_CODE(0x0061d410, nfs::stl::PushBack<nfs::stl::Push_61c9c0>);
NFS_BIND_CODE(0x0061d4e0, nfs::stl::PushBack<nfs::stl::Push_61cbe0>);
NFS_DIAGNOSTIC_CODE(0x0061d4e0, nfs::stl::PushBack<nfs::stl::Push_61cbe0>);
NFS_BIND_CODE(0x00648550, nfs::stl::PushBack<nfs::stl::Push_647f30>);
NFS_DIAGNOSTIC_CODE(0x00648550, nfs::stl::PushBack<nfs::stl::Push_647f30>);
NFS_BIND_CODE(0x006fc260, nfs::stl::PushBack<nfs::stl::Push_6fbb80>);
NFS_DIAGNOSTIC_CODE(0x006fc260, nfs::stl::PushBack<nfs::stl::Push_6fbb80>);
NFS_BIND_CODE(0x00713a10, nfs::stl::PushBack<nfs::stl::Push_713600>);
NFS_DIAGNOSTIC_CODE(0x00713a10, nfs::stl::PushBack<nfs::stl::Push_713600>);
NFS_BIND_CODE(0x00713a20, nfs::stl::PushBack<nfs::stl::Push_713670>);
NFS_DIAGNOSTIC_CODE(0x00713a20, nfs::stl::PushBack<nfs::stl::Push_713670>);
NFS_BIND_CODE(0x00713a30, nfs::stl::PushBack<nfs::stl::Push_7136e0>);
NFS_DIAGNOSTIC_CODE(0x00713a30, nfs::stl::PushBack<nfs::stl::Push_7136e0>);
NFS_BIND_CODE(0x00713a40, nfs::stl::PushBack<nfs::stl::Push_713750>);
NFS_DIAGNOSTIC_CODE(0x00713a40, nfs::stl::PushBack<nfs::stl::Push_713750>);
NFS_BIND_CODE(0x00713a60, nfs::stl::PushBack<nfs::stl::Push_713850>);
NFS_DIAGNOSTIC_CODE(0x00713a60, nfs::stl::PushBack<nfs::stl::Push_713850>);
NFS_BIND_CODE(0x00713a70, nfs::stl::PushBack<nfs::stl::Push_7138c0>);
NFS_DIAGNOSTIC_CODE(0x00713a70, nfs::stl::PushBack<nfs::stl::Push_7138c0>);
NFS_BIND_CODE(0x0075ed40, nfs::stl::PushBack<nfs::stl::Push_75ec00>);
NFS_DIAGNOSTIC_CODE(0x0075ed40, nfs::stl::PushBack<nfs::stl::Push_75ec00>);
NFS_BIND_CODE(0x0075ed90, nfs::stl::PushBack<nfs::stl::Push_75ecb0>);
NFS_DIAGNOSTIC_CODE(0x0075ed90, nfs::stl::PushBack<nfs::stl::Push_75ecb0>);
NFS_BIND_CODE(0x00783350, nfs::stl::PushBack<nfs::stl::Push_782150>);
NFS_DIAGNOSTIC_CODE(0x00783350, nfs::stl::PushBack<nfs::stl::Push_782150>);
NFS_BIND_CODE(0x00783370, nfs::stl::PushBack<nfs::stl::Push_782250>);
NFS_DIAGNOSTIC_CODE(0x00783370, nfs::stl::PushBack<nfs::stl::Push_782250>);
NFS_BIND_CODE(0x00783380, nfs::stl::PushBack<nfs::stl::Push_7822c0>);
NFS_DIAGNOSTIC_CODE(0x00783380, nfs::stl::PushBack<nfs::stl::Push_7822c0>);
NFS_BIND_CODE(0x00783590, nfs::stl::PushBack<nfs::stl::Push_782710>);
NFS_DIAGNOSTIC_CODE(0x00783590, nfs::stl::PushBack<nfs::stl::Push_782710>);

NFS_BIND_CODE(0x004343f0, nfs::stl::InsertN<nfs::stl::Ops_4343f0>);
NFS_DIAGNOSTIC_CODE(0x004343f0, nfs::stl::InsertN<nfs::stl::Ops_4343f0>);
NFS_BIND_CODE(0x00434680, nfs::stl::InsertN<nfs::stl::Ops_434680>);
NFS_DIAGNOSTIC_CODE(0x00434680, nfs::stl::InsertN<nfs::stl::Ops_434680>);
NFS_BIND_CODE(0x00436760, nfs::stl::InsertN<nfs::stl::Ops_436760>);
NFS_DIAGNOSTIC_CODE(0x00436760, nfs::stl::InsertN<nfs::stl::Ops_436760>);
NFS_BIND_CODE(0x004369f0, nfs::stl::InsertN<nfs::stl::Ops_4369f0>);
NFS_DIAGNOSTIC_CODE(0x004369f0, nfs::stl::InsertN<nfs::stl::Ops_4369f0>);
NFS_BIND_CODE(0x00436c80, nfs::stl::InsertN<nfs::stl::Ops_436c80>);
NFS_DIAGNOSTIC_CODE(0x00436c80, nfs::stl::InsertN<nfs::stl::Ops_436c80>);
NFS_BIND_CODE(0x00437550, nfs::stl::InsertN<nfs::stl::Ops_437550>);
NFS_DIAGNOSTIC_CODE(0x00437550, nfs::stl::InsertN<nfs::stl::Ops_437550>);
NFS_BIND_CODE(0x004377e0, nfs::stl::InsertN<nfs::stl::Ops_4377e0>);
NFS_DIAGNOSTIC_CODE(0x004377e0, nfs::stl::InsertN<nfs::stl::Ops_4377e0>);
NFS_BIND_CODE(0x00646d60, nfs::stl::InsertN<nfs::stl::Ops_646d60>);
NFS_DIAGNOSTIC_CODE(0x00646d60, nfs::stl::InsertN<nfs::stl::Ops_646d60>);
NFS_BIND_CODE(0x005f1450, nfs::stl::InsertN<nfs::stl::Ops_5f1450>);
NFS_DIAGNOSTIC_CODE(0x005f1450, nfs::stl::InsertN<nfs::stl::Ops_5f1450>);

NFS_BIND_CODE(0x004391d0, nfs::stl::PushBack<nfs::stl::Push_4391d0>);
NFS_DIAGNOSTIC_CODE(0x004391d0, nfs::stl::PushBack<nfs::stl::Push_4391d0>);
NFS_BIND_CODE(0x00439240, nfs::stl::PushBack<nfs::stl::Push_439240>);
NFS_DIAGNOSTIC_CODE(0x00439240, nfs::stl::PushBack<nfs::stl::Push_439240>);
NFS_BIND_CODE(0x0043c4e0, nfs::stl::AppendPointerToVector);
NFS_DIAGNOSTIC_CODE(0x0043c4e0, nfs::stl::AppendPointerToVector);
NFS_BIND_CODE(0x0043c550, nfs::stl::PushBack<nfs::stl::Push_43c550>);
NFS_DIAGNOSTIC_CODE(0x0043c550, nfs::stl::PushBack<nfs::stl::Push_43c550>);
NFS_BIND_CODE(0x0043c5c0, nfs::stl::PushBack<nfs::stl::Push_43c5c0>);
NFS_DIAGNOSTIC_CODE(0x0043c5c0, nfs::stl::PushBack<nfs::stl::Push_43c5c0>);
NFS_BIND_CODE(0x0043c740, nfs::stl::PushBack<nfs::stl::Push_43c740>);
NFS_DIAGNOSTIC_CODE(0x0043c740, nfs::stl::PushBack<nfs::stl::Push_43c740>);
NFS_BIND_CODE(0x0043c7b0, nfs::stl::PushBack<nfs::stl::Push_43c7b0>);
NFS_DIAGNOSTIC_CODE(0x0043c7b0, nfs::stl::PushBack<nfs::stl::Push_43c7b0>);

// The same for the seven above: `jmp` thunks msvc/tiny5.cpp used to carry, and
// carried by address until the far end became ours.
NFS_BIND_CODE(0x0043c300, nfs::stl::PushBack<nfs::stl::Push_4391d0>);
NFS_DIAGNOSTIC_CODE(0x0043c300, nfs::stl::PushBack<nfs::stl::Push_4391d0>);
NFS_BIND_CODE(0x0043c310, nfs::stl::PushBack<nfs::stl::Push_439240>);
NFS_DIAGNOSTIC_CODE(0x0043c310, nfs::stl::PushBack<nfs::stl::Push_439240>);
NFS_BIND_CODE(0x0043dc70, nfs::stl::PushBack<nfs::stl::Push_43c4e0>);
NFS_DIAGNOSTIC_CODE(0x0043dc70, nfs::stl::PushBack<nfs::stl::Push_43c4e0>);
NFS_BIND_CODE(0x0043dcb0, nfs::stl::PushBack<nfs::stl::Push_43c550>);
NFS_DIAGNOSTIC_CODE(0x0043dcb0, nfs::stl::PushBack<nfs::stl::Push_43c550>);
NFS_BIND_CODE(0x0043dcc0, nfs::stl::PushBack<nfs::stl::Push_43c5c0>);
NFS_DIAGNOSTIC_CODE(0x0043dcc0, nfs::stl::PushBack<nfs::stl::Push_43c5c0>);
NFS_BIND_CODE(0x0043dcf0, nfs::stl::PushBack<nfs::stl::Push_43c740>);
NFS_DIAGNOSTIC_CODE(0x0043dcf0, nfs::stl::PushBack<nfs::stl::Push_43c740>);
NFS_BIND_CODE(0x0043dd00, nfs::stl::PushBack<nfs::stl::Push_43c7b0>);
NFS_DIAGNOSTIC_CODE(0x0043dd00, nfs::stl::PushBack<nfs::stl::Push_43c7b0>);

NFS_BIND_CODE(0x00780a20, nfs::stl::Resize<nfs::stl::Ins_780d00>);
NFS_DIAGNOSTIC_CODE(0x00780a20, nfs::stl::Resize<nfs::stl::Ins_780d00>);
NFS_BIND_CODE(0x00780ba0, nfs::stl::Resize<nfs::stl::Ins_780e10>);
NFS_DIAGNOSTIC_CODE(0x00780ba0, nfs::stl::Resize<nfs::stl::Ins_780e10>);
