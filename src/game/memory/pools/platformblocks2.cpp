#include <mmintrin.h>
#include <xmmintrin.h>

#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// The other three pairs of unit 13's block copy and block fill; the plain
// pair and the selector are described in memory/platformblocks.cpp, next to
// which this file belongs. The selector at 0x007F107B tests the feature
// word it is given and stores the pair at 0x00907FA8 (fill) and 0x00907FAC
// (copy):
//
//   bit 25 (SSE)            Fill_7f1791 / Copy_7f1685, xmm, movntps
//   bit 22 (MMX extensions) Fill_7f15d1 / Copy_7f143b, mm, movntq
//   bit 23 (MMX)            Fill_7f1387 / Copy_7f129d, mm, movq
//
// All six walk the block the way the plain pair does: a head of one, two
// and four bytes (the SSE pair adds eight and sixteen) as the destination's
// low bits ask, each taken only when that much is left, compared signed
// (`jl`); then the runs, each entered while the count less the run stays
// non-negative (`jns`); then a tail of four, two and one byte compared
// unsigned (`jb`). Each answers the destination cursor where it stopped.
// The head is entered only when `test eax,K` finds a misaligned
// destination, and K differs per body (0x7 for the MMX copies, 0x3 for the
// MMX fills, 0x1F for the SSE pair), so a destination with the higher bits
// set and the lower clear skips the head altogether.
//
// The MMX bodies execute `emms` on both ways out and never before the
// runs; the SSE bodies have none, and none of the six has a fence or a
// prefetch. The fills keep the whole second word as the pattern: the runs
// store it twice (MMX) or four times (SSE) per unit, the tails and heads
// its low four, two and one bytes.
//
// Each function is compiled for the instruction set of its own path only:
// the SSE pair runs on a processor with SSE and without SSE2, and the
// movntq pair on one that has AMD's MMX extensions and perhaps no SSE (with
// SSE enabled GCC built the pattern there through `movss`/`unpcklps`).
// The empty asm statements with the "y" constraint keep each eight-byte
// value in an mm register so that it is moved with `movq`, as there, and
// not through xmm or integer registers. The cursors are hidden from the compiler on every turn, as in
// the plain pair, so that no run becomes a call to memcpy or memset.

namespace nfs::memory {
namespace {

using Word = unsigned __attribute__((may_alias, aligned(1)));
using Half = unsigned short __attribute__((may_alias, aligned(1)));

// The integer head of the copies, 0x007F133B..0x007F1382 and the same
// blocks in 0x007F143B and 0x007F1685: bytes through bl, bx, ebx.
inline void CopyHead(unsigned char*& to, const unsigned char*& from,
                     unsigned& left) {
    if ((reinterpret_cast<unsigned>(to) & 0x1u) != 0 &&
        static_cast<int>(left) >= 1) {
        *to = *from;
        ++from;
        ++to;
        --left;
    }
    if ((reinterpret_cast<unsigned>(to) & 0x2u) != 0 &&
        static_cast<int>(left) >= 2) {
        *reinterpret_cast<Half*>(to) = *reinterpret_cast<const Half*>(from);
        from += 2;
        to += 2;
        left -= 2u;
    }
    if ((reinterpret_cast<unsigned>(to) & 0x4u) != 0 &&
        static_cast<int>(left) >= 4) {
        *reinterpret_cast<Word*>(to) = *reinterpret_cast<const Word*>(from);
        from += 4;
        to += 4;
        left -= 4u;
    }
}

// The integer tail of the copies, 0x007F1305..0x007F1336 and its twins;
// `left` is what remains below eight, already known non-zero.
inline unsigned char* CopyTail(unsigned char* to, const unsigned char* from,
                               unsigned left) {
    if (left >= 4u) {
        *reinterpret_cast<Word*>(to) = *reinterpret_cast<const Word*>(from);
        from += 4;
        to += 4;
        left -= 4u;
    }
    if (left >= 2u) {
        *reinterpret_cast<Half*>(to) = *reinterpret_cast<const Half*>(from);
        from += 2;
        to += 2;
        left -= 2u;
    }
    if (left >= 1u) {
        *to = *from;
        ++to;
    }
    return to;
}

// The integer head of the fills, 0x007F13FD..0x007F1433 and its twins:
// dl, dx, edx.
inline void FillHead(unsigned char*& to, unsigned pattern, unsigned& left) {
    if ((reinterpret_cast<unsigned>(to) & 0x1u) != 0 &&
        static_cast<int>(left) >= 1) {
        *to = static_cast<unsigned char>(pattern);
        ++to;
        --left;
    }
    if ((reinterpret_cast<unsigned>(to) & 0x2u) != 0 &&
        static_cast<int>(left) >= 2) {
        *reinterpret_cast<Half*>(to) = static_cast<unsigned short>(pattern);
        to += 2;
        left -= 2u;
    }
    if ((reinterpret_cast<unsigned>(to) & 0x4u) != 0 &&
        static_cast<int>(left) >= 4) {
        *reinterpret_cast<Word*>(to) = pattern;
        to += 4;
        left -= 4u;
    }
}

// The integer tail of the fills, 0x007F13D6..0x007F13F9 and its twins.
inline unsigned char* FillTail(unsigned char* to, unsigned pattern,
                               unsigned left) {
    if (left >= 4u) {
        *reinterpret_cast<Word*>(to) = pattern;
        to += 4;
        left -= 4u;
    }
    if (left >= 2u) {
        *reinterpret_cast<Half*>(to) = static_cast<unsigned short>(pattern);
        to += 2;
        left -= 2u;
    }
    if (left >= 1u) {
        *to = static_cast<unsigned char>(pattern);
        ++to;
    }
    return to;
}

// `movq mm,[r]`.
__attribute__((target("mmx"))) inline __m64 Load64(const unsigned char* at) {
    __m64 value = *reinterpret_cast<const __m64_u*>(at);
    __asm__("" : "+y"(value));
    return value;
}

// `movq [r],mm`. The statement is volatile so that a value stored on every
// turn is not hoisted out of the loop and then stored through integer
// registers.
__attribute__((target("mmx"))) inline void Store64(unsigned char* at,
                                                   __m64 value) {
    __asm__ __volatile__("" : : "y"(value));
    *reinterpret_cast<__m64_u*>(at) = value;
}

// `movntq [r],mm`. The instruction came with AMD's MMX extensions (the
// feature bit 22 the selector tests) as well as with SSE; the builtin is the
// one `_mm_stream_pi` wraps, reachable here without SSE.
__attribute__((target("mmx,3dnowa"))) inline void Stream64(unsigned char* at,
                                                           __m64 value) {
    __builtin_ia32_movntq(reinterpret_cast<unsigned long long*>(at),
                          (unsigned long long)value);
}

// `movd mm0,edx; punpckldq mm0,mm0`: the pattern in both halves.
__attribute__((target("mmx"))) inline __m64 Spread64(unsigned pattern) {
    __m64 value = _mm_cvtsi32_si64(static_cast<int>(pattern));
    return _mm_unpacklo_pi32(value, value);
}

}  // namespace

// 0x007F129D, 234 bytes. The MMX block copy (feature bit 23): runs of 32
// bytes through mm0..mm3 (all four loaded, then all four stored), then of
// 8 through mm0, `movq` both ways; `emms` on both ways out. The head is
// taken when `test eax,0x7` finds the destination misaligned. Cdecl, three
// words (destination, source, count), bare `ret`; answers the destination
// cursor.
__attribute__((target("mmx"))) void* CopyMmx_7f129d(void* destination,
                                                   const void* source,
                                                   unsigned count) {
    unsigned char* to = static_cast<unsigned char*>(destination);
    const unsigned char* from = static_cast<const unsigned char*>(source);
    unsigned left = count;
    // 0x007F133B..0x007F1382.
    if ((reinterpret_cast<unsigned>(to) & 0x7u) != 0) {
        CopyHead(to, from, left);
    }
    // 0x007F12B5..0x007F12E4: runs of 32 bytes.
    left -= 0x20u;
    while (static_cast<int>(left) >= 0) {
        to = ::nfs::Opaque(to);
        from = ::nfs::Opaque(from);
        const __m64 a0 = Load64(from);
        const __m64 a1 = Load64(from + 0x8);
        const __m64 a2 = Load64(from + 0x10);
        const __m64 a3 = Load64(from + 0x18);
        Store64(to, a0);
        Store64(to + 0x8, a1);
        Store64(to + 0x10, a2);
        Store64(to + 0x18, a3);
        from += 0x20;
        to += 0x20;
        left -= 0x20u;
    }
    // 0x007F12E6..0x007F12FA: runs of 8 bytes.
    left += 0x18u;
    while (static_cast<int>(left) >= 0) {
        to = ::nfs::Opaque(to);
        from = ::nfs::Opaque(from);
        Store64(to, Load64(from));
        from += 8;
        to += 8;
        left -= 8u;
    }
    // 0x007F12FC..0x007F133A: the tail.
    left += 8u;
    if (left == 0) {
        _mm_empty();
        return to;
    }
    to = CopyTail(to, from, left);
    _mm_empty();
    return to;
}

// 0x007F1387, 180 bytes. The MMX block fill (feature bit 23): the pattern
// spread over both halves of mm0 (after the head), runs of 32 bytes as
// four `movq` stores with the count lowered before them, then of 8; `emms`
// on both ways out. The head is taken when `test eax,0x3` finds the
// destination misaligned. Cdecl, three words (destination, pattern,
// count), bare `ret`; answers the destination cursor.
__attribute__((target("mmx"))) void* FillMmx_7f1387(void* destination,
                                                   unsigned pattern,
                                                   unsigned count) {
    unsigned char* to = static_cast<unsigned char*>(destination);
    unsigned left = count;
    // 0x007F13FD..0x007F1436.
    if ((reinterpret_cast<unsigned>(to) & 0x3u) != 0) {
        FillHead(to, pattern, left);
    }
    // 0x007F139A..0x007F13BC: runs of 32 bytes.
    const __m64 spread = Spread64(pattern);
    left -= 0x20u;
    while (static_cast<int>(left) >= 0) {
        left -= 0x20u;
        to = ::nfs::Opaque(to);
        Store64(to, spread);
        Store64(to + 0x8, spread);
        Store64(to + 0x10, spread);
        Store64(to + 0x18, spread);
        to += 0x20;
    }
    // 0x007F13BE..0x007F13CC: runs of 8 bytes.
    left += 0x18u;
    while (static_cast<int>(left) >= 0) {
        to = ::nfs::Opaque(to);
        Store64(to, spread);
        to += 8;
        left -= 8u;
    }
    // 0x007F13CE..0x007F13FC: the tail.
    left += 8u;
    if (left == 0) {
        _mm_empty();
        return to;
    }
    to = FillTail(to, pattern, left);
    _mm_empty();
    return to;
}

// 0x007F143B, 406 bytes. The non-temporal MMX block copy (feature bit 22):
// runs of 128 bytes, in the original's order -- the first word of each
// 32-byte quarter loaded into mm0, mm4, mm5, mm6 up front, then each
// quarter's other three through mm1..mm3 just before its four `movntq`
// stores; then runs of 32 bytes (four loads, four `movntq`), then of 8
// (`movq` in, `movntq` out); `emms` on both ways out, no fence. The head is
// taken when `test eax,0x7` finds the destination misaligned. Cdecl, three
// words, bare `ret`; answers the destination cursor.
__attribute__((target("mmx,3dnowa"))) void* CopyStreamMmx_7f143b(
    void* destination, const void* source, unsigned count) {
    unsigned char* to = static_cast<unsigned char*>(destination);
    const unsigned char* from = static_cast<const unsigned char*>(source);
    unsigned left = count;
    // 0x007F1585..0x007F15CC.
    if ((reinterpret_cast<unsigned>(to) & 0x7u) != 0) {
        CopyHead(to, from, left);
    }
    // 0x007F1453..0x007F14FC: runs of 128 bytes.
    left -= 0x80u;
    while (static_cast<int>(left) >= 0) {
        to = ::nfs::Opaque(to);
        from = ::nfs::Opaque(from);
        const __m64 q0 = Load64(from);
        const __m64 q1 = Load64(from + 0x20);
        const __m64 q2 = Load64(from + 0x40);
        const __m64 q3 = Load64(from + 0x60);
        __m64 b1 = Load64(from + 0x8);
        __m64 b2 = Load64(from + 0x10);
        __m64 b3 = Load64(from + 0x18);
        Stream64(to, q0);
        Stream64(to + 0x8, b1);
        Stream64(to + 0x10, b2);
        Stream64(to + 0x18, b3);
        b1 = Load64(from + 0x28);
        b2 = Load64(from + 0x30);
        b3 = Load64(from + 0x38);
        Stream64(to + 0x20, q1);
        Stream64(to + 0x28, b1);
        Stream64(to + 0x30, b2);
        Stream64(to + 0x38, b3);
        b1 = Load64(from + 0x48);
        b2 = Load64(from + 0x50);
        b3 = Load64(from + 0x58);
        Stream64(to + 0x40, q2);
        Stream64(to + 0x48, b1);
        Stream64(to + 0x50, b2);
        Stream64(to + 0x58, b3);
        b1 = Load64(from + 0x68);
        b2 = Load64(from + 0x70);
        b3 = Load64(from + 0x78);
        Stream64(to + 0x60, q3);
        Stream64(to + 0x68, b1);
        Stream64(to + 0x70, b2);
        Stream64(to + 0x78, b3);
        from += 0x80;
        to += 0x80;
        left -= 0x80u;
    }
    // 0x007F1502..0x007F152E: runs of 32 bytes.
    left += 0x60u;
    while (static_cast<int>(left) >= 0) {
        to = ::nfs::Opaque(to);
        from = ::nfs::Opaque(from);
        const __m64 a0 = Load64(from);
        const __m64 a1 = Load64(from + 0x8);
        const __m64 a2 = Load64(from + 0x10);
        const __m64 a3 = Load64(from + 0x18);
        Stream64(to, a0);
        Stream64(to + 0x8, a1);
        Stream64(to + 0x10, a2);
        Stream64(to + 0x18, a3);
        from += 0x20;
        to += 0x20;
        left -= 0x20u;
    }
    // 0x007F1530..0x007F1544: runs of 8 bytes.
    left += 0x18u;
    while (static_cast<int>(left) >= 0) {
        to = ::nfs::Opaque(to);
        from = ::nfs::Opaque(from);
        Stream64(to, Load64(from));
        from += 8;
        to += 8;
        left -= 8u;
    }
    // 0x007F1546..0x007F1584: the tail.
    left += 8u;
    if (left == 0) {
        _mm_empty();
        return to;
    }
    to = CopyTail(to, from, left);
    _mm_empty();
    return to;
}

// 0x007F15D1, 180 bytes. The non-temporal MMX block fill (feature bit 22):
// the MMX fill with `movntq` in the runs of 32 bytes; the runs of 8 still
// store with `movq`. `emms` on both ways out, no fence. The head is taken
// when `test eax,0x3` finds the destination misaligned. Cdecl, three
// words, bare `ret`; answers the destination cursor.
__attribute__((target("mmx,3dnowa"))) void* FillStreamMmx_7f15d1(
    void* destination, unsigned pattern, unsigned count) {
    unsigned char* to = static_cast<unsigned char*>(destination);
    unsigned left = count;
    // 0x007F1647..0x007F1680.
    if ((reinterpret_cast<unsigned>(to) & 0x3u) != 0) {
        FillHead(to, pattern, left);
    }
    // 0x007F15E4..0x007F1606: runs of 32 bytes.
    const __m64 spread = Spread64(pattern);
    left -= 0x20u;
    while (static_cast<int>(left) >= 0) {
        left -= 0x20u;
        to = ::nfs::Opaque(to);
        Stream64(to, spread);
        Stream64(to + 0x8, spread);
        Stream64(to + 0x10, spread);
        Stream64(to + 0x18, spread);
        to += 0x20;
    }
    // 0x007F1608..0x007F1616: runs of 8 bytes.
    left += 0x18u;
    while (static_cast<int>(left) >= 0) {
        to = ::nfs::Opaque(to);
        Store64(to, spread);
        to += 8;
        left -= 8u;
    }
    // 0x007F1618..0x007F1646: the tail.
    left += 8u;
    if (left == 0) {
        _mm_empty();
        return to;
    }
    to = FillTail(to, pattern, left);
    _mm_empty();
    return to;
}

// 0x007F1685, 268 bytes. The SSE block copy (feature bit 25): the head
// goes on past four bytes to eight (`movlps` in and out) and sixteen
// (`movups` in, `movaps` out: the destination is 16-aligned by then, since
// every smaller step was taken or nothing that large is left); then runs
// of 32 bytes (`movups` in, `movntps` out), then of 8 (`movlps` both
// ways). No fence, no `emms`. The head is taken when `test eax,0x1f` finds
// the destination misaligned. Cdecl, three words, bare `ret`; answers the
// destination cursor.
__attribute__((target("sse"))) void* CopySse_7f1685(void* destination,
                                                   const void* source,
                                                   unsigned count) {
    unsigned char* to = static_cast<unsigned char*>(destination);
    const unsigned char* from = static_cast<const unsigned char*>(source);
    unsigned left = count;
    // xmm0 keeps whatever it held: only its low half is ever loaded and
    // stored. The empty statement names a register without writing it.
    __m128 low;
    __asm__("" : "=x"(low));
    // 0x007F170F..0x007F178C.
    if ((reinterpret_cast<unsigned>(to) & 0x1fu) != 0) {
        CopyHead(to, from, left);
        if ((reinterpret_cast<unsigned>(to) & 0x8u) != 0 &&
            static_cast<int>(left) >= 8) {
            low = _mm_loadl_pi(low, reinterpret_cast<const __m64*>(from));
            from += 8;
            _mm_storel_pi(reinterpret_cast<__m64*>(to), low);
            to += 8;
            left -= 8u;
        }
        if ((reinterpret_cast<unsigned>(to) & 0x10u) != 0 &&
            static_cast<int>(left) >= 16) {
            const __m128 block =
                _mm_loadu_ps(reinterpret_cast<const float*>(from));
            from += 0x10;
            _mm_store_ps(reinterpret_cast<float*>(to), block);
            to += 0x10;
            left -= 0x10u;
        }
    }
    // 0x007F1699..0x007F16BC: runs of 32 bytes.
    left -= 0x20u;
    while (static_cast<int>(left) >= 0) {
        to = ::nfs::Opaque(to);
        from = ::nfs::Opaque(from);
        const __m128 a0 = _mm_loadu_ps(reinterpret_cast<const float*>(from));
        const __m128 a1 =
            _mm_loadu_ps(reinterpret_cast<const float*>(from + 0x10));
        _mm_stream_ps(reinterpret_cast<float*>(to), a0);
        _mm_stream_ps(reinterpret_cast<float*>(to + 0x10), a1);
        from += 0x20;
        to += 0x20;
        left -= 0x20u;
    }
    // 0x007F16BE..0x007F16D2: runs of 8 bytes.
    left += 0x18u;
    while (static_cast<int>(left) >= 0) {
        to = ::nfs::Opaque(to);
        from = ::nfs::Opaque(from);
        low = _mm_loadl_pi(low, reinterpret_cast<const __m64*>(from));
        _mm_storel_pi(reinterpret_cast<__m64*>(to), low);
        from += 8;
        to += 8;
        left -= 8u;
    }
    // 0x007F16D4..0x007F170E: the tail.
    left += 8u;
    if (left == 0) {
        return to;
    }
    return CopyTail(to, from, left);
}

// 0x007F1791, 226 bytes. The SSE block fill (feature bit 25): the pattern
// is read once more from its stack slot with `movss` and spread over the
// four lanes (`shufps xmm0,xmm0,0`) before anything else; the head goes on
// to eight bytes (`movlps`) and sixteen (`movaps`); runs of 32 bytes as two
// `movntps`, then of 8 (`movlps`). No fence. The head is taken when `test
// eax,0x1f` finds the destination misaligned. Cdecl, three words, bare
// `ret`; answers the destination cursor.
__attribute__((target("sse"))) void* FillSse_7f1791(void* destination,
                                                   unsigned pattern,
                                                   unsigned count) {
    unsigned char* to = static_cast<unsigned char*>(destination);
    unsigned left = count;
    __m128 spread = _mm_load_ss(reinterpret_cast<const float*>(&pattern));
    spread = _mm_shuffle_ps(spread, spread, 0x0);
    // 0x007F180B..0x007F186E.
    if ((reinterpret_cast<unsigned>(to) & 0x1fu) != 0) {
        FillHead(to, pattern, left);
        if ((reinterpret_cast<unsigned>(to) & 0x8u) != 0 &&
            static_cast<int>(left) >= 8) {
            _mm_storel_pi(reinterpret_cast<__m64*>(to), spread);
            to += 8;
            left -= 8u;
        }
        if ((reinterpret_cast<unsigned>(to) & 0x10u) != 0 &&
            static_cast<int>(left) >= 16) {
            _mm_store_ps(reinterpret_cast<float*>(to), spread);
            to += 0x10;
            left -= 0x10u;
        }
    }
    // 0x007F17AE..0x007F17CE: runs of 32 bytes.
    left -= 0x20u;
    while (static_cast<int>(left) >= 0) {
        to = ::nfs::Opaque(to);
        _mm_stream_ps(reinterpret_cast<float*>(to), spread);
        _mm_stream_ps(reinterpret_cast<float*>(to + 0x10), spread);
        to += 0x20;
        left -= 0x20u;
    }
    // 0x007F17D0..0x007F17DE: runs of 8 bytes.
    left += 0x18u;
    while (static_cast<int>(left) >= 0) {
        to = ::nfs::Opaque(to);
        _mm_storel_pi(reinterpret_cast<__m64*>(to), spread);
        to += 8;
        left -= 8u;
    }
    // 0x007F17E0..0x007F180A: the tail.
    left += 8u;
    if (left == 0) {
        return to;
    }
    return FillTail(to, pattern, left);
}

}  // namespace nfs::memory

NFS_BIND_CODE(0x007f129d, nfs::memory::CopyMmx_7f129d);
NFS_DIAGNOSTIC_CODE(0x007f129d, nfs::memory::CopyMmx_7f129d);
NFS_BIND_CODE(0x007f1387, nfs::memory::FillMmx_7f1387);
NFS_DIAGNOSTIC_CODE(0x007f1387, nfs::memory::FillMmx_7f1387);
NFS_BIND_CODE(0x007f143b, nfs::memory::CopyStreamMmx_7f143b);
NFS_DIAGNOSTIC_CODE(0x007f143b, nfs::memory::CopyStreamMmx_7f143b);
NFS_BIND_CODE(0x007f15d1, nfs::memory::FillStreamMmx_7f15d1);
NFS_DIAGNOSTIC_CODE(0x007f15d1, nfs::memory::FillStreamMmx_7f15d1);
NFS_BIND_CODE(0x007f1685, nfs::memory::CopySse_7f1685);
NFS_DIAGNOSTIC_CODE(0x007f1685, nfs::memory::CopySse_7f1685);
NFS_BIND_CODE(0x007f1791, nfs::memory::FillSse_7f1791);
NFS_DIAGNOSTIC_CODE(0x007f1791, nfs::memory::FillSse_7f1791);
