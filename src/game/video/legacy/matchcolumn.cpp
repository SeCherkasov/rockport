#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

// Finding the first of a set of column names in the text of a subtitle
// table; video/edsubtitletable.cpp calls it from 0x007F8974 with the
// remaining length in eax.

namespace nfs::video {
namespace {

// 0x007F85AC skips leading white space: the cursor's address pushed,
// the remaining length's address in edi (`cmp [edi],esi` at 0x007F85B8),
// bare `ret`; ecx is written before it is read. Its answer is not read.
NFS_PASS_EDI_CDECL_R(1, void, SkipSpace_7f8751,
                     ([[maybe_unused]] const char** cursor,
                      [[maybe_unused]] unsigned* remaining),
                     0x007f85acu)

// 0x007F8751, 169 bytes. A null text fails at once. Otherwise white space
// is skipped on a local copy of the cursor, and for every position below
// the remaining length (re-read each step) each name in turn is compared
// byte by byte, a name of `lengths[i]` bytes matching when all of them
// agree before the remaining length runs out (a name of length 0 matches
// anywhere). The first match leaves *cursor just past the name, takes the
// position plus the name's length off *remaining and stores the name's
// index to *matched. With no match -- or nothing left after the skip --
// *cursor and *remaining become 0 and *matched -1 (`or [eax],-1`). cdecl,
// five words, bare `ret`, the remaining length's address taken in eax
// (`mov edi,eax` at 0x007F875C); the one caller reads no answer.
void MatchColumnBody_7f8751(unsigned* remaining, const char** cursor,
                            const char* const* names,
                            const unsigned* lengths, unsigned count,
                            int* matched) {
    const char* text = *cursor;
    if (text != nullptr) {
        SkipSpace_7f8751(&text, remaining);
        for (unsigned position = 0; position < *remaining; ++position) {
            for (unsigned name = 0; name < count; ++name) {
                const unsigned length = lengths[name];
                unsigned at = 0;
                if (length != 0) {
                    while (position + at < *remaining &&
                           names[name][at] == text[position + at]) {
                        ++at;
                        if (at >= length) {
                            break;
                        }
                    }
                }
                if (at == length) {
                    *cursor = text + position + at;
                    *remaining -= position + at;
                    *matched = static_cast<int>(name);
                    return;
                }
            }
        }
    }
    *cursor = nullptr;
    *remaining = 0;
    *matched = -1;
}

}  // namespace

NFS_TAKE_EAX_CDECL_R(5, void, MatchColumn_7f8751,
                     ([[maybe_unused]] const char** cursor,
                      [[maybe_unused]] const char* const* names,
                      [[maybe_unused]] const unsigned* lengths,
                      [[maybe_unused]] unsigned count,
                      [[maybe_unused]] int* matched),
                     MatchColumnBody_7f8751)

}  // namespace nfs::video

NFS_BIND_CODE(0x007f8751, nfs::video::MatchColumn_7f8751);
NFS_DIAGNOSTIC_CODE(0x007f8751, nfs::video::MatchColumn_7f8751);
