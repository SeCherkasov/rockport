#include "game/string/integer_parse.h"
#include "game/string/string.h"

#include "core/hook.h"

#include <cstdint>

// Thirteen leaf functions, around eight hundred call sites between them, and
// no dependency on anything else we have restored. They are worth transcribing
// carefully rather than reaching for <cstring>, because five of them are not
// the function they look like:
//
//   CopyN     does not zero-pad, and does not terminate when it runs out;
//   CompareN  returns 1 for any mismatch where the left string still has
//             characters, instead of the difference of the two;
//   ToUpper   returns a pointer to the terminator, not to the string;
//   FindChar  compares the SIGN-EXTENDED character against an int, so
//             searching for 0 succeeds and returns the terminator;
//   WidenCopy sign-extends too, so a byte of 0x80 or above widens to 0xFF80.
//
// The case folding is `c &= 0x5F` guarded by two SIGNED comparisons against
// 'a' and 'z'. A byte with the high bit set reads as negative, fails the first
// test and is left alone — which is the behaviour, not an accident to tidy up.

namespace nfs::str {
namespace {

// The one shape shared by CompareNoCase and ToUpper. Signed on purpose: see
// above.
inline char FoldUpper(char c) {
    if (c >= 'a' && c <= 'z') {
        c = static_cast<char>(c & 0x5f);
    }
    return c;
}

}  // namespace

unsigned HashSeeded(const char* text, unsigned seed) {
    unsigned hash = seed;
    for (const char* p = text; *p != '\0'; ++p) {
        hash = hash * 33u + static_cast<unsigned char>(*p);
    }
    return hash;
}

// Not a call into the one above: MSVC emitted the loop twice, once with the
// seed as an argument and once with it folded into the initialiser.
unsigned Hash(const char* text) {
    unsigned hash = 0xffffffffu;
    for (const char* p = text; *p != '\0'; ++p) {
        hash = hash * 33u + static_cast<unsigned char>(*p);
    }
    return hash;
}

// A fourteenth, found at 0x005af1c0 and belonging here by shape rather than by
// address. It is the same case-folding hash as HashUpper in the header, and it
// is deliberately not that function: two things differ, and both of them
// change the answer.
//
// The byte is added ZERO-extended here (`movzx`) where HashUpper adds it
// SIGN-extended (`movsx`). For plain ASCII the two agree; for a byte of 0x80
// and above they differ by 0x100, and every character after it carries the
// difference forward multiplied by 33.
//
// And it takes a null pointer, where HashUpper walks off one. Null and empty
// both come back as the untouched seed.
//
// The fold itself is `c + 0xE0` instead of `c &= 0x5F`; on the range the two
// signed comparisons let through, 'a' to 'z', those are the same subtraction.
unsigned HashUpperUnsigned(const char* text) {
    unsigned hash = 0xffffffffu;
    if (text == nullptr) {
        return hash;
    }
    for (const char* p = text; *p != '\0'; ++p) {
        hash *= 0x21u;
        int c = static_cast<signed char>(*p);
        if (c >= 'a' && c <= 'z') {
            c -= 0x20;
        }
        hash += static_cast<unsigned char>(c);
    }
    return hash;
}

// The only one of the copies that checks its argument at all, and it checks
// only for null and for empty.
unsigned Length(const char* text) {
    if (text == nullptr || *text == '\0') {
        return 0;
    }
    unsigned n = 0;
    do {
        ++n;
    } while (text[n] != '\0');
    return n;
}

char* Copy(char* dst, const char* src) {
    dst[0] = src[0];
    if (src[0] == '\0') {
        return dst;
    }
    unsigned n = 0;
    do {
        ++n;
        *reinterpret_cast<char*>(reinterpret_cast<std::uintptr_t>(dst) + n) =
            *reinterpret_cast<const char*>(reinterpret_cast<std::uintptr_t>(src) + n);
    } while (*reinterpret_cast<char*>(reinterpret_cast<std::uintptr_t>(dst) + n) != '\0');
    return dst;
}

// strncpy without the padding: at most `count` bytes are written, the
// terminator is written only if it is reached inside the count, and nothing is
// written at all when the count is zero. A truncated result is NOT terminated.
char* CopyN(char* dst, const char* src, unsigned count) {
    if (count == 0) {
        return dst;
    }
    unsigned n = 0;
    for (;;) {
        const char c = *reinterpret_cast<const char*>(
            reinterpret_cast<std::uintptr_t>(src) + n);
        --count;
        *reinterpret_cast<char*>(reinterpret_cast<std::uintptr_t>(dst) + n) = c;
        if (c == '\0') {
            break;
        }
        ++n;
        if (count == 0) {
            break;
        }
    }
    return dst;
}

// The safe one, and the only one that takes the size of the destination rather
// than a count of characters: it writes at most size-1 characters and always
// terminates. A null source, a size of one and a size of zero all produce an
// empty string — the size is compared signed, so a negative size behaves like
// zero rather than running away.
char* CopyBounded(char* dst, const char* src, int size) {
    int count = 0;
    if (src != nullptr) {
        const int last = size - 1;
        if (last > 0) {
            for (const char* p = src; *p != '\0'; ++p) {
                dst[count] = *p;
                ++count;
                if (count >= last) {
                    break;
                }
            }
        }
    }
    dst[count] = '\0';
    return dst;
}

char* Concat(char* dst, const char* head, const char* tail) {
    unsigned n = 0;
    for (const char* p = head; *p != '\0'; ++p) {
        dst[n] = *p;
        ++n;
    }
    for (const char* p = tail; *p != '\0'; ++p) {
        dst[n] = *p;
        ++n;
    }
    dst[n] = '\0';
    return dst;
}

// Null is ordered before everything, including before another null, which
// compares equal. The original spells the first of those as `neg`/`sbb`, which
// yields 0 for a null right side and -1 otherwise.
int Compare(const char* left, const char* right) {
    if (left == nullptr) {
        return right == nullptr ? 0 : -1;
    }
    if (right == nullptr) {
        return 1;
    }
    std::uintptr_t leftAddress = reinterpret_cast<std::uintptr_t>(left);
    std::uintptr_t rightAddress = reinterpret_cast<std::uintptr_t>(right);
    char a = '\0';
    char b = '\0';
    do {
        a = *reinterpret_cast<const char*>(leftAddress++);
        b = *reinterpret_cast<const char*>(rightAddress++);
        if (a == '\0' || b == '\0') {
            break;
        }
    } while (a == b);
    return static_cast<int>(a) - static_cast<int>(b);
}

// This one is NOT strncmp. Only the ends of the strings produce a magnitude;
// an ordinary mismatch inside the count produces 1 whatever the characters
// were, because control falls into the same tail that asks "does the left side
// still have characters?" and stops there. Reproduced as written.
int CompareN(const char* left, const char* right, int count) {
    if (left == nullptr) {
        return right == nullptr ? 0 : -1;
    }
    if (right == nullptr) {
        return 1;
    }

    int left_to_go = count;
    for (;;) {
        const int remaining = left_to_go;
        --left_to_go;
        if (remaining == 0) {
            break;
        }
        if (*left == '\0' || *right == '\0') {
            break;
        }
        const char a = *left++;
        const char b = *right++;
        if (a != b) {
            break;
        }
    }

    // Only exhausting the count reaches this negative.
    if (left_to_go < 0) {
        return 0;
    }
    if (*left != '\0') {
        return 1;
    }
    if (*right != '\0') {
        return -1;
    }
    return static_cast<int>(left[-1]) - static_cast<int>(right[-1]);
}

int CompareNoCase(const char* left, const char* right) {
    if (left == nullptr) {
        return right == nullptr ? 0 : -1;
    }
    if (right == nullptr) {
        return 1;
    }
    char a = '\0';
    char b = '\0';
    do {
        a = FoldUpper(*left++);
        b = FoldUpper(*right++);
        if (a == '\0' || b == '\0') {
            break;
        }
    } while (a == b);
    return static_cast<int>(a) - static_cast<int>(b);
}

// The character is widened with sign extension before the comparison, so this
// finds a byte of 0x80 only when the caller passes 0xFFFFFF80. Searching for
// zero finds the terminator rather than failing.
char* FindChar(char* text, int ch) {
    if (text == nullptr) {
        return nullptr;
    }
    for (;;) {
        const char c = *text;
        if (static_cast<int>(c) == ch) {
            return text;
        }
        ++text;
        if (c == '\0') {
            return nullptr;
        }
    }
}

// Returns the end, not the beginning — except for an empty string, where the
// early exit hands back what it was given. Both are the original.
char* ToUpper(char* text) {
    if (*text == '\0') {
        return text;
    }
    for (;;) {
        *text = FoldUpper(*text);
        const char next = text[1];
        ++text;
        if (next == '\0') {
            return text;
        }
    }
}

short* WidenCopy(short* dst, const char* src) {
    dst[0] = static_cast<short>(src[0]);
    if (dst[0] == 0) {
        return dst;
    }
    unsigned n = 0;
    do {
        ++n;
        *reinterpret_cast<short*>(reinterpret_cast<std::uintptr_t>(dst) + n * 2u) =
            static_cast<short>(*reinterpret_cast<const char*>(
                reinterpret_cast<std::uintptr_t>(src) + n));
    } while (*reinterpret_cast<short*>(reinterpret_cast<std::uintptr_t>(dst) + n * 2u) != 0);
    return dst;
}

// The four below sat in unknown/ until the reference decompilation gave the
// whole of bWare/Src/Strings.cpp its EA names and showed they belong here
// with the rest of the file. Only the file and the name changed.

// 0x00460E30, 20 callers. Compare at most `limit` characters of two strings
// with case folded away, and answer with the difference of the last pair.
//
// The sign is only ever right in the case where both strings ran out together:
// everywhere else the function answers with a flat 1 or -1 that says which
// side still had characters left, and a mismatch that is not on the last
// character of the first string always answers 1 whichever way it went. That
// is what the original does and the callers live with it, so it stands.
//
// A null first string answers 0 against a null second and -1 against any
// other; a null second against a live first answers 1.
int CompareNoCaseN(const char* first, const char* second, int limit) {
    if (first == nullptr) {
        return second != nullptr ? -1 : 0;
    }
    if (second == nullptr) {
        return 1;
    }

    const signed char* a = reinterpret_cast<const signed char*>(first);
    const signed char* b = reinterpret_cast<const signed char*>(second);
    int left = limit;
    for (;;) {
        const int before = left;
        --left;
        if (before == 0) {
            break;
        }
        signed char x = *a;
        if (x == 0) {
            break;
        }
        signed char y = *b;
        if (y == 0) {
            break;
        }
        if (x >= 'a' && x <= 'z') {
            x = static_cast<signed char>(x & 0x5f);
        }
        if (y >= 'a' && y <= 'z') {
            y = static_cast<signed char>(y & 0x5f);
        }
        ++b;
        ++a;
        if (x != y) {
            break;
        }
    }

    // The counter is looked at after every way out of the loop, not only
    // after the one that used it up. A limit that starts at zero or below is
    // already negative on the first step, so any answer at all comes back as
    // "the same" -- which is what the original says and what a caller passing
    // a negative length gets.
    if (left < 0) {
        return 0;
    }
    if (*a != 0) {
        return 1;
    }
    if (*b != 0) {
        return -1;
    }
    signed char x = a[-1];
    signed char y = b[-1];
    if (x >= 'a' && x <= 'z') {
        x = static_cast<signed char>(x & 0x5f);
    }
    if (y >= 'a' && y <= 'z') {
        y = static_cast<signed char>(y & 0x5f);
    }
    return static_cast<int>(x) - static_cast<int>(y);
}

// 0x00460F80, 35 callers. Read a number off the front of a string: hex when it
// opens with "0x", decimal with an optional sign otherwise. There is no end
// pointer and no overflow: the walk stops at the terminator or at the first
// character that is not a digit, and what has accumulated so far is the answer.
//
// Every comparison against a character is signed here, so a byte above 0x7F
// falls out of every range and ends the walk. The hex path folds case with
// `and 0x5F`, which is why only 'a'..'z' get folded and the punctuation in
// between does not.
int ToLong(const char* text) {
    return IntegerFromText(text);
}

// 0x00461160. wcslen. A null string and an empty one both answer zero, and
// they are two separate tests in the original because the loop increments
// before it looks.
unsigned WideLength(const unsigned short* text) {
    if (text == nullptr || text[0] == 0u) {
        return 0u;
    }
    unsigned length = 0u;
    while (text[++length] != 0u) {
    }
    return length;
}

// 0x00461220. Widen at most `count` characters into words, SIGN-extending each
// one, and stop after writing the terminator. The count is spent on the
// terminator too, so a count of one writes exactly one word.
void WidenCopyN(short* out, const char* text, unsigned count) {
    if (count == 0u) {
        return;
    }
    for (;;) {
        const short wide = static_cast<signed char>(*text);
        --count;
        *out = wide;
        if (wide == 0) {
            return;
        }
        ++text;
        ++out;
        if (count == 0u) {
            return;
        }
    }
}

}  // namespace nfs::str

NFS_BIND_CODE(0x00460bc0, nfs::str::HashUpper);
NFS_DIAGNOSTIC_CODE(0x00460bc0, nfs::str::HashUpper);
NFS_BIND_CODE(0x005af1c0, nfs::str::HashUpperUnsigned);
NFS_DIAGNOSTIC_CODE(0x005af1c0, nfs::str::HashUpperUnsigned);
NFS_BIND_CODE(0x00460bf0, nfs::str::Hash);
NFS_DIAGNOSTIC_CODE(0x00460bf0, nfs::str::Hash);
NFS_BIND_CODE(0x00460c20, nfs::str::HashSeeded);
NFS_DIAGNOSTIC_CODE(0x00460c20, nfs::str::HashSeeded);
NFS_BIND_CODE(0x00460c50, nfs::str::Length);
NFS_DIAGNOSTIC_CODE(0x00460c50, nfs::str::Length);
NFS_BIND_CODE(0x00460c70, nfs::str::Copy);
NFS_DIAGNOSTIC_CODE(0x00460c70, nfs::str::Copy);
NFS_BIND_CODE(0x00460ca0, nfs::str::CopyN);
NFS_DIAGNOSTIC_CODE(0x00460ca0, nfs::str::CopyN);
NFS_BIND_CODE(0x00469750, nfs::str::CopyN);
NFS_DIAGNOSTIC_CODE(0x00469750, nfs::str::CopyN);
NFS_BIND_CODE(0x00460cd0, nfs::str::CopyBounded);
NFS_DIAGNOSTIC_CODE(0x00460cd0, nfs::str::CopyBounded);
NFS_BIND_CODE(0x00460d20, nfs::str::Compare);
NFS_DIAGNOSTIC_CODE(0x00460d20, nfs::str::Compare);
NFS_BIND_CODE(0x00469730, nfs::str::Compare);
NFS_DIAGNOSTIC_CODE(0x00469730, nfs::str::Compare);
NFS_BIND_CODE(0x00460d60, nfs::str::CompareN);
NFS_DIAGNOSTIC_CODE(0x00460d60, nfs::str::CompareN);
NFS_BIND_CODE(0x00460dd0, nfs::str::CompareNoCase);
NFS_DIAGNOSTIC_CODE(0x00460dd0, nfs::str::CompareNoCase);
NFS_BIND_CODE(0x005b0f50, nfs::str::CompareNoCase);
NFS_DIAGNOSTIC_CODE(0x005b0f50, nfs::str::CompareNoCase);
NFS_BIND_CODE(0x00460ed0, nfs::str::Concat);
NFS_DIAGNOSTIC_CODE(0x00460ed0, nfs::str::Concat);
NFS_BIND_CODE(0x00460f20, nfs::str::FindChar);
NFS_DIAGNOSTIC_CODE(0x00460f20, nfs::str::FindChar);
NFS_BIND_CODE(0x00460f50, nfs::str::ToUpper);
NFS_DIAGNOSTIC_CODE(0x00460f50, nfs::str::ToUpper);
NFS_BIND_CODE(0x004611c0, nfs::str::WidenCopy);
NFS_DIAGNOSTIC_CODE(0x004611c0, nfs::str::WidenCopy);
NFS_BIND_CODE(0x00460e30, nfs::str::CompareNoCaseN);
NFS_DIAGNOSTIC_CODE(0x00460e30, nfs::str::CompareNoCaseN);
NFS_BIND_CODE(0x00460f80, nfs::str::ToLong);
NFS_DIAGNOSTIC_CODE(0x00460f80, nfs::str::ToLong);
NFS_BIND_CODE(0x00461160, nfs::str::WideLength);
NFS_DIAGNOSTIC_CODE(0x00461160, nfs::str::WideLength);
NFS_BIND_CODE(0x005b3210, nfs::str::WideLength);
NFS_DIAGNOSTIC_CODE(0x005b3210, nfs::str::WideLength);
NFS_BIND_CODE(0x00461220, nfs::str::WidenCopyN);
NFS_DIAGNOSTIC_CODE(0x00461220, nfs::str::WidenCopyN);
