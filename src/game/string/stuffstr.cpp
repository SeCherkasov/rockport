#include "core/hook.h"
#include "game/string/debug_text_buffer.h"
#include "game/string/string.h"

namespace nfs::string {

namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        reinterpret_cast<const char*>(self) + offset);
}

}  // namespace

// 0x00461410. Whether a name matches a pattern, where `*` stands for any run
// of characters, `?` for any one, and the letters compare without regard to
// case. The comparison uppercases with `and 0x5f`, which is only right for
// a..z and is why each side is range-tested first.
//
// The backtracking is the usual one written without recursion: at a star the
// place in the pattern just past it and the place in the name one further on
// are put aside, and a mismatch after that returns to them rather than
// answering no. Only the first mismatch before any star answers no.
//
// A pattern that has run out matches only a name that has run out too, save
// for trailing stars, which are stepped over first.
int bMatchNameWithWildcard(const char* pattern, const char* text) {
    const char* fallback_pattern = nullptr;
    const char* fallback_text = nullptr;
    bool past_star = false;

    while (*text != '\0') {
        const signed char want = static_cast<signed char>(*pattern);

        if (want == '*') {
            past_star = true;
            ++pattern;
            if (*pattern == '\0') {
                return 1;
            }
            fallback_pattern = pattern;
            fallback_text = text + 1;
            continue;
        }

        signed char folded_want = want;
        if (folded_want >= 0x61 && folded_want <= 0x7a) {
            folded_want = static_cast<signed char>(folded_want & 0x5f);
        }

        signed char folded_here = static_cast<signed char>(*text);
        if (folded_here >= 0x61 && folded_here <= 0x7a) {
            folded_here = static_cast<signed char>(folded_here & 0x5f);
        }

        if (folded_want == folded_here || want == '?') {
            ++pattern;
            ++text;
            continue;
        }

        if (!past_star) {
            return 0;
        }

        pattern = fallback_pattern;
        text = fallback_text;
        ++fallback_text;
    }

    while (*pattern == '*') {
        ++pattern;
    }
    return *pattern == '\0' ? 1 : 0;
}

// 0x0045EEC0. Puts a run of bytes into a sink: a write pointer at +0x00, the
// room it has at +0x04, and a byte at +0x08 that says which of the two ways to
// do it.
//
// With that byte clear the run goes in as a block, cut to the room that is
// left, and the caller's position is moved on by however much went in --
// whether or not there is anywhere to put it, because the position counts what
// was written rather than what fitted.
//
// With it set, send each byte to the debug text buffer. The sink itself
// only takes a byte while the caller's position
// is still short of the room, and only if it has anywhere to put it -- and the
// position moves on either way.
void _stuff_str(void* sink, const unsigned char* text, int count,
                       int* position) {
    if (At<unsigned char>(sink, 0x8) == 0) {
        const int room = At<int>(sink, 0x4) - *position - 1;
        int fits = count;
        if (fits > room) {
            fits = room;
        }
        *position += fits;
        if (At<unsigned char*>(sink, 0x0) == nullptr) {
            return;
        }
        if (fits <= 0) {
            return;
        }
        const unsigned char* from = text;
        do {
            const unsigned char letter = *from;
            *At<unsigned char*>(sink, 0x0) = letter;
            At<unsigned char*>(sink, 0x0) = At<unsigned char*>(sink, 0x0) + 1;
            ++from;
            --fits;
        } while (fits != 0);
        return;
    }

    if (count == 0) {
        return;
    }

    const unsigned char* from = text;
    int left = count;
    do {
        const unsigned char letter = *from;
        if (At<unsigned char>(sink, 0x8) != 0) {
            DebugTextBuffer::Append(static_cast<char>(letter));
        } else if (*position < At<int>(sink, 0x4) - 1) {
            unsigned char* const place = At<unsigned char*>(sink, 0x0);
            if (place != nullptr) {
                *place = letter;
                At<unsigned char*>(sink, 0x0) = place + 1;
            }
        } else {
            ++from;
            --left;
            continue;
        }
        *position += 1;
        ++from;
        --left;
    } while (left != 0);
}

}  // namespace nfs::string

NFS_BIND_CODE(0x0045eec0, nfs::string::_stuff_str);
NFS_DIAGNOSTIC_CODE(0x0045eec0, nfs::string::_stuff_str);
NFS_BIND_CODE(0x00461410, nfs::string::bMatchNameWithWildcard);
NFS_DIAGNOSTIC_CODE(0x00461410, nfs::string::bMatchNameWithWildcard);
