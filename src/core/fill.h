#pragma once

#include "core/opaque.h"

// Block fill and block copy, written as the original wrote them.
//
// MSVC 7.1 expanded a fixed-size fill or copy inline, as `rep stosd` or
// `rep movsd`. A plain loop does not survive `-O3`: GCC recognises the shape
// and hands it to `memset`/`memcpy`, which in this module are import thunks
// into msvcrt.dll. That resolves and runs — the module already imports thirty
// symbols from there for its own log — so it is not a defect of behaviour.
// It is a defect of shape, and `make calls` counts it: where the original
// makes no call at all, we make one.
//
// The asm below cannot be recognised and replaced, so the shape stays. It is
// the same two bytes the original has (`f3 ab` and `f3 a5`), and the same
// three registers: eax, ecx, edi for the fill, plus esi for the copy. GCC
// saves and restores edi and esi around it on its own.
//
// Counts are in dwords, matching the operand of the original's `rep`. The
// byte forms are for the few places where the original counts bytes.

namespace nfs {

inline void FillWords(void* destination, unsigned value, unsigned count) {
    __asm__ __volatile__("rep stosl"
                         : "+D"(destination), "+c"(count)
                         : "a"(value)
                         : "memory");
}

inline void ZeroWordsBlock(void* destination, unsigned count) {
    FillWords(destination, 0u, count);
}

inline void CopyWords(void* destination, const void* source, unsigned count) {
    __asm__ __volatile__("rep movsl"
                         : "+D"(destination), "+S"(source), "+c"(count)
                         :
                         : "memory");
}

inline void FillBytes(void* destination, unsigned char value, unsigned count) {
    __asm__ __volatile__("rep stosb"
                         : "+D"(destination), "+c"(count)
                         : "a"(value)
                         : "memory");
}

inline void CopyBytes(void* destination, const void* source, unsigned count) {
    __asm__ __volatile__("rep movsb"
                         : "+D"(destination), "+S"(source), "+c"(count)
                         :
                         : "memory");
}

// The two forms MSVC 7.1 expanded a byte-counted fill and copy into: a dword
// run over count/4, then a byte tail over count&3, with edi and esi carried
// from the first run into the second. The byte tail of the fill writes al, so
// a value whose four bytes are not the same would land differently there --
// every site the original has fills with zero.

inline void FillBlock(void* destination, unsigned value, unsigned bytes) {
    unsigned words = bytes >> 2;
    unsigned tail = bytes & 3u;
    __asm__ __volatile__("rep stosl"
                         : "+D"(destination), "+c"(words)
                         : "a"(value)
                         : "memory");
    __asm__ __volatile__("rep stosb"
                         : "+D"(destination), "+c"(tail)
                         : "a"(value)
                         : "memory");
}

inline void CopyBlock(void* destination, const void* source, unsigned bytes) {
    unsigned words = bytes >> 2;
    unsigned tail = bytes & 3u;
    __asm__ __volatile__("rep movsl"
                         : "+D"(destination), "+S"(source), "+c"(words)
                         :
                         : "memory");
    __asm__ __volatile__("rep movsb"
                         : "+D"(destination), "+S"(source), "+c"(tail)
                         :
                         : "memory");
}

// The length of a C string, in the shape MSVC 7.1 expanded it inline: a walk
// one byte at a time, and the length taken as the difference of two cursors.
//
// This is the same class of defect as the fills above, with the same cause and
// a different cure. A plain `while (*p) ++p;` at -O3 becomes a call to the
// runtime's `strlen`, where the original makes no call at all; but `strlen`
// has no `rep` form to imitate, so the shape is held by making the compiler
// forget the cursor on every turn. The barrier emits nothing: what comes out
// is `mov cl,[eax]; inc eax; test cl,cl; jne`, byte for byte the loop at
// 0x00452303.
//
// The original tests the first byte separately, before the walk, so its walk
// is a do-while. That test is written out at each of the three sites, where
// what it decides differs; here the loop is the plain one.

inline unsigned TextLength(const char* text) {
    const char* cursor = text;
    for (;;) {
        cursor = ::nfs::Opaque(cursor);
        if (*cursor == '\0') {
            break;
        }
        ++cursor;
    }
    return static_cast<unsigned>(cursor - text);
}

// A byte-for-byte string copy, held in shape by the same barrier as TextLength
// above. `while ((*dst++ = *src++) != 0) {}` at -O3 becomes a call to the
// runtime's `strcpy`, where the original walks the bytes itself and makes no
// call; forgetting both cursors on every turn leaves `mov al,[edx]; mov [ecx],
// al; inc edx; inc ecx; test al,al; jne`, which is the loop the original has.
//
// The terminator is copied, as it is there, and the answer is the destination,
// as `strcpy` gives it -- callers that want the end of the text walk it again.
inline char* CopyText(char* destination, const char* source) {
    char* out = destination;
    const char* in = source;
    for (;;) {
        out = ::nfs::Opaque(out);
        in = ::nfs::Opaque(in);
        const char byte = *in;
        *out = byte;
        if (byte == '\0') {
            break;
        }
        ++out;
        ++in;
    }
    return destination;
}

}  // namespace nfs
