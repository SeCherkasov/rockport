#include "game/string/string.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/file/original_data/objects.h"

#include "game/file/bfile_system.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::init {
void ApplyOption_78a900(const char* name, const char* value);
}  // namespace nfs::init
namespace nfs::str {
}  // namespace nfs::str



// One body: 0x0078FA00, the reader of "online.cfg".
//
// It is a whole file in itself because everything it needs is on its own stack:
// the file is read into a 2000-byte buffer, cut into "key=value" lines, and
// each pair handed to 0x0078A900, which is the one place that knows what the
// names mean (it compares against 0x008B6880, 0x008B6870 and the rest and puts
// the numbers into the globals from 0x00926064 on).

//
namespace nfs::file {
namespace {

// 0x00460CA0 -- bStrNCpy, cdecl, three stack words: destination, source, count.

// 0x0078A900 -- cdecl, two stack words: the name and the text behind it.
using ApplyFn = void(const char* name, const char* text);

constexpr auto kDefaultName = NFS_DATA_LOCATION(data_00905D58);  // "online.cfg"
constexpr unsigned kFileBytes = 0x7d0u;         // 2000, the `rep stos` count
constexpr unsigned kFieldBytes = 0x12cu;        // 300, cleared before each use

}  // namespace

// 0x0078FA00. cdecl, one stack word, plain `ret`, no answer.
//
// The name is optional in the sense that both null and the empty string mean
// "online.cfg": the original tests the pointer and then its first byte. A file
// that is not there ends the body without opening anything.
//
// The frame is the aligned kind and holds exactly three buffers -- 2000 bytes
// for the file at the top, and two of 300 below it for the halves of a line.
// The file buffer is cleared whole before the read, which is what terminates
// the text: nothing here ever looks at how many bytes really arrived.
//
// A line is cut twice. The name runs from where the scan stood at the start of
// the turn to the '=' -- the original marks that place in edx once, at the top,
// and does not move the mark while it advances the index, so the two subtracted
// give the length. The text runs from just past the '=' to the first '\r' or
// to the terminator. Both halves are copied out with bStrNCpy into a buffer
// cleared immediately before, and the clear is what supplies the terminator:
// bStrNCpy stops at the count without writing one.
//
// After the pair is applied the scan steps over any run of spaces, newlines and
// carriage returns, and stops on the first of three things: past the end of the
// buffer, the terminator, or the flag that says the scan for '=' ran off the
// end. That flag is why a file whose tail carries no '=' does not loop: the
// scan that failed jumps straight to the whitespace step with the flag set and
// nothing copied.
//
// Two bytes differ from the original and it is worth saying which. The guard is
// `esi > 0x7D0`, so the byte at 0x7D0 is read, and after the failed scan the
// byte at 0x7D1 is read as well; both are past what the clear covered, and in
// the original they are frame padding. Here they are real bytes of the array
// and both are zero, which ends the loop exactly where the guard would have
// ended it a step later.
void ReadOnlineConfig_78fa00(const char* name) {
    if (name == nullptr || name[0] == '\0') {
        name = reinterpret_cast<const char*>(NFS_LOCATION_ADDRESS(kDefaultName));
    }

    if (Exists(name) == 0) {
        return;
    }

    auto* const request = BFileSystem::Open(name, 1, 1);

    char file[kFileBytes + 2];
    ::nfs::ZeroWordsBlock(file, kFileBytes / 4u);
    file[kFileBytes] = '\0';
    file[kFileBytes + 1] = '\0';

    Read(request, file, BFile::Size(request));
    Close(request);

    char key[kFieldBytes];
    char text[kFieldBytes];
    ::nfs::ZeroWordsBlock(key, sizeof key / 4u);
    ::nfs::ZeroWordsBlock(text, sizeof text / 4u);

    bool ranOff = false;
    unsigned index = 0;
    for (;;) {
        const unsigned keyStart = index;
        if (file[index] != '=') {
            for (;;) {
                ++index;
                if (index > kFileBytes) {
                    ranOff = true;
                    break;
                }
                if (file[index] == '=') {
                    break;
                }
            }
        }

        if (!ranOff) {
            ::nfs::ZeroWordsBlock(key, sizeof key / 4u);
            ::nfs::str::CopyN(
                key, &file[keyStart], index - keyStart);

            ++index;
            const unsigned textStart = index;
            while (file[index] != '\r' && file[index] != '\0') {
                ++index;
            }

            ::nfs::ZeroWordsBlock(text, sizeof text / 4u);
            ::nfs::str::CopyN(
                text, &file[textStart], index - textStart);

            ++index;
            ::nfs::Named<ApplyFn>(&::nfs::init::ApplyOption_78a900)(key, text);
        }

        while (file[index] == ' ' || file[index] == '\n' ||
               file[index] == '\r') {
            ++index;
        }
        if (index > kFileBytes) {
            return;
        }
        if (file[index] == '\0') {
            return;
        }
        if (ranOff) {
            return;
        }
    }
}

}  // namespace nfs::file

NFS_BIND_CODE(0x0078fa00, nfs::file::ReadOnlineConfig_78fa00);
NFS_DIAGNOSTIC_CODE(0x0078fa00, nfs::file::ReadOnlineConfig_78fa00);
