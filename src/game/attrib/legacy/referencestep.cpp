#include "game/attrib/collections/reference_walk.h"
#include "game/attrib/collections/ugroup.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
unsigned NFS_THISCALL Word_5c76b0(void* self);
void FormatCode_5c7880(unsigned code, unsigned char split, char* out);
void* NFS_THISCALL SecondEnd_5ce970(void* self);
}  // namespace nfs::attrib



// One body: step a reference on to the next one.
//
// The container it steps through is the one container.cpp describes -- a
// sixteen-byte-per-element record block whose packed word at +0x04 carries
// both the element count (bits 5 and up) and the flag that says whether +0x0C
// is an offset in elements or an absolute pointer.  The layout is not
// re-derived here; it is the same layout, read off the same two fields.

namespace nfs::attrib {

constinit ReferenceWalk::State ReferenceWalk::state_{};

namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

inline const char* Literal(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

// 0x005CF0D0, thiscall, `ret 0x4`: the reference resolved against the
// container, answering an element or the end of the second range.
using ResolveFn = void* NFS_THISCALL(void* container, unsigned reference);

// 0x005CE970, thiscall, bare `ret`, ours as SecondEnd_5ce970 in container.cpp.
using SecondEndFn = void* NFS_THISCALL(void* container);

// 0x005C76B0, thiscall, bare `ret`.  Exactly the KeyOf helper container.cpp
// spells out inline: the element's first word, with the two bytes 0x2020
// forced in when bit 0 of its own word is set.  It is not restored as a body
// of its own, so it is reached at its address.
using KeyFn = unsigned NFS_THISCALL(void* element);

// 0x005C7880, cdecl: write a tag as text.  "{abcd}" from the four bytes, or
// "{ab" plus a four-digit hex tail when the short form is asked for.  Its
// widest answer is eleven bytes and a terminator; the original's frame gives
// it twelve, which is where the size below comes from and not from rounding.
using TagTextFn = void(unsigned value, unsigned char shortform, char* out);

constexpr unsigned kTagText = 0x0c;

// The three messages, at their addresses in the image rather than as copies:
// 0x008A34E8 "Null Reference", 0x008A3510 "Container Reference",
// 0x008A34F8 "Invalid TagReference".
constexpr auto kNullReference = NFS_DATA_LOCATION(rdata_008A34E8);
constexpr auto kContainerReference = NFS_DATA_LOCATION(rdata_008A3510);
constexpr auto kInvalidTagReference = NFS_DATA_LOCATION(rdata_008A34F8);

// The tag a reference to another container carries, as four bytes little
// endian: "  rs".
constexpr unsigned kContainerTag = 0x73722020u;

}  // namespace

// --------------------------------------------------------------- 0x005D0DF0
//
// thiscall, one stack argument, `ret 0x4`, and it answers with `this` -- the
// original's `mov eax,ebx` stands on every one of its four exits, which is
// MSVC's way with an operator that returns a reference to itself.  Declaring
// it void would leave in eax whatever our own code last put there, and that is
// the class of defect `make retval` exists for.
//
// `this` is not the container.  It is a one-word cursor holding a reference,
// and the container comes in on the stack.
//
// Two halves, and the first one is optional.  When the diagnostic hook at
// 0x0091DD8C is installed AND the step at 0x0091DD94 is zero, the reference is
// checked before it is followed and the hook is told what is wrong with it:
//
//   zero            -- "Null Reference", not fatal
//   -1              -- "Container Reference", fatal
//   past the end    -- "Invalid TagReference", fatal
//   tag "  rs"      -- the element's own text, fatal.  The pointer is the
//                      element's +0x0C, taken as an absolute address unless
//                      bit 1 of its word says it is relative to the element.
//   anything else   -- the tag written out by 0x005C7880, fatal
//
// An answer of non-zero from the hook means "handled", and the body returns
// without stepping at all.  Only a zero falls through into the step.  The hook
// is read out of the global a second time for the last of the five -- the
// original calls `ebp` for four of them and `DWORD PTR ds:0x91DD8C` for the
// fifth -- which matters the moment the hook installs a different hook.
//
// The step itself is three cases:
//
//   The step global non-zero.  Then the next reference is simply this one plus
//   that value, and the container is not consulted at all.  This is the case
//   that shares its tail with the last one below -- the original's
//   `jne 0x5D0EF9` lands on the `add ecx,eax` that the other path reaches with
//   a different meaning in ecx -- and reading that jump as an accident of
//   code layout is how the body gets written wrong.
//
//   The reference -1.  Then the next one is the container itself.
//
//   Anything else.  Resolve it, and compare against one past the last element
//   of the second range.  Equal, and the cursor goes to zero -- that is the
//   end of the walk.  Otherwise the next reference is the element's +0x0C,
//   absolute or relative to the element by bit 1 of its word.
//
// The end is computed inline here rather than through 0x005CE970, because the
// original computes it inline: the call is on the diagnostic path only.  The
// two are the same expression, and container.cpp writes it as SecondEnd.
//
// A reference of zero returns without touching anything, on both halves.  The
// cursor field is only ever read and written as a word, including where the
// container's own address goes into it -- one type at one address, which is
// what keeps `make types` quiet about a field that holds both.
void* NFS_THISCALL AdvanceReference_5d0df0(void* self, void* container) {
    auto* const hook = ReferenceWalk::CurrentReporter();
    if (hook != nullptr && ReferenceWalk::Step() == 0) {
        unsigned char handled = 0;
        const unsigned reference = At<unsigned>(self, 0x00);

        if (reference == 0) {
            handled = hook(Literal(NFS_LOCATION_ADDRESS(kNullReference)), 0);
        } else if (reference == 0xffffffffu) {
            handled = hook(Literal(NFS_LOCATION_ADDRESS(kContainerReference)), 1);
        } else {
            void* const element =
                reinterpret_cast<::nfs::attrib::UGroup*>(container)->LocateSecond(reference);

            if (element == ::nfs::Named<SecondEndFn>(&::nfs::attrib::SecondEnd_5ce970)(container)) {
                handled = hook(Literal(NFS_LOCATION_ADDRESS(kInvalidTagReference)), 1);
            } else if (::nfs::Named<KeyFn>(&::nfs::attrib::Word_5c76b0)(element) ==
                       kContainerTag) {
                unsigned text = At<unsigned>(element, 0x0c);
                if ((At<unsigned>(element, 0x04) & 2u) != 0) {
                    text += reinterpret_cast<unsigned>(element);
                }
                handled = hook(Literal(text), 1);
            } else {
                char written[kTagText];
                ::nfs::Named<TagTextFn>(&::nfs::attrib::FormatCode_5c7880)(
                    At<unsigned>(element, 0x00),
                    static_cast<unsigned char>(At<unsigned>(element, 0x04) & 1u),
                    written);
                handled = ReferenceWalk::CurrentReporter()(written, 1);
            }
        }

        if (handled != 0) {
            return self;
        }
    }

    const unsigned step = ReferenceWalk::Step();
    const unsigned reference = At<unsigned>(self, 0x00);
    if (reference == 0) {
        return self;
    }

    if (step != 0) {
        At<unsigned>(self, 0x00) = step + reference;
        return self;
    }

    if (reference == 0xffffffffu) {
        At<unsigned>(self, 0x00) = reinterpret_cast<unsigned>(container);
        return self;
    }

    void* const element =
        reinterpret_cast<::nfs::attrib::UGroup*>(container)->LocateSecond(reference);

    const unsigned flags = At<unsigned>(container, 0x04);
    unsigned base = At<unsigned>(container, 0x0c);
    if ((flags & 2u) != 0) {
        base = reinterpret_cast<unsigned>(container) + base * 16u;
    }
    const unsigned end =
        base + ((flags >> 5) + At<unsigned>(container, 0x08)) * 16u;

    if (reinterpret_cast<unsigned>(element) == end) {
        At<unsigned>(self, 0x00) = 0;
        return self;
    }

    unsigned next = At<unsigned>(element, 0x0c);
    if ((At<unsigned>(element, 0x04) & 2u) != 0) {
        next += reinterpret_cast<unsigned>(element);
    }
    At<unsigned>(self, 0x00) = next;
    return self;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x005d0df0, nfs::attrib::AdvanceReference_5d0df0);
NFS_DIAGNOSTIC_CODE(0x005d0df0, nfs::attrib::AdvanceReference_5d0df0);
