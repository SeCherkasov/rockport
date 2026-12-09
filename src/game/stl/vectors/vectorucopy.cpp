#include "game/stl/algorithms/fillrecords.h"
#include "game/containers/pair_range.h"
#include "game/containers/word_record_range.h"
#include "game/containers/word_range.h"
#include "game/message/observers/subscription_storage.h"
#include "core/original.h"
#include "game/stl/vectors/vector.h"

#include "core/hook.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
}  // namespace nfs::stl



// vector::_Ucopy again, in the shape the compiler gave it the second time.
//
// Fifty-three of these, against the twenty-four in vectorops.cpp. They do the
// same job and forward to the same kind of free function, and they are a
// separate family only because the four bytes MSVC reserves for the dispatch
// tag are handled differently: there the reservation is a `push ecx` whose low
// byte is then cleared and read back, here it is a `push` of whatever happened
// to be in a register and the value is never touched. Five arguments reach the
// callee either way, and the callee reads three of them.
//
// So the tag passed on is uninitialised stack. That is not sloppiness on the
// original's part and it is not a bug: the argument's type is an empty class,
// there is nothing in it to read, and the only reason it is passed at all is
// that the STL's tag dispatch is written as an overload set. Ours passes a
// null in its place for the ones that still go through to the original, which
// is the same nothing.
//
// Twenty-six of the fifty-three forward to a uninitialized_copy that is
// already ours; those are registered straight onto the template in vector.h.
// The other twenty-seven still reach the original, and each of those gets a
// function of its own here so that the address stays visible to make abi.

// Two of the callees are ours now: the eight-byte copy and fill in
// stl/rangeops.cpp. They are called by name — OriginalAt on an address we have
// replaced comes straight back to us instead of reaching the original.

namespace nfs::stl {
struct Pair;
}  // namespace nfs::stl


namespace nfs::stl {
namespace {
// The callee as the thunk calls it: three arguments it reads, the vector it
// ignores, and the tag.
using TaggedFn = void*(void*, void*, void*, void*, void*);
}  // namespace

// 0x004C6DB0 -> 0x004B8180, ours
unsigned* NFS_THISCALL Ucopy_4c6db0(Vector*, unsigned* first,
                                    unsigned* last, unsigned* dest) {
    return reinterpret_cast<unsigned*>(::nfs::containers::PairRange::CopyForward(
        reinterpret_cast<const Pair*>(first),
        reinterpret_cast<const Pair*>(last),
        reinterpret_cast<Pair*>(dest)));
}
// 0x00506830 -> 0x00500910, ours
unsigned* NFS_THISCALL Ucopy_506830(Vector*, unsigned* first,
                                    unsigned* last, unsigned* dest) {
    return reinterpret_cast<unsigned*>(::nfs::containers::PairRange::CopyForward(
        reinterpret_cast<const Pair*>(first),
        reinterpret_cast<const Pair*>(last),
        reinterpret_cast<Pair*>(dest)));
}
// 0x005084A0 -> 0x00504B70, ours
unsigned* NFS_THISCALL Ucopy_5084a0(Vector*, unsigned* first,
                                    unsigned* last, unsigned* dest) {
    return reinterpret_cast<unsigned*>(::nfs::containers::PairRange::CopyForward(
        reinterpret_cast<const Pair*>(first),
        reinterpret_cast<const Pair*>(last),
        reinterpret_cast<Pair*>(dest)));
}
// 0x005D34E0 -> 0x005CDCC0, ours
unsigned* NFS_THISCALL Ucopy_5d34e0(Vector*, unsigned* first,
                                    unsigned* last, unsigned* dest) {
    return reinterpret_cast<unsigned*>(::nfs::containers::PairRange::CopyForward(
        reinterpret_cast<const Pair*>(first),
        reinterpret_cast<const Pair*>(last),
        reinterpret_cast<Pair*>(dest)));
}
// 0x005D48A0 -> 0x005D1770, ours
unsigned* NFS_THISCALL Ucopy_5d48a0(Vector*, unsigned* first,
                                    unsigned* last, unsigned* dest) {
    return reinterpret_cast<unsigned*>(::nfs::containers::PairRange::CopyForward(
        reinterpret_cast<const Pair*>(first),
        reinterpret_cast<const Pair*>(last),
        reinterpret_cast<Pair*>(dest)));
}
// 0x005D48C0 -> 0x005D17A0, ours
unsigned* NFS_THISCALL Ucopy_5d48c0(Vector*, unsigned* first,
                                    unsigned* last, unsigned* dest) {
    return reinterpret_cast<unsigned*>(::nfs::containers::PairRange::CopyForward(
        reinterpret_cast<const Pair*>(first),
        reinterpret_cast<const Pair*>(last),
        reinterpret_cast<Pair*>(dest)));
}
// 0x005D4950 -> 0x005D17D0, ours
unsigned* NFS_THISCALL Ucopy_5d4950(Vector*, unsigned* first,
                                    unsigned* last, unsigned* dest) {
    return reinterpret_cast<unsigned*>(::nfs::containers::PairRange::CopyForward(
        reinterpret_cast<const Pair*>(first),
        reinterpret_cast<const Pair*>(last),
        reinterpret_cast<Pair*>(dest)));
}
// 0x005D4980 -> 0x005D1800, ours
unsigned* NFS_THISCALL Ucopy_5d4980(Vector*, unsigned* first,
                                    unsigned* last, unsigned* dest) {
    return reinterpret_cast<unsigned*>(::nfs::containers::PairRange::CopyForward(
        reinterpret_cast<const Pair*>(first),
        reinterpret_cast<const Pair*>(last),
        reinterpret_cast<Pair*>(dest)));
}
// 0x005D5D20 -> 0x005D4E80
unsigned* NFS_THISCALL Ucopy_5d5d20(Vector* self, unsigned* first,
                                    unsigned* last, unsigned* dest) {
    return static_cast<unsigned*>(
        ::nfs::CodeAt<TaggedFn>(0x005d4e80u)(first, last, dest, self, nullptr));
}
// 0x005D5D90 -> 0x005D4EB0
unsigned* NFS_THISCALL Ucopy_5d5d90(Vector* self, unsigned* first,
                                    unsigned* last, unsigned* dest) {
    return static_cast<unsigned*>(
        ::nfs::CodeAt<TaggedFn>(0x005d4eb0u)(first, last, dest, self, nullptr));
}
// 0x0065E480 -> 0x00657BE0
unsigned* NFS_THISCALL Ucopy_65e480(Vector*, unsigned* first,
                                    unsigned* last, unsigned* dest) {
    return reinterpret_cast<unsigned*>(message::CopySubscriptions(
        reinterpret_cast<const message::Subscription*>(first),
        reinterpret_cast<const message::Subscription*>(last),
        reinterpret_cast<message::Subscription*>(dest)));
}
// 0x0065F4D0 -> 0x0065D370
unsigned* NFS_THISCALL Ucopy_65f4d0(Vector*, unsigned* first,
                                    unsigned* last, unsigned* dest) {
    return reinterpret_cast<unsigned*>(message::CopySubscriptions(
        reinterpret_cast<const message::Subscription*>(first),
        reinterpret_cast<const message::Subscription*>(last),
        reinterpret_cast<message::Subscription*>(dest)));
}
// 0x0067ACF0 -> 0x0066F560, ours
unsigned* NFS_THISCALL Ucopy_67acf0(Vector*, unsigned* first,
                                    unsigned* last, unsigned* dest) {
    return reinterpret_cast<unsigned*>(::nfs::containers::PairRange::CopyForward(
        reinterpret_cast<const Pair*>(first),
        reinterpret_cast<const Pair*>(last),
        reinterpret_cast<Pair*>(dest)));
}
// 0x0067DDA0 -> 0x00676A00, ours
unsigned* NFS_THISCALL Ucopy_67dda0(Vector*, unsigned* first,
                                    unsigned* last, unsigned* dest) {
    return reinterpret_cast<unsigned*>(::nfs::containers::PairRange::CopyForward(
        reinterpret_cast<const Pair*>(first),
        reinterpret_cast<const Pair*>(last),
        reinterpret_cast<Pair*>(dest)));
}
// 0x006E2200 -> 0x006DA000
unsigned* NFS_THISCALL Ucopy_6e2200(Vector* self, unsigned* first,
                                    unsigned* last, unsigned* dest) {
    return static_cast<unsigned*>(
        ::nfs::CodeAt<TaggedFn>(0x006da000u)(first, last, dest, self, nullptr));
}
// 0x006E22A0 -> 0x006DA040
unsigned* NFS_THISCALL Ucopy_6e22a0(Vector* self, unsigned* first,
                                    unsigned* last, unsigned* dest) {
    return static_cast<unsigned*>(
        ::nfs::CodeAt<TaggedFn>(0x006da040u)(first, last, dest, self, nullptr));
}
// 0x006E22D0 -> 0x006DA080, ours
unsigned* NFS_THISCALL Ucopy_6e22d0(Vector*, unsigned* first,
                                    unsigned* last, unsigned* dest) {
    return static_cast<unsigned*>(nfs::stl::CopySixWordRecordsIntoStorage(first, last, dest));
}
// 0x006E2980 -> 0x006DDAA0, ours
unsigned* NFS_THISCALL Ucopy_6e2980(Vector*, unsigned* first,
                                    unsigned* last, unsigned* dest) {
    return reinterpret_cast<unsigned*>(::nfs::containers::PairRange::CopyForward(
        reinterpret_cast<const Pair*>(first),
        reinterpret_cast<const Pair*>(last),
        reinterpret_cast<Pair*>(dest)));
}
// 0x006F3E20 -> 0x006EC370, ours
unsigned* NFS_THISCALL Ucopy_6f3e20(Vector*, unsigned* first,
                                    unsigned* last, unsigned* dest) {
    return nfs::stl::CopyFourWordRecordsIntoStorage(first, last, dest);
}
// 0x006F68F0 -> 0x006F08F0, ours
unsigned* NFS_THISCALL Ucopy_6f68f0(Vector*, unsigned* first,
                                    unsigned* last, unsigned* dest) {
    return nfs::stl::CopyFourWordRecordsIntoStorage(first, last, dest);
}
// 0x00708F00 -> 0x00703B10
unsigned* NFS_THISCALL Ucopy_708f00(Vector* self, unsigned* first,
                                    unsigned* last, unsigned* dest) {
    return static_cast<unsigned*>(
        CodeAt<TaggedFn>(0x00703b10)(first, last, dest, self, nullptr));
}
// 0x0070B670 -> 0x00706C90, ours
unsigned* NFS_THISCALL Ucopy_70b670(Vector*, unsigned* first,
                                    unsigned* last, unsigned* dest) {
    return reinterpret_cast<unsigned*>(::nfs::containers::PairRange::CopyForward(
        reinterpret_cast<const Pair*>(first),
        reinterpret_cast<const Pair*>(last),
        reinterpret_cast<Pair*>(dest)));
}
// 0x0070B6E0 -> 0x00706D10
unsigned* NFS_THISCALL Ucopy_70b6e0(Vector* self, unsigned* first,
                                    unsigned* last, unsigned* dest) {
    return static_cast<unsigned*>(
        CodeAt<TaggedFn>(0x00706d10)(first, last, dest, self, nullptr));
}
// 0x0077A310 -> 0x0076C160
unsigned* NFS_THISCALL Ucopy_77a310(Vector* self, unsigned* first,
                                    unsigned* last, unsigned* dest) {
    return static_cast<unsigned*>(
        CodeAt<TaggedFn>(0x0076c160)(first, last, dest, self, nullptr));
}
// 0x0077A390 -> 0x0076C190
unsigned* NFS_THISCALL Ucopy_77a390(Vector* self, unsigned* first,
                                    unsigned* last, unsigned* dest) {
    return static_cast<unsigned*>(
        CodeAt<TaggedFn>(0x0076c190)(first, last, dest, self, nullptr));
}
// 0x0077C970 -> 0x00772790
unsigned* NFS_THISCALL Ucopy_77c970(Vector* self, unsigned* first,
                                    unsigned* last, unsigned* dest) {
    return static_cast<unsigned*>(
        CodeAt<TaggedFn>(0x00772790)(first, last, dest, self, nullptr));
}
// 0x0077C990 -> 0x007727C0
unsigned* NFS_THISCALL Ucopy_77c990(Vector* self, unsigned* first,
                                    unsigned* last, unsigned* dest) {
    return static_cast<unsigned*>(
        CodeAt<TaggedFn>(0x007727c0)(first, last, dest, self, nullptr));
}

// 0x00425630 -> 0x0040F530, ours
unsigned* NFS_THISCALL Ucopy_425630(Vector*, unsigned* first,
                                    unsigned* last, unsigned* dest) {
    return reinterpret_cast<unsigned*>(::nfs::containers::PairRange::CopyForward(
        reinterpret_cast<const Pair*>(first),
        reinterpret_cast<const Pair*>(last),
        reinterpret_cast<Pair*>(dest)));
}
// 0x0077D1D0 -> 0x0077A650, ours. The same body as 0x00425630 over the other
// copy of the range copy, which is a body of its own rather than a twin of
// 0x0040F530, so the call goes by address.
unsigned* NFS_THISCALL Ucopy_77d1d0(Vector*, unsigned* first,
                                    unsigned* last, unsigned* dest) {
    return ::nfs::containers::CopyWords(
        first, last, dest);
}

// 0x00425740 -> 0x0040F560, ours
unsigned* NFS_THISCALL Ucopy_425740(Vector*, unsigned* first,
                                    unsigned* last, unsigned* dest) {
    return reinterpret_cast<unsigned*>(::nfs::containers::PairRange::CopyForward(
        reinterpret_cast<const Pair*>(first),
        reinterpret_cast<const Pair*>(last),
        reinterpret_cast<Pair*>(dest)));
}
// 0x00425760 -> 0x0040F590
unsigned* NFS_THISCALL Ucopy_425760(Vector* self, unsigned* first,
                                    unsigned* last, unsigned* dest) {
    return static_cast<unsigned*>(
        ::nfs::CodeAt<TaggedFn>(0x0040f590u)(first, last, dest, self, nullptr));
}
// 0x00425780 -> 0x0040F5D0, ours
unsigned* NFS_THISCALL Ucopy_425780(Vector*, unsigned* first,
                                    unsigned* last, unsigned* dest) {
    return ::nfs::containers::WordRecordRange<7>::CopyForward(first, last, dest);
}
// 0x004257A0 -> 0x0040F630
unsigned* NFS_THISCALL Ucopy_4257a0(Vector* self, unsigned* first,
                                    unsigned* last, unsigned* dest) {
    return static_cast<unsigned*>(
        ::nfs::CodeAt<TaggedFn>(0x0040f630u)(first, last, dest, self, nullptr));
}
// 0x0042D4E0 -> 0x0041E1C0, ours
unsigned* NFS_THISCALL Ucopy_42d4e0(Vector*, unsigned* first,
                                    unsigned* last, unsigned* dest) {
    return reinterpret_cast<unsigned*>(::nfs::containers::PairRange::CopyForward(
        reinterpret_cast<const Pair*>(first),
        reinterpret_cast<const Pair*>(last),
        reinterpret_cast<Pair*>(dest)));
}
// 0x0042D500 -> 0x0041E1F0, ours
unsigned* NFS_THISCALL Ucopy_42d500(Vector*, unsigned* first,
                                    unsigned* last, unsigned* dest) {
    return reinterpret_cast<unsigned*>(::nfs::containers::PairRange::CopyForward(
        reinterpret_cast<const Pair*>(first),
        reinterpret_cast<const Pair*>(last),
        reinterpret_cast<Pair*>(dest)));
}
// 0x0042D520 -> 0x0041E220
unsigned* NFS_THISCALL Ucopy_42d520(Vector* self, unsigned* first,
                                    unsigned* last, unsigned* dest) {
    return static_cast<unsigned*>(
        CodeAt<TaggedFn>(0x0041e220)(first, last, dest, self, nullptr));
}
// 0x0042D540 -> 0x0041E250, ours
unsigned* NFS_THISCALL Ucopy_42d540(Vector*, unsigned* first,
                                    unsigned* last, unsigned* dest) {
    return ::nfs::containers::CopyWords(first, last, dest);
}
// 0x0042D560 -> 0x0041E280, ours
unsigned* NFS_THISCALL Ucopy_42d560(Vector*, unsigned* first,
                                    unsigned* last, unsigned* dest) {
    return ::nfs::containers::CopyWords(first, last, dest);
}
// 0x0042D580 -> 0x0041E2B0
unsigned* NFS_THISCALL Ucopy_42d580(Vector* self, unsigned* first,
                                    unsigned* last, unsigned* dest) {
    return static_cast<unsigned*>(
        ::nfs::CodeAt<TaggedFn>(0x0041e2b0u)(first, last, dest, self, nullptr));
}
// 0x0042D670 -> 0x0041E380
unsigned* NFS_THISCALL Ucopy_42d670(Vector* self, unsigned* first,
                                    unsigned* last, unsigned* dest) {
    return static_cast<unsigned*>(
        CodeAt<TaggedFn>(0x0041e380)(first, last, dest, self, nullptr));
}
// 0x0042D820 -> 0x0041E4D0, ours
unsigned* NFS_THISCALL Ucopy_42d820(Vector*, unsigned* first,
                                    unsigned* last, unsigned* dest) {
    return ::nfs::containers::WordRecordRange<8>::CopyForward(first, last, dest);
}
// 0x00430500 -> 0x00425DF0, ours
unsigned* NFS_THISCALL Ucopy_430500(Vector*, unsigned* first,
                                    unsigned* last, unsigned* dest) {
    return ::nfs::containers::CopyWords(first, last, dest);
}
// 0x00430520 -> 0x00425E20, ours
unsigned* NFS_THISCALL Ucopy_430520(Vector*, unsigned* first,
                                    unsigned* last, unsigned* dest) {
    return ::nfs::containers::WordRecordRange<7>::CopyForward(first, last, dest);
}
// 0x00430540 -> 0x00425E80, ours
unsigned* NFS_THISCALL Ucopy_430540(Vector*, unsigned* first,
                                    unsigned* last, unsigned* dest) {
    return ::nfs::containers::CopyWords(first, last, dest);
}
// 0x00430560 -> 0x00425EB0, ours
unsigned* NFS_THISCALL Ucopy_430560(Vector*, unsigned* first,
                                    unsigned* last, unsigned* dest) {
    return ::nfs::containers::CopyWords(first, last, dest);
}
// 0x00430580 -> 0x00425EE0
unsigned* NFS_THISCALL Ucopy_430580(Vector* self, unsigned* first,
                                    unsigned* last, unsigned* dest) {
    return static_cast<unsigned*>(
        ::nfs::CodeAt<TaggedFn>(0x00425ee0u)(first, last, dest, self, nullptr));
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x004c6db0, nfs::stl::Ucopy_4c6db0);
NFS_DIAGNOSTIC_CODE(0x004c6db0, nfs::stl::Ucopy_4c6db0);
NFS_BIND_CODE(0x004c97e0, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_DIAGNOSTIC_CODE(0x004c97e0, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_BIND_CODE(0x004c9800, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_DIAGNOSTIC_CODE(0x004c9800, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_BIND_CODE(0x004f4750, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_DIAGNOSTIC_CODE(0x004f4750, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_BIND_CODE(0x00506830, nfs::stl::Ucopy_506830);
NFS_DIAGNOSTIC_CODE(0x00506830, nfs::stl::Ucopy_506830);
NFS_BIND_CODE(0x005084a0, nfs::stl::Ucopy_5084a0);
NFS_DIAGNOSTIC_CODE(0x005084a0, nfs::stl::Ucopy_5084a0);
NFS_BIND_CODE(0x005a64d0, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_DIAGNOSTIC_CODE(0x005a64d0, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_BIND_CODE(0x005d34e0, nfs::stl::Ucopy_5d34e0);
NFS_DIAGNOSTIC_CODE(0x005d34e0, nfs::stl::Ucopy_5d34e0);
NFS_BIND_CODE(0x005d48a0, nfs::stl::Ucopy_5d48a0);
NFS_DIAGNOSTIC_CODE(0x005d48a0, nfs::stl::Ucopy_5d48a0);
NFS_BIND_CODE(0x005d48c0, nfs::stl::Ucopy_5d48c0);
NFS_DIAGNOSTIC_CODE(0x005d48c0, nfs::stl::Ucopy_5d48c0);
NFS_BIND_CODE(0x005d4950, nfs::stl::Ucopy_5d4950);
NFS_DIAGNOSTIC_CODE(0x005d4950, nfs::stl::Ucopy_5d4950);
NFS_BIND_CODE(0x005d4980, nfs::stl::Ucopy_5d4980);
NFS_DIAGNOSTIC_CODE(0x005d4980, nfs::stl::Ucopy_5d4980);
NFS_BIND_CODE(0x005d5d20, nfs::stl::Ucopy_5d5d20);
NFS_DIAGNOSTIC_CODE(0x005d5d20, nfs::stl::Ucopy_5d5d20);
NFS_BIND_CODE(0x005d5d90, nfs::stl::Ucopy_5d5d90);
NFS_DIAGNOSTIC_CODE(0x005d5d90, nfs::stl::Ucopy_5d5d90);
NFS_BIND_CODE(0x005ead70, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_DIAGNOSTIC_CODE(0x005ead70, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_BIND_CODE(0x005ecce0, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_DIAGNOSTIC_CODE(0x005ecce0, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_BIND_CODE(0x005ecd00, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_DIAGNOSTIC_CODE(0x005ecd00, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_BIND_CODE(0x005ecd20, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_DIAGNOSTIC_CODE(0x005ecd20, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_BIND_CODE(0x005ecdd0, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_DIAGNOSTIC_CODE(0x005ecdd0, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_BIND_CODE(0x005ee760, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_DIAGNOSTIC_CODE(0x005ee760, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_BIND_CODE(0x00612d50, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_DIAGNOSTIC_CODE(0x00612d50, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_BIND_CODE(0x00612d70, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_DIAGNOSTIC_CODE(0x00612d70, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_BIND_CODE(0x006136a0, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_DIAGNOSTIC_CODE(0x006136a0, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_BIND_CODE(0x006447c0, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_DIAGNOSTIC_CODE(0x006447c0, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_BIND_CODE(0x0065e480, nfs::stl::Ucopy_65e480);
NFS_DIAGNOSTIC_CODE(0x0065e480, nfs::stl::Ucopy_65e480);
NFS_BIND_CODE(0x0065f4d0, nfs::stl::Ucopy_65f4d0);
NFS_DIAGNOSTIC_CODE(0x0065f4d0, nfs::stl::Ucopy_65f4d0);
NFS_BIND_CODE(0x0067acf0, nfs::stl::Ucopy_67acf0);
NFS_DIAGNOSTIC_CODE(0x0067acf0, nfs::stl::Ucopy_67acf0);
NFS_BIND_CODE(0x0067dda0, nfs::stl::Ucopy_67dda0);
NFS_DIAGNOSTIC_CODE(0x0067dda0, nfs::stl::Ucopy_67dda0);
NFS_BIND_CODE(0x006e2200, nfs::stl::Ucopy_6e2200);
NFS_DIAGNOSTIC_CODE(0x006e2200, nfs::stl::Ucopy_6e2200);
NFS_BIND_CODE(0x006e22a0, nfs::stl::Ucopy_6e22a0);
NFS_DIAGNOSTIC_CODE(0x006e22a0, nfs::stl::Ucopy_6e22a0);
NFS_BIND_CODE(0x006e22d0, nfs::stl::Ucopy_6e22d0);
NFS_DIAGNOSTIC_CODE(0x006e22d0, nfs::stl::Ucopy_6e22d0);
NFS_BIND_CODE(0x006e2980, nfs::stl::Ucopy_6e2980);
NFS_DIAGNOSTIC_CODE(0x006e2980, nfs::stl::Ucopy_6e2980);
NFS_BIND_CODE(0x006f3e20, nfs::stl::Ucopy_6f3e20);
NFS_DIAGNOSTIC_CODE(0x006f3e20, nfs::stl::Ucopy_6f3e20);
NFS_BIND_CODE(0x006f68b0, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_DIAGNOSTIC_CODE(0x006f68b0, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_BIND_CODE(0x006f68d0, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_DIAGNOSTIC_CODE(0x006f68d0, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_BIND_CODE(0x006f68f0, nfs::stl::Ucopy_6f68f0);
NFS_DIAGNOSTIC_CODE(0x006f68f0, nfs::stl::Ucopy_6f68f0);
NFS_BIND_CODE(0x006f7c60, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_DIAGNOSTIC_CODE(0x006f7c60, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_BIND_CODE(0x00708f00, nfs::stl::Ucopy_708f00);
NFS_DIAGNOSTIC_CODE(0x00708f00, nfs::stl::Ucopy_708f00);
NFS_BIND_CODE(0x0070b630, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_DIAGNOSTIC_CODE(0x0070b630, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_BIND_CODE(0x0070b650, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_DIAGNOSTIC_CODE(0x0070b650, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_BIND_CODE(0x0070b670, nfs::stl::Ucopy_70b670);
NFS_DIAGNOSTIC_CODE(0x0070b670, nfs::stl::Ucopy_70b670);
NFS_BIND_CODE(0x0070b6c0, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_DIAGNOSTIC_CODE(0x0070b6c0, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_BIND_CODE(0x0070b6e0, nfs::stl::Ucopy_70b6e0);
NFS_DIAGNOSTIC_CODE(0x0070b6e0, nfs::stl::Ucopy_70b6e0);
NFS_BIND_CODE(0x0070b700, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_DIAGNOSTIC_CODE(0x0070b700, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_BIND_CODE(0x0070dfb0, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_DIAGNOSTIC_CODE(0x0070dfb0, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_BIND_CODE(0x0075aa90, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_DIAGNOSTIC_CODE(0x0075aa90, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_BIND_CODE(0x0075aab0, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_DIAGNOSTIC_CODE(0x0075aab0, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_BIND_CODE(0x0077a310, nfs::stl::Ucopy_77a310);
NFS_DIAGNOSTIC_CODE(0x0077a310, nfs::stl::Ucopy_77a310);
NFS_BIND_CODE(0x0077a390, nfs::stl::Ucopy_77a390);
NFS_DIAGNOSTIC_CODE(0x0077a390, nfs::stl::Ucopy_77a390);
NFS_BIND_CODE(0x0077c970, nfs::stl::Ucopy_77c970);
NFS_DIAGNOSTIC_CODE(0x0077c970, nfs::stl::Ucopy_77c970);
NFS_BIND_CODE(0x0077c990, nfs::stl::Ucopy_77c990);
NFS_DIAGNOSTIC_CODE(0x0077c990, nfs::stl::Ucopy_77c990);
NFS_BIND_CODE(0x0077c9b0, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_DIAGNOSTIC_CODE(0x0077c9b0, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_BIND_CODE(0x0077c9d0, nfs::stl::Ucopy<::nfs::containers::CopyWords>);
NFS_DIAGNOSTIC_CODE(0x0077c9d0, nfs::stl::Ucopy<::nfs::containers::CopyWords>);

// Batch 20. Eighteen more of the same thunk. Nine of the targets are ours
// and are called by name; going through OriginalAt for those would land on
// our own detour instead of the original.
NFS_BIND_CODE(0x00425630, nfs::stl::Ucopy_425630);
NFS_DIAGNOSTIC_CODE(0x00425630, nfs::stl::Ucopy_425630);
NFS_BIND_CODE(0x0077d1d0, nfs::stl::Ucopy_77d1d0);
NFS_DIAGNOSTIC_CODE(0x0077d1d0, nfs::stl::Ucopy_77d1d0);
NFS_BIND_CODE(0x00425740, nfs::stl::Ucopy_425740);
NFS_DIAGNOSTIC_CODE(0x00425740, nfs::stl::Ucopy_425740);
NFS_BIND_CODE(0x00425760, nfs::stl::Ucopy_425760);
NFS_DIAGNOSTIC_CODE(0x00425760, nfs::stl::Ucopy_425760);
NFS_BIND_CODE(0x00425780, nfs::stl::Ucopy_425780);
NFS_DIAGNOSTIC_CODE(0x00425780, nfs::stl::Ucopy_425780);
NFS_BIND_CODE(0x004257a0, nfs::stl::Ucopy_4257a0);
NFS_DIAGNOSTIC_CODE(0x004257a0, nfs::stl::Ucopy_4257a0);
NFS_BIND_CODE(0x0042d4e0, nfs::stl::Ucopy_42d4e0);
NFS_DIAGNOSTIC_CODE(0x0042d4e0, nfs::stl::Ucopy_42d4e0);
NFS_BIND_CODE(0x0042d500, nfs::stl::Ucopy_42d500);
NFS_DIAGNOSTIC_CODE(0x0042d500, nfs::stl::Ucopy_42d500);
NFS_BIND_CODE(0x0042d520, nfs::stl::Ucopy_42d520);
NFS_DIAGNOSTIC_CODE(0x0042d520, nfs::stl::Ucopy_42d520);
NFS_BIND_CODE(0x0042d540, nfs::stl::Ucopy_42d540);
NFS_DIAGNOSTIC_CODE(0x0042d540, nfs::stl::Ucopy_42d540);
NFS_BIND_CODE(0x0042d560, nfs::stl::Ucopy_42d560);
NFS_DIAGNOSTIC_CODE(0x0042d560, nfs::stl::Ucopy_42d560);
NFS_BIND_CODE(0x0042d580, nfs::stl::Ucopy_42d580);
NFS_DIAGNOSTIC_CODE(0x0042d580, nfs::stl::Ucopy_42d580);
NFS_BIND_CODE(0x0042d670, nfs::stl::Ucopy_42d670);
NFS_DIAGNOSTIC_CODE(0x0042d670, nfs::stl::Ucopy_42d670);
NFS_BIND_CODE(0x0042d820, nfs::stl::Ucopy_42d820);
NFS_DIAGNOSTIC_CODE(0x0042d820, nfs::stl::Ucopy_42d820);
NFS_BIND_CODE(0x00430500, nfs::stl::Ucopy_430500);
NFS_DIAGNOSTIC_CODE(0x00430500, nfs::stl::Ucopy_430500);
NFS_BIND_CODE(0x00430520, nfs::stl::Ucopy_430520);
NFS_DIAGNOSTIC_CODE(0x00430520, nfs::stl::Ucopy_430520);
NFS_BIND_CODE(0x00430540, nfs::stl::Ucopy_430540);
NFS_DIAGNOSTIC_CODE(0x00430540, nfs::stl::Ucopy_430540);
NFS_BIND_CODE(0x00430560, nfs::stl::Ucopy_430560);
NFS_DIAGNOSTIC_CODE(0x00430560, nfs::stl::Ucopy_430560);
NFS_BIND_CODE(0x00430580, nfs::stl::Ucopy_430580);
NFS_DIAGNOSTIC_CODE(0x00430580, nfs::stl::Ucopy_430580);
