#include "game/runtime/locale/characters.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// Skipping white space in the text of a subtitle table; belongs next to
// video/matchcolumn.cpp, whose 0x007F8751 is the one caller.

namespace nfs::video {
namespace {

// 0x007F85AC, 50 bytes. Moves the cursor (*cursor, the one stack word)
// over leading white space: while fewer than *remaining bytes (re-read
// each step, `cmp esi,[edi]`) have been passed and the classifier at
// 0x007CA8B0 (cdecl, one word, the sign-extended byte; nonzero answer =
// space) says so, the count goes up. Then the cursor moves by the count
// and the count comes off *remaining. The remaining length's address
// arrives in edi (`cmp [edi],esi` at 0x007F85B8 before any write); cdecl,
// bare `ret`; the caller reads no answer.
using Skip7f85acClassifyFn = int(int character);

void SkipBody_7f85ac(unsigned* remaining, const char** cursor) {
    const char* const text = *cursor;
    unsigned passed = 0;
    while (passed < *remaining) {
        const int character = static_cast<signed char>(text[passed]);
        if (::nfs::runtime::LocaleCharacters::IsWhitespace(character) == 0) {
            break;
        }
        ++passed;
    }
    *cursor = text + passed;
    *remaining -= passed;
}

}  // namespace

NFS_TAKE_EDI_CDECL_R(1, void, Skip_7f85ac,
                     ([[maybe_unused]] unsigned* remaining,
                      [[maybe_unused]] const char** cursor),
                     SkipBody_7f85ac)

}  // namespace nfs::video

NFS_BIND_CODE(0x007f85ac, nfs::video::Skip_7f85ac);
NFS_DIAGNOSTIC_CODE(0x007f85ac, nfs::video::Skip_7f85ac);
