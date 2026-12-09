#include "game/string/byte_string.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// SplitPath, EA library unit 14.

// Sweep 53: the CRT-and-media band, 0x007E0000..0x00800000.
//
// What lives here is the tail of the Microsoft runtime the game was linked
// against (string compares, a CRC, the cpuid probe, the decimal formatter that
// printf leans on), the file-cache layer that sits on top of CreateFileA, and
// the video/audio streaming code. The three kinds do not mix, so the file is
// laid out in that order.
//
// Three rules shaped which bodies could be taken at all:
//
//   * A function whose callee expects an argument in a register no C++ calling
//     convention carries is not takeable. MSVC 7.1 did that here more than
//     anywhere else in the image: 0x007edd78 reads its path in eax, 0x007eed65
//     the same, 0x007f0a70 the same, 0x007ed545 takes its object in esi,
//     0x007ed83c an out-parameter in ebx. Every caller of those was dropped;
//     the list is in the batch report.
//   * Fills and copies are written either as a call into the game's own
//     zeroing helpers (0x007f0df9, 0x007f0fe0, 0x007f0e0f) or as inline
//     `rep stos`. A plain C loop turns into memset at -O3 and the original makes
//     no call there.
//   * Every literal address is the one the original names. Where the loop over
//     a fixed-size table would let the compiler fold the base into a run of
//     absolute addresses, the base goes through ::nfs::Opaque first.

namespace nfs::sweep53 {
namespace {
// A byte copy that stays a byte copy. The barrier inside the loop is what
// keeps -O3 from recognising the shape and emitting a call to strcpy, which
// would not link and, if it did, would not exist beside the game.
inline void CopyString(char* dst, const char* src) {
    unsigned char c;
    do {
        c = static_cast<unsigned char>(*src++);
        *dst++ = static_cast<char>(c);
        __asm__ volatile("" ::: "memory");
    } while (c != 0);
}

// Same reasoning for the length walk.
inline unsigned StringLength(const char* s) {
    const char* p = s;
    while (*p != '\0') {
        ++p;
        __asm__ volatile("" ::: "memory");
    }
    return static_cast<unsigned>(p - s);
}

}  // namespace
}  // namespace nfs::sweep53

// ---------------------------------------------------------------------------
// The file layer: search paths, the device a path belongs to, the name cache,
// and the two wrappers over FindFirstFile/FindNextFile.
// ---------------------------------------------------------------------------

namespace nfs::sweep53 {
namespace {inline void StrNCpy(char* dst, const char* src, unsigned size) {
    ::nfs::str::bytes::CopyPadded(dst, src, size);
}

}  // namespace

// 0x007f437c. Splits a path into directory and file at the last separator,
// each truncated to 0x1f bytes. The scan runs from the terminator backwards
// and stops at the first separator it meets; when there is none, the second
// copy starts at address one, exactly as the original does.
void SplitPath_7f437c(const char* path, char* directory, char* file) {
    char work[0x40];
    CopyString(work, path);

    char* separator = nullptr;
    unsigned position = StringLength(path);
    while (position != 0u) {
        char* const at = work + position;
        const char c = *at;
        if (c == '\\' || c == '/') {
            separator = at;
            *at = '\0';
        }
        --position;
        if (separator != nullptr) {
            break;
        }
    }

    StrNCpy(directory, work, 0x1fu);
    StrNCpy(file, reinterpret_cast<const char*>(
                      reinterpret_cast<unsigned>(separator) + 1u), 0x1fu);
}

}  // namespace nfs::sweep53

NFS_BIND_CODE(0x007f437c, nfs::sweep53::SplitPath_7f437c);
NFS_DIAGNOSTIC_CODE(0x007f437c, nfs::sweep53::SplitPath_7f437c);
