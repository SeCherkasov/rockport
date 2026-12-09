#include "game/containers/pair_range.h"
#include "game/containers/pair_sequence.h"
#include "game/containers/word_range.h"
#include "game/message/observers/subscription_storage.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/stl/algorithms/fillrecords.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep04 {
}  // namespace nfs::sweep04



// push_back for the instantiations whose element is wider than a word.
//
// stl/vectorinsert.cpp holds the same function for the four-byte element the
// game uses most; these twelve are the same code with a different stride, and
// MSVC wrote the stride out as a signed division by a constant -- a magic
// multiply for anything that is not a power of two. Sizes are 4, 8, 0x18,
// 0x20, 0x24, 0x28, 0x2C and 0x30 bytes.
//
// The vector is the same four words as everywhere else: an empty allocator and
// three pointers. size() and capacity() are the two subtractions, each guarded
// on _First being non-null, and push_back takes the fast path only when the
// vector already has room: the element is constructed one past _Last and _Last
// steps on by the stride. The null guard is the original's own and is kept,
// although both spans answer zero for a null vector and zero is not below
// zero.
//
// The two families differ only in what the slow path calls. Seven of them fall
// back on _Insert_n, which returns nothing; five fall back on insert(), which
// returns an iterator through a hidden pointer and throws it away -- the
// original points that hidden pointer at its own argument slot, and a local
// does here.
//
// Every fill is already ours. Six of the twelve are reached through their
// addresses rather than by name: those two bodies stand at several addresses
// each -- MSVC instantiated the fill once per translation unit and we folded
// the copies into one -- so the name cannot say which copy this instantiation
// called, and a plugin's patch on that copy would be stepped over. The outer
// form takes all five arguments the original pushes -- the vector and the
// value a second time in place of the dispatch tag, neither of which the
// callee reads.
// Nine of the twelve inserts are still the game's and are reached by
// address; the three over the twelve-byte element are ours since
// stl/insertonewide12.cpp and go by name.

namespace nfs::stl {
void* FillShared_5d54a0(void* out, unsigned count, void* holder);
}  // namespace nfs::stl


namespace nfs::shape36 {
// stl/insertonewide12.cpp. 0x004397D0, 0x00439950 and 0x006E3DA0 are
// ours now, so the three twelve-byte inserts go by name: OriginalAt
// on an address we have replaced comes straight back here. The
// convention is spelled here as well as at the definition -- `make
// decls` reads both heads, and one without the macro links silently
// and calls cdecl. The template argument is the _Insert_n each copy
// falls back on; two of those three are still the game's, and the
// third, 0x006E3400, is ours since stl/vectorinsert12.cpp -- which is
// why the shape reaches it with CodeAt rather than OriginalAt.
template <unsigned InsertN>
void** NFS_THISCALL InsertOneWide12(void* self, void** result,
                                    unsigned char* where,
                                    const void* value);
}  // namespace nfs::shape36

namespace nfs::stl {

struct Pair;

namespace {

// The container, with the three pointers spelled as bytes so that the stride
// is arithmetic rather than a type.
struct WideVector {
    void*          allocator;  // +0x00  std::allocator, empty, never read
    unsigned char* first;      // +0x04  _First
    unsigned char* last;       // +0x08  _Last
    unsigned char* end;        // +0x0c  _End
};

// size() and capacity(). The division is signed, as the original's is.
template <unsigned Width>
unsigned WideSpan(const unsigned char* base, const unsigned char* end) {
    return base != nullptr
               ? static_cast<unsigned>((end - base) / static_cast<int>(Width))
               : 0;
}

// _Insert_n(where, count, value) and insert(where, value); the latter answers
// an iterator through the pointer the caller supplies.
using InsertNFn = void NFS_THISCALL(WideVector* self, unsigned char* where,
                                    unsigned count, const void* value);
using Insert1Fn = void** NFS_THISCALL(WideVector* self, void** result,
                                      unsigned char* where, const void* value);

// The outer uninitialized_fill_n, for the one target that is not ours.
using FillOuterFn = void*(void* dest, unsigned count, const void* value,
                          void* self, const void* tag);

}  // namespace

// The seven whose slow path is _Insert_n.
template <class T>
void NFS_THISCALL PushBackWide(WideVector* self, const void* value) {
    if (self->first != nullptr &&
        WideSpan<T::kWidth>(self->first, self->last) <
            WideSpan<T::kWidth>(self->first, self->end)) {
        unsigned char* const last = self->last;
        T::Fill(last, 1, value, self);
        self->last = last + T::kWidth;
        return;
    }
    T::Insert(self, self->last, 1, value);
}

// The five whose slow path is insert(), whose answer is dropped.
template <class T>
void NFS_THISCALL PushBackWideIter(WideVector* self, const void* value) {
    if (self->first != nullptr &&
        WideSpan<T::kWidth>(self->first, self->last) <
            WideSpan<T::kWidth>(self->first, self->end)) {
        unsigned char* const last = self->last;
        T::Fill(last, 1, value, self);
        self->last = last + T::kWidth;
        return;
    }
    void* result = nullptr;
    T::Insert1(self, &result, self->last, value);
}


// One traits struct per instantiation, at namespace scope so that the names
// the replacements are written with have external linkage. The stride is a
// member of the traits rather than a second template argument: a comma inside
// the angle brackets would split NFS_BIND_CODE in two and leave the replacement
// outside every check.

// 0x0043C380
struct Wide_43c380 {
    static constexpr unsigned kWidth = 0x20u;
    static void Fill(void* dest, unsigned count, const void* value,
                     void* self) {
        static_cast<void>(self);
        ::nfs::stl::FillRecords_425a80(dest, count, value);
    }
    static void NFS_THISCALL Insert(WideVector* self, unsigned char* where,
                                    unsigned count, const void* value) {
        ::nfs::CodeAt<InsertNFn>(0x00436210u)(self, where, count, value);
    }
};

// PairRange owns the repeated two-word fill operation.

// 0x0043C470
struct Wide_43c470 {
    static constexpr unsigned kWidth = 0x8u;
    static void Fill(void* dest, unsigned count, const void* value,
                     void* self) {
        static_cast<void>(self);
        ::nfs::containers::PairRange::FillCount(static_cast<Pair*>(dest), count,
                                          static_cast<const Pair*>(value));
    }
    static void NFS_THISCALL Insert(WideVector* self, unsigned char* where,
                                    unsigned count, const void* value) {
        ::nfs::containers::PairSequence::InsertPooled(
            reinterpret_cast<::nfs::containers::PairSequenceState*>(self),
            where, count, value);
    }
};

// 0x005D77C0
struct Wide_5d77c0 {
    static constexpr unsigned kWidth = 0x8u;
    static void Fill(void* dest, unsigned count, const void* value,
                     void* self) {
        static_cast<void>(self);
        ::nfs::containers::PairRange::FillCount(static_cast<Pair*>(dest), count,
                                          static_cast<const Pair*>(value));
    }
    static void NFS_THISCALL Insert(WideVector* self, unsigned char* where,
                                    unsigned count, const void* value) {
        ::nfs::containers::PairSequence::Insert(
            reinterpret_cast<::nfs::containers::PairSequenceState*>(self),
            where, count, value);
    }
};

// 0x005D7830
struct Wide_5d7830 {
    static constexpr unsigned kWidth = 0x8u;
    static void Fill(void* dest, unsigned count, const void* value,
                     void* self) {
        static_cast<void>(self);
        ::nfs::containers::PairRange::FillCount(static_cast<Pair*>(dest), count,
                                          static_cast<const Pair*>(value));
    }
    static void NFS_THISCALL Insert(WideVector* self, unsigned char* where,
                                    unsigned count, const void* value) {
        ::nfs::containers::PairSequence::Insert(
            reinterpret_cast<::nfs::containers::PairSequenceState*>(self),
            where, count, value);
    }
};

// 0x005D78B0
struct Wide_5d78b0 {
    static constexpr unsigned kWidth = 0x4u;
    static void Fill(void* dest, unsigned count, const void* value,
                     void* self) {
        static_cast<void>(self);
        ::nfs::stl::FillShared_5d54a0(dest, count, const_cast<void*>(value));
    }
    static void NFS_THISCALL Insert(WideVector* self, unsigned char* where,
                                    unsigned count, const void* value) {
        ::nfs::CodeAt<InsertNFn>(0x005d6e40u)(self, where, count, value);
    }
};

// 0x005F3B90
struct Wide_5f3b90 {
    static constexpr unsigned kWidth = 0x4u;
    static void Fill(void* dest, unsigned count, const void* value,
                     void* self) {
        static_cast<void>(self);
        ::nfs::containers::FillWords(static_cast<unsigned*>(dest), count,
                                 static_cast<const unsigned*>(value));
    }
    static void NFS_THISCALL Insert(WideVector* self, unsigned char* where,
                                    unsigned count, const void* value) {
        CodeAt<InsertNFn>(0x005f1450)(self, where, count, value);
    }
};

// 0x00664DC0
struct Wide_664dc0 {
    static constexpr unsigned kWidth = 0x24u;
    static void Fill(void* dest, unsigned count, const void* value,
                     void* self) {
        static_cast<void>(self);
        ::nfs::message::ConstructSubscriptions(
            static_cast<::nfs::message::Subscription*>(dest), count,
            static_cast<const ::nfs::message::Subscription*>(value));
    }
    static void NFS_THISCALL Insert1(WideVector* self, void** result,
                                     unsigned char* where, const void* value) {
        *result = reinterpret_cast<::nfs::message::ObserverList*>(self)->InsertOne(
            reinterpret_cast<::nfs::message::Subscription*>(where),
            *static_cast<const ::nfs::message::Subscription*>(value));
    }
};

// 0x006E43F0, ours
struct Wide_6e43f0 {
    static constexpr unsigned kWidth = 0x18u;
    static void Fill(void* dest, unsigned count, const void* value,
                     void* self) {
        static_cast<void>(self);
        ::nfs::stl::FillSixWordRecords(dest, count, value);
    }
    static void NFS_THISCALL Insert1(WideVector* self, void** result,
                                     unsigned char* where, const void* value) {
        ::nfs::CodeAt<Insert1Fn>(0x006e3e70u)(self, result, where, value);
    }
};

// 0x007137C0
struct Wide_7137c0 {
    static constexpr unsigned kWidth = 0x2cu;
    static void Fill(void* dest, unsigned count, const void* value,
                     void* self) {
        static_cast<void>(self);
        ::nfs::stl::FillElevenWordRecords(dest, count, value);
    }
    static void NFS_THISCALL Insert1(WideVector* self, void** result,
                                     unsigned char* where, const void* value) {
        ::nfs::CodeAt<Insert1Fn>(0x00712a60u)(self, result, where, value);
    }
};

// 0x007820C0
struct Wide_7820c0 {
    static constexpr unsigned kWidth = 0x28u;
    static void Fill(void* dest, unsigned count, const void* value,
                     void* self) {
        static_cast<void>(self);
        ::nfs::stl::FillTenWordRecords(dest, count, value);
    }
    static void NFS_THISCALL Insert1(WideVector* self, void** result,
                                     unsigned char* where, const void* value) {
        ::nfs::CodeAt<Insert1Fn>(0x00780960u)(self, result, where, value);
    }
};

// 0x007821C0
struct Wide_7821c0 {
    static constexpr unsigned kWidth = 0x30u;
    static void Fill(void* dest, unsigned count, const void* value,
                     void* self) {
        static_cast<void>(self);
        ::nfs::stl::FillTwelveWordRecords(dest, count, value);
    }
    static void NFS_THISCALL Insert1(WideVector* self, void** result,
                                     unsigned char* where, const void* value) {
        ::nfs::CodeAt<Insert1Fn>(0x00780d50u)(self, result, where, value);
    }
};

// The one instantiation code of ours reaches by name rather than by address:
// expr/mathbuiltins.cpp pushes onto this very vector, and 0x005D7830 carries
// our own jump now -- through the address the call would come straight back.
// The parameters are spelled `void*` on purpose: WideVector lives in the
// unnamed namespace above, and a name mangled with it could not be repeated in
// another translation unit.
void NFS_THISCALL PushBackEntry_5d7830(void* self, const void* value) {
    PushBackWide<Wide_5d7830>(static_cast<WideVector*>(self), value);
}

// 0x0043C630, 0x0043C820 and 0x006E4370: the twelve-byte element, whose stride
// MSVC wrote as a multiply by 0x2AAAAAAB and a shift -- a signed division by
// twelve. All three fall back on insert(), and all three reach the same fill:
// 0x0041DD00, 0x0041DDA0 and 0x006DD990 are one function three times over and
// ours since stl/fill.cpp -- which is why each goes through its own
// address, the name standing for all three at once -- and the two trailing
// arguments nobody reads are not written out. All three inserts are ours as
// well since stl/insertonewide12.cpp, and go by name for the same reason; what
// each of them falls back on -- 0x00436F10, 0x00437A70 and 0x006E3400 --
// stays the game's and is the template argument here.

// Through the address rather than by name, for the reason just above.

// 0x0043C630
struct Wide_43c630 {
    static constexpr unsigned kWidth = 0xcu;
    static void Fill(void* dest, unsigned count, const void* value,
                     void* self) {
        static_cast<void>(self);
        ::nfs::stl::FillThreeWordRecords(dest, count, value);
    }
    static void NFS_THISCALL Insert1(WideVector* self, void** result,
                                     unsigned char* where, const void* value) {
        ::nfs::shape36::InsertOneWide12<0x00436f10u>(
            self, result, where, value);
    }
};

// 0x0043C820
struct Wide_43c820 {
    static constexpr unsigned kWidth = 0xcu;
    static void Fill(void* dest, unsigned count, const void* value,
                     void* self) {
        static_cast<void>(self);
        ::nfs::stl::FillThreeWordRecords(dest, count, value);
    }
    static void NFS_THISCALL Insert1(WideVector* self, void** result,
                                     unsigned char* where, const void* value) {
        ::nfs::shape36::InsertOneWide12<0x00437a70u>(
            self, result, where, value);
    }
};

// 0x006E4370
struct Wide_6e4370 {
    static constexpr unsigned kWidth = 0xcu;
    static void Fill(void* dest, unsigned count, const void* value,
                     void* self) {
        static_cast<void>(self);
        ::nfs::stl::FillThreeWordRecords(dest, count, value);
    }
    static void NFS_THISCALL Insert1(WideVector* self, void** result,
                                     unsigned char* where, const void* value) {
        ::nfs::shape36::InsertOneWide12<0x006e3400u>(
            self, result, where, value);
    }
};

}  // namespace nfs::stl

NFS_BIND_CODE(0x0043c380, nfs::stl::PushBackWide<nfs::stl::Wide_43c380>);
NFS_DIAGNOSTIC_CODE(0x0043c380, nfs::stl::PushBackWide<nfs::stl::Wide_43c380>);
NFS_BIND_CODE(0x0043c470, nfs::stl::PushBackWide<nfs::stl::Wide_43c470>);
NFS_DIAGNOSTIC_CODE(0x0043c470, nfs::stl::PushBackWide<nfs::stl::Wide_43c470>);
NFS_BIND_CODE(0x005d77c0, nfs::stl::PushBackWide<nfs::stl::Wide_5d77c0>);
NFS_DIAGNOSTIC_CODE(0x005d77c0, nfs::stl::PushBackWide<nfs::stl::Wide_5d77c0>);
NFS_BIND_CODE(0x005d7830, nfs::stl::PushBackWide<nfs::stl::Wide_5d7830>);
NFS_DIAGNOSTIC_CODE(0x005d7830, nfs::stl::PushBackWide<nfs::stl::Wide_5d7830>);
NFS_BIND_CODE(0x005d78b0, nfs::stl::PushBackWide<nfs::stl::Wide_5d78b0>);
NFS_DIAGNOSTIC_CODE(0x005d78b0, nfs::stl::PushBackWide<nfs::stl::Wide_5d78b0>);
NFS_BIND_CODE(0x005f3b90, nfs::stl::PushBackWide<nfs::stl::Wide_5f3b90>);
NFS_DIAGNOSTIC_CODE(0x005f3b90, nfs::stl::PushBackWide<nfs::stl::Wide_5f3b90>);

NFS_BIND_CODE(0x00664dc0, nfs::stl::PushBackWideIter<nfs::stl::Wide_664dc0>);
NFS_DIAGNOSTIC_CODE(0x00664dc0, nfs::stl::PushBackWideIter<nfs::stl::Wide_664dc0>);
NFS_BIND_CODE(0x006e43f0, nfs::stl::PushBackWideIter<nfs::stl::Wide_6e43f0>);
NFS_DIAGNOSTIC_CODE(0x006e43f0, nfs::stl::PushBackWideIter<nfs::stl::Wide_6e43f0>);
NFS_BIND_CODE(0x007137c0, nfs::stl::PushBackWideIter<nfs::stl::Wide_7137c0>);
NFS_DIAGNOSTIC_CODE(0x007137c0, nfs::stl::PushBackWideIter<nfs::stl::Wide_7137c0>);
NFS_BIND_CODE(0x007820c0, nfs::stl::PushBackWideIter<nfs::stl::Wide_7820c0>);
NFS_DIAGNOSTIC_CODE(0x007820c0, nfs::stl::PushBackWideIter<nfs::stl::Wide_7820c0>);
NFS_BIND_CODE(0x007821c0, nfs::stl::PushBackWideIter<nfs::stl::Wide_7821c0>);
NFS_DIAGNOSTIC_CODE(0x007821c0, nfs::stl::PushBackWideIter<nfs::stl::Wide_7821c0>);
NFS_BIND_CODE(0x0043c630, nfs::stl::PushBackWideIter<nfs::stl::Wide_43c630>);
NFS_DIAGNOSTIC_CODE(0x0043c630, nfs::stl::PushBackWideIter<nfs::stl::Wide_43c630>);
NFS_BIND_CODE(0x0043c820, nfs::stl::PushBackWideIter<nfs::stl::Wide_43c820>);
NFS_DIAGNOSTIC_CODE(0x0043c820, nfs::stl::PushBackWideIter<nfs::stl::Wide_43c820>);
NFS_BIND_CODE(0x006e4370, nfs::stl::PushBackWideIter<nfs::stl::Wide_6e4370>);
NFS_DIAGNOSTIC_CODE(0x006e4370, nfs::stl::PushBackWideIter<nfs::stl::Wide_6e4370>);

// Bare-jmp thunks onto the instantiations above: same body, new address. The
// linker left them where a call had to reach further than the object file it
// was compiled in could see. Until the far end became ours they were carried
// by address -- five in msvc/relay.cpp, two in msvc/tiny5.cpp.
NFS_BIND_CODE(0x0043dc60, nfs::stl::PushBackWide<nfs::stl::Wide_43c470>);
NFS_DIAGNOSTIC_CODE(0x0043dc60, nfs::stl::PushBackWide<nfs::stl::Wide_43c470>);
NFS_BIND_CODE(0x005f5500, nfs::stl::PushBackWide<nfs::stl::Wide_5f3b90>);
NFS_DIAGNOSTIC_CODE(0x005f5500, nfs::stl::PushBackWide<nfs::stl::Wide_5f3b90>);
NFS_BIND_CODE(0x00665090, nfs::stl::PushBackWideIter<nfs::stl::Wide_664dc0>);
NFS_DIAGNOSTIC_CODE(0x00665090, nfs::stl::PushBackWideIter<nfs::stl::Wide_664dc0>);
NFS_BIND_CODE(0x00713a50, nfs::stl::PushBackWideIter<nfs::stl::Wide_7137c0>);
NFS_DIAGNOSTIC_CODE(0x00713a50, nfs::stl::PushBackWideIter<nfs::stl::Wide_7137c0>);
NFS_BIND_CODE(0x00783340, nfs::stl::PushBackWideIter<nfs::stl::Wide_7820c0>);
NFS_DIAGNOSTIC_CODE(0x00783340, nfs::stl::PushBackWideIter<nfs::stl::Wide_7820c0>);
NFS_BIND_CODE(0x00783360, nfs::stl::PushBackWideIter<nfs::stl::Wide_7821c0>);
NFS_DIAGNOSTIC_CODE(0x00783360, nfs::stl::PushBackWideIter<nfs::stl::Wide_7821c0>);
