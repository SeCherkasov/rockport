#include "core/hook.h"
#include "core/original.h"

// Which characters a typed name may contain.
//
// The only caller is the keystroke handler at 0x006D24E0 — an edit field: it
// has a jump table over the control codes 0x08..0x1B (backspace, tab, return),
// keeps a caret at 0x00982C1C and a buffer at 0x00982C18, and asks this
// function about everything that is not a control code. So the answer is "may
// this character be typed into a name", and a false here is a keystroke
// dropped on the floor.
//
// The set is fifty-five characters and it is not a range test: it is a linear
// scan over a literal table. Two halves, and the second is the interesting one.
// The first thirty-one are ASCII punctuation. The remaining twenty-four are
// accented Latin letters in CP-1252 — å ä à â ë è é ê ï î ö ô ü ù û ç œ ò ì and
// the capitals Å Ä Ö Ü, plus §. Letters and digits are not in the table at all:
// the caller has already let those through, and this is the list of extras.
//
// The original builds the table on the stack, one `mov BYTE PTR` per character,
// on every call — fifty-five stores to answer one question. MSVC did not hoist
// it, and there is no reason to think EA wrote it as anything but a local
// array. Ours is a file-scope constant, which is the same table without the
// fifty-five stores; nothing observable depends on where it lives.

namespace nfs::text {
namespace {

const unsigned char kAllowed[] = {
    ' ', '.', ',', '_', '@', '-', '`', '=', '[', ']', '\\', ';', '\'', '/',
    '<', '>', '?', ':', '"', '{', '}', '|', '+', '(', ')', '*', '&', '%',
    '#', '!', '~',
    0xe5, 0xe4, 0xe0, 0xe2, 0xeb, 0xe8, 0xe9, 0xea, 0xef, 0xee, 0xf6, 0xf4,
    0xfc, 0xf9, 0xfb, 0xe7, 0x9c, 0xf2, 0xec, 0xc5, 0xc4, 0xd6, 0xdc, 0xa7,
};
static_assert(sizeof(kAllowed) == 0x37, "");

}  // namespace

bool IsAllowedNameChar(char ch) {
    for (unsigned i = 0; i < sizeof(kAllowed); ++i) {
        if (static_cast<char>(kAllowed[i]) == ch) {
            return true;
        }
    }
    return false;
}


// Two more character sets, at 0x0056A080 and 0x0056A130, fifty bytes apart in
// the image and asking the same question of a different list. Both are
// punctuation only — no letters, accented or otherwise — and the second is the
// first with four characters taken out of it: '-', '.', '@' and '_', which are
// exactly the four that are legal in a file name and in an address. So one of
// them is the stricter test and the other is the one that lets a name through.
//
// They are stdcall where the name test above is cdecl, and they build their
// tables on the stack the same way, one store per character on every call.
namespace {

const unsigned char kPunctuation[] = {
    '-', '=', '/', '?', '\\', ';', '\'', ',', '.', '!', '@', '#', '~', '%',
    '`', '&', '*', '(', ')', '_', '+', '[', ']', '|', ':', '"', '<', '>',
};
static_assert(sizeof(kPunctuation) == 0x1c, "");

// The same list without '-', '.', '@' and '_'.
const unsigned char kPunctuationSubset[] = {
    '=', '/', '?', '\\', ';', '\'', ',', '!', '#', '~', '%', '`', '&', '*',
    '(', ')', '+', '[', ']', '|', ':', '"', '<', '>',
};
static_assert(sizeof(kPunctuationSubset) == 0x18, "");

}  // namespace

bool NFS_STDCALL MatchesPunctuation(char ch) {
    for (unsigned i = 0; i < sizeof(kPunctuation); ++i) {
        if (static_cast<char>(kPunctuation[i]) == ch) {
            return true;
        }
    }
    return false;
}

bool NFS_STDCALL MatchesPunctuationSubset(char ch) {
    for (unsigned i = 0; i < sizeof(kPunctuationSubset); ++i) {
        if (static_cast<char>(kPunctuationSubset[i]) == ch) {
            return true;
        }
    }
    return false;
}

}  // namespace nfs::text

NFS_BIND_CODE(0x006c2290, nfs::text::IsAllowedNameChar);
NFS_DIAGNOSTIC_CODE(0x006c2290, nfs::text::IsAllowedNameChar);
NFS_BIND_CODE(0x0056a080, nfs::text::MatchesPunctuation);
NFS_DIAGNOSTIC_CODE(0x0056a080, nfs::text::MatchesPunctuation);
NFS_BIND_CODE(0x0056a130, nfs::text::MatchesPunctuationSubset);
NFS_DIAGNOSTIC_CODE(0x0056a130, nfs::text::MatchesPunctuationSubset);
