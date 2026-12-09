#include "game/frontend/career/rival_reward_catalog.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/language/package_text.h"
#include "game/frontend/language/language_services.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
char* CopyString_56bc30(char* destination, unsigned count, unsigned key);
void SetField24_515b90(void* object, unsigned value);
}  // namespace nfs::frontend
namespace nfs::str {
unsigned HashFormatted(const char* format, ...);
}  // namespace nfs::str



// 0x007A77F0, 784 bytes, thiscall, bare `ret` -- `this` arrives in ecx
// (0x007A77F8, `mov ebp,ecx`) and nothing is pushed by either caller
// (0x007B3CD0 and 0x007B9A80). No stack arguments, so the plain `ret` at
// 0x007A7AE2 is all the proof there is and it is enough: the frame is
// `sub esp,0x104` plus four saved registers, and the epilogue unwinds exactly
// that. Nothing is answered; eax at the return is whatever 0x005252D0 left.
//
// The screen keeps a small array of prompt slots at self+0x74, three words
// each -- an identifier at +0x00, one value at +0x04 and a flag byte at +0x08
// -- and self+0x2C holds how many of them are in use. The body publishes that
// array onto the screen: an icon per slot, then the caption and body text of
// whichever slot the focus names, then two counted lines.
//
// The dictionary is a fixed table at 0x00905EE0..0x0090612C, twenty-one
// entries of 0x1C bytes keyed by the identifier at +0x00. Each entry carries
// two of everything, one for a slot whose flag byte is set and one for a slot
// whose flag byte is clear: icons at +0x04 and +0x08, captions at +0x0C and
// +0x10, body text at +0x14 and +0x18. Identifiers run 1..0x15 and the table
// is not sorted -- 0x0D sits after 0x10 -- so the lookup is the linear scan
// the original writes, four times over, inline.
//
// The scan has no answer for an identifier that is not in the table: MSVC
// leaves the index at zero (`xor ecx,ecx` at 0x007A783F, 0x007A7865,
// 0x007A7932, 0x007A795F, 0x007A79C6, 0x007A79F7) and reads the field off a
// null pointer. That is transcribed rather than corrected -- the table is the
// only thing that says which identifiers exist -- but the pointer is carried
// through `nfs::Opaque` so that GCC cannot see the null, decide the path is
// unreachable and take the loop's exit test away with it.
//
// The focus decides which slot is described. 0x00515EF0 answers with a record
// or a null; its +0x10 plus 0x325F5995 is a small number, and the switch at
// 0x007A78C6 maps 0..5 to themselves and everything else, the null included,
// to slot 0. The table at 0x007A7B00 is six words, five of them arms that do
// nothing but load their own index.
//
// Two counted lines close the body, and both count the same thing: slots with
// a non-zero identifier and a set flag byte. The original walks the array
// twice, at 0x007A7A17 and 0x007A7A8D, and publishes `2 - count` each time.
// The walks are written out here as two calls to one helper; the calls to
// 0x005252D0 and 0x0056BC30 between them keep GCC from folding the second
// into the first.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x00573140: format into 256 bytes of its own stack and hash the result.
// cdecl, variadic, bare `ret`. Replaced by nfs::str::HashFormatted, hence
// CodeAt.
using HashFormattedFn = unsigned(const char* format, ...);

// 0x005251A0: find the screen by name in the registry at 0x0091CADC, then the
// node whose key matches, and answer it only when its +0x18 is 1. cdecl, two
// stack words (0x005251A0 and 0x005251B8), bare `ret`. Replaced by
// nfs::frontend::SelectNodeOfKind1_5251a0, hence CodeAt.

// 0x00515B90: store a word at node+0x24 and raise 0x02400000 at node+0x1C when
// it changed. cdecl, two stack words, bare `ret`. Replaced by
// nfs::frontend::SetField24_515b90, hence CodeAt.
using SetFieldFn = void(void* node, unsigned value);

// 0x00515EF0: the focus record of a screen, or null. cdecl, one stack word,
// bare `ret`. Replaced by nfs::frontend::Get8c_515ef0, hence CodeAt.
using FocusFn = void*(const char* screen);

// 0x0056BC10: the string behind a hash, or the fallback string. cdecl, one
// stack word, bare `ret`. Replaced by nfs::frontend::FindOrFallback, hence
// CodeAt.

// 0x0056BC30: copy the string behind a hash into a bounded destination.
// cdecl, three stack words, bare `ret`. Replaced by
// nfs::frontend::CopyString_56bc30, hence CodeAt.
using CopyStringFn = char*(char* destination, unsigned count, unsigned key);

// 0x00525220: publish one word onto a named screen. cdecl, three stack words
// (0x0052522A takes the name at [esp+0x20] and 0x00525302 the key at
// [esp+0x24], both past the SEH frame), bare `ret`. Not ours.
using PublishWordFn = void(const char* screen, unsigned key, unsigned value);

// 0x005252D0: the same, with the third word taken as a format string and the
// rest as its arguments -- 0x00525334 hands [esp+0x28] and `lea [esp+0x2C]` to
// bVSPrintf. cdecl, variadic, bare `ret`. Not ours.
using PublishTextFn = int (const char* screen, unsigned key,
                           const char* format, ...);

constexpr unsigned kSlots = 0x74u;
constexpr unsigned kSlotSize = 0xcu;
constexpr unsigned kSlotCount = 0x2cu;
constexpr unsigned kScreenName = 0x10u;

constexpr auto kSession = NFS_DATA_LOCATION(bss_0091CF90);

// 0x007A782D and its three copies: the index of the entry whose +0x00 matches,
// turned back into a pointer; a null when nothing matches.
const RivalRewardRecord* FindEntry(unsigned identifier) {
    return ::nfs::Opaque(RivalRewardCatalog::Find(identifier));
}

// 0x007A7A17 and 0x007A7A8D: slots that are both filled and set.
int CountLiveSlots(void* self) {
    const int total = At<int>(self, kSlotCount);
    int live = 0;
    if (total > 0) {
        void* cursor = static_cast<unsigned char*>(self) + kSlots;
        for (int left = total; left != 0; --left) {
            if (At<unsigned>(cursor, 0x0) != 0u) {
                live += (At<unsigned char>(cursor, 0x8) != 0u) ? 1 : 0;
            }
            cursor = static_cast<unsigned char*>(cursor) + kSlotSize;
        }
    }
    return live;
}

const char* ScreenName(void* self) {
    return At<const char*>(self, kScreenName);
}

void PublishWord(void* self, unsigned key, unsigned value) {
    ::nfs::CodeAt<PublishWordFn>(0x00525220u)(ScreenName(self), key, value);
}

}  // namespace

void NFS_THISCALL PublishPromptBar_7a77f0(void* self) {
    // 0x007A7801: one widget per slot, named "BUTTON_%d" with a one-based
    // index. The count is re-read every turn, as the original re-reads
    // [ebp+0x2C] at 0x007A7890.
    for (int index = 0; index < At<int>(self, kSlotCount); ++index) {
        void* const slot = static_cast<unsigned char*>(self) + kSlots +
                           static_cast<unsigned>(index) * kSlotSize;
        const auto* const entry = FindEntry(At<unsigned>(slot, 0x0));
        const unsigned icon = (At<unsigned char>(slot, 0x8) != 0u)
                                  ? entry->selectedIcon
                                  : entry->rivalAndUnselectedIcon;

        const unsigned name = ::nfs::Named<HashFormattedFn>(&::nfs::str::HashFormatted)(
            reinterpret_cast<const char*>(NFS_AT(rdata_0089D408)), index + 1);
        void* const node = FEPackage::FindCurrentObjectByHash(ScreenName(self), name, FEObjectKind::Image);
        ::nfs::Named<SetFieldFn>(&::nfs::frontend::SetField24_515b90)(node, icon);
    }

    // 0x007A78A9: which slot the focus describes. Anything the switch does not
    // name -- a null focus included -- is slot zero.
    unsigned chosen = 0u;
    void* const focus =
        ::nfs::CodeAt<FocusFn>(0x00515ef0u)(ScreenName(self));
    if (focus != nullptr) {
        const unsigned selector = At<unsigned>(focus, 0x10) + 0x325f5995u;
        if (selector <= 5u) {
            chosen = selector;
        }
    }

    void* const slot =
        static_cast<unsigned char*>(self) + kSlots + chosen * kSlotSize;
    const unsigned identifier = At<unsigned>(slot, 0x0);
    const unsigned value = At<unsigned>(slot, 0x4);

    if (At<unsigned char>(slot, 0x8) != 0u && identifier != 0u) {
        // 0x007A791C: the set pair, captions at +0x0C and body at +0x14.
        PublishWord(self, 0x4960f369u, FindEntry(identifier)->selectedCaption);

        const unsigned text = FindEntry(identifier)->selectedBody;
        if (identifier == 0x13u) {
            // 0x007A7969: the one identifier whose body text is a format and
            // takes the slot's own value.
            ::nfs::frontend::FormatPackageText(
                ScreenName(self), 0xeb0a8abdu,
                ::nfs::frontend::language::LookupText(text), value);
        } else {
            PublishWord(self, 0xeb0a8abdu, text);
        }
    } else {
        // 0x007A79AC: the clear pair, captions at +0x10 and body at +0x18.
        // The identifier is used as it stands, zero and all -- the scan then
        // finds nothing, exactly as it does in the original.
        PublishWord(self, 0x4960f369u,
                    FindEntry(identifier)->unselectedCaption);
        PublishWord(self, 0xeb0a8abdu,
                    FindEntry(identifier)->unselectedBody);
    }

    // 0x007A7A0E: how many prompts are still free, of two.
    const int first = CountLiveSlots(self);
    ::nfs::frontend::FormatPackageText(
        ScreenName(self), 0x38deac6bu,
        ::nfs::frontend::language::LookupText(0x5bb3a130u), 2 - first);

    // 0x007A7A5C: the rival's number is a byte on the session record, counted
    // from one.
    void* const record = At<void*>(Global<void*>(NFS_LOCATION_ADDRESS(kSession)), 0x10);
    const unsigned rival =
        static_cast<unsigned>(At<unsigned char>(record, 0xb0)) + 1u;

    char format[0x100];
    ::nfs::Named<CopyStringFn>(&::nfs::frontend::CopyString_56bc30)(format, 0x100u, 0xae5bc899u);

    // 0x007A7A8D: the same count again, and the rival's alias as its argument.
    const int second = CountLiveSlots(self);
    ::nfs::frontend::FormatPackageText(
        ScreenName(self), 0xd6c0e097u, format, 2 - second,
        ::nfs::frontend::language::LookupText(
            ::nfs::Named<HashFormattedFn>(&::nfs::str::HashFormatted)(
                reinterpret_cast<const char*>(NFS_AT(rdata_0089D748)), rival)));
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007a77f0, nfs::frontend::PublishPromptBar_7a77f0);
NFS_DIAGNOSTIC_CODE(0x007a77f0, nfs::frontend::PublishPromptBar_7a77f0);
