#include "game/frontend/widgets/slider_row_list.h"
#include "game/audio/state/audio_feature_gates.h"
#include "game/frontend/database/frontend_database.h"
#include "game/frontend/legacy/feplayercardb.h"
#include "game/audio/effects/common_sound.h"
#include "game/audio/effects/frontend_sound.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {

namespace detail {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) +
                                       offset);
}

}  // namespace detail

// ------------------------------------------------------- table lookups ----

// 0x0056DBE0. Records of 24 bytes starting at +0x1C. An index of 11 or above
// is replaced by the one the object keeps at +0x18 -- a signed test, so a
// negative index indexes backwards exactly as the original does. ret 4 with
// the index on the stack and the object in ecx: thiscall, one argument.
void* NFS_THISCALL RecordAt_56dbe0(void* self, int index) {
    return static_cast<cFrontendDatabase*>(self)->RaceSettingsAt(index);
}

// 0x0056F120. The same shape, records of 0x38 bytes at +0x8728 and 0x19 the
// last index -- but this one also rejects a record whose first byte is 0xFF,
// which is how a free slot is marked. ret 4, object in ecx.
void* NFS_THISCALL RecordAt_56f120(void* self, unsigned char index) {
    return static_cast<FEPlayerCarDB*>(self)->CareerRowByIndex(index);
}

// 0x00514DA0. Does the object's +0x54 member carry `expected` at +0x30? Both
// pointers are checked, the answer is a byte in al. Plain ret, cdecl.
bool Matches_514da0(const void* object, const void* expected) {
    if (object == nullptr) {
        return false;
    }
    const void* const member = detail::At<const void*>(object, 0x54);
    if (member == nullptr) {
        return false;
    }
    return detail::At<const void*>(member, 0x30) == expected;
}

// ------------------------------------------------------- list walking ----

// 0x00586CA0. How far into the list at +0x10 does `wanted` sit, counting
// from one? Zero means it is not there.
//
// The list is the MSVC one whose links point at a node's second word, so a
// node is its link less four; the head's own link address is the sentinel.
// The null tests around each subtraction are what an inlined helper left
// behind -- the head address is never null -- and they are kept because
// leaving them out would change nothing and prove nothing. ret 4, object in
// ecx.
unsigned NFS_THISCALL IndexOf_586ca0(void* self, const void* wanted) {
    return static_cast<SliderRowList*>(self)->IndexOfDatum(wanted);
}

// 0x00585B50. Find the record whose +0x14 field is `key` in the ring behind
// 0x0091D904, whose sentinel is the address of that word itself. On a miss
// the one-entry alias table at [0x008F48B0, 0x008F48B8) is consulted, and a
// hit there restarts the search under the mapped key. Plain ret, cdecl.
namespace {

struct FontKeyAlias {
    unsigned requested;
    unsigned replacement;
};
static_assert(sizeof(FontKeyAlias) == 8);
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
constinit FontKeyAlias fontKeyAlias{0x9583aa1au, 0x5b9d88b9u};
#endif

const volatile FontKeyAlias& FontAlias() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return fontKeyAlias;
#else
    return *reinterpret_cast<const volatile FontKeyAlias*>(0x008f48b0u);
#endif
}

}  // namespace

void* FindKeyed_585b50(unsigned key) {
    void* const first = detail::Global<void*>(NFS_AT(bss_0091D904));
    const void* const sentinel = reinterpret_cast<void*>(NFS_AT(bss_0091D904));

    for (;;) {
        void* node = first;
        while (node != sentinel) {
            if (detail::At<unsigned>(node, 0x14) == key) {
                return node;
            }
            node = detail::At<void*>(node, 0);
        }

        const auto& alias = FontAlias();
        const unsigned requested = alias.requested;
        const unsigned replacement = alias.replacement;
        if (requested != key) return nullptr;
        key = replacement;
    }
}

// 0x005DCA70. Look for `key` among the records of 0x10 bytes at +0x3C, as
// many as the count in the object's first word; a free slot -- a zero first
// word -- ends the search and takes the key. The answer is whether the
// record's second word has any bit of `mask` set. ret 8, object in ecx.
//
// A search that neither finds nor meets a free slot leaves the cursor one
// past the last record and the key is written there, off the end. That is
// what the original does; the callers keep the table from filling up.
bool NFS_THISCALL TestOrClaim_5dca70(void* self, unsigned key, unsigned mask) {
    const unsigned count = detail::At<unsigned>(self, 0);
    char* record = detail::At<char*>(self, 0x3c);

    if (count != 0) {
        for (unsigned i = 0; i < count; ++i, record += 0x10) {
            const unsigned present = *reinterpret_cast<unsigned*>(record);
            if (present == 0) {
                break;
            }
            if (present == key) {
                return (*reinterpret_cast<unsigned*>(record + 4) & mask) != 0;
            }
        }
    }
    *reinterpret_cast<unsigned*>(record) = key;
    return (*reinterpret_cast<unsigned*>(record + 4) & mask) != 0;
}

// --------------------------------------------------------- small state ----

// 0x0056E300. Push a value onto the two-deep slot at +0x68 and clear +0x48.
// ret 4, object in ecx.
void NFS_THISCALL Push_56e300(void* self, void* value) {
    detail::At<void*>(self, 0x6c) = detail::At<void*>(self, 0x68);
    detail::At<void*>(self, 0x68) = value;
    detail::At<unsigned>(self, 0x48) = 0;
}

// --------------------------------------------------------- constructors ----

// 0x005881C0. Lay out a small object: the vtable at 0x0089C22C, the first
// argument at +0xC, the second at +0x10, then a raised byte at +0x14 and
// three cleared ones after it. The two arguments are read before the vtable
// is written, which is the order the original uses. ret 8, object in ecx.
void NFS_THISCALL Construct_5881c0(void* self, void* first, void* second) {
    detail::At<void*>(self, 0xc) = first;
    detail::At<unsigned>(self, 0) = NFS_AT(rdata_0089B890, 0x99c);
    detail::At<void*>(self, 0x10) = second;
    detail::At<unsigned char>(self, 0x14) = 1;
    detail::At<unsigned char>(self, 0x15) = 0;
    detail::At<unsigned char>(self, 0x16) = 0;
    detail::At<unsigned char>(self, 0x17) = 0;
}

// ------------------------------------------------------------ dispatch ----

// 0x004AE8F0. Route a code to one of two sub-objects and tail-call slot 3 of
// its vtable: below 0x17 to the one at +0x5C with the code as it stands,
// below 0xA0 to the one at +0x58 with 0x17 taken off it. The bare jmp in the
// original proves the callee clears the one stack argument, so it is a
// thiscall of one argument on both sides and the frame passes straight
// through.
//
// The three refusals do not agree on what they leave in eax: with the global
// at 0x008F86F8 clear it is that zero, and otherwise it is the code itself,
// still in the register it was loaded into. Both are reproduced -- a caller
// that reads the answer would see the difference.
void* NFS_THISCALL Dispatch_4ae8f0(void* self, int code) {
    if (detail::Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().masterMask)) == 0u) {
        return nullptr;
    }
    if (code < 0x17) {
        void* const target = detail::At<void*>(self, 0x5c);
        if (target == nullptr) {
            return reinterpret_cast<void*>(code);
        }
        const int result = static_cast<audio::CommonSound*>(target)->Play(code);
        return reinterpret_cast<void*>(static_cast<unsigned>(result));
    }
    if (code < 0xa0) {
        void* const target = detail::At<void*>(self, 0x58);
        if (target == nullptr) {
            return reinterpret_cast<void*>(code);
        }
        const int result = static_cast<audio::FrontEndSound*>(target)->Play(code - 0x17);
        return reinterpret_cast<void*>(static_cast<unsigned>(result));
    }
    return reinterpret_cast<void*>(code);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0056dbe0, nfs::frontend::RecordAt_56dbe0);
NFS_DIAGNOSTIC_CODE(0x0056dbe0, nfs::frontend::RecordAt_56dbe0);
NFS_BIND_CODE(0x0056f120, nfs::frontend::RecordAt_56f120);
NFS_DIAGNOSTIC_CODE(0x0056f120, nfs::frontend::RecordAt_56f120);
NFS_BIND_CODE(0x00514da0, nfs::frontend::Matches_514da0);
NFS_DIAGNOSTIC_CODE(0x00514da0, nfs::frontend::Matches_514da0);
NFS_BIND_CODE(0x00586ca0, nfs::frontend::IndexOf_586ca0);
NFS_DIAGNOSTIC_CODE(0x00586ca0, nfs::frontend::IndexOf_586ca0);
NFS_BIND_CODE(0x00585b50, nfs::frontend::FindKeyed_585b50);
NFS_DIAGNOSTIC_CODE(0x00585b50, nfs::frontend::FindKeyed_585b50);
NFS_BIND_CODE(0x005dca70, nfs::frontend::TestOrClaim_5dca70);
NFS_DIAGNOSTIC_CODE(0x005dca70, nfs::frontend::TestOrClaim_5dca70);
NFS_BIND_CODE(0x0056e300, nfs::frontend::Push_56e300);
NFS_DIAGNOSTIC_CODE(0x0056e300, nfs::frontend::Push_56e300);
NFS_BIND_CODE(0x005881c0, nfs::frontend::Construct_5881c0);
NFS_DIAGNOSTIC_CODE(0x005881c0, nfs::frontend::Construct_5881c0);
NFS_BIND_CODE(0x004ae8f0, nfs::frontend::Dispatch_4ae8f0);
NFS_DIAGNOSTIC_CODE(0x004ae8f0, nfs::frontend::Dispatch_4ae8f0);
