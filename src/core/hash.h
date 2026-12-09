#pragma once

#include "core/original.h"
#include "core/target.h"

// Name hashing.
//
// The engine stores no textual attribute names — only a 32-bit hash of the
// string survives, and every lookup in Attrib goes through it. This is Jenkins
// lookup2 (Bob Jenkins' 1996 implementation) seeded with 0xABCDEF00.
//
// The real function name in the EA sources is unknown: there are no debug
// strings nearby, so the names here are descriptive.

namespace nfs {

// The initial value hardcoded into all of the original's wrappers.
inline constexpr unsigned kHashSeed = 0xABCDEF00u;

// 0x004517C0. Non-standard convention: buffer in ecx, initial value in eax,
// length on the stack, caller cleans up. Expressed via regparm(3): first
// argument in eax, second in edx, third in ecx, the rest on the stack. The
// original does not read the second argument — edx is a scratch register there.
unsigned NFS_REGPARM3 HashBufferSeeded(unsigned initial, unsigned unused_edx,
                                       const void* data, unsigned length);

// 0x004519D0. The length is taken up to the zero byte. An empty string and a
// null pointer both give 0, not the hash of an empty buffer.
unsigned HashString(const char* text);

// 0x005CC240. Distinct physical entry, including its register replies and
// replacement of the incoming stack word before the seeded hash tail.
unsigned HashString_5cc240(const char* text);

// 0x00451A00. The same for a buffer with an explicit length; zero length gives 0.
unsigned HashBuffer(const void* data, unsigned length);

// 0x004549B0. The hash of the name folded to lower case, which is how
// collection names are keyed: HashStringLower("DEFAULT") is the 0xEEC2271A
// that every class's fallback collection sits under.
//
// It differs from HashString in more than the folding. A null pointer is not
// checked for — the original reads through it and dies, and so does this. And
// the original folds into a 256-byte buffer on its stack without a bounds
// check, so a name of 256 characters or more overwrites its own return
// address; this stops at 255 and says so in the log instead. No name in the
// game comes near that, and a warning there means something new has appeared.
unsigned HashStringLower(const char* text);

// 0x005CC090. The same Jenkins core a second time, from another translation
// unit and with the registers assigned the other way about: the buffer arrives
// in eax and the initial value in edx, where 0x004517C0 has them swapped. ecx
// is scratch at entry — the golden ratio is loaded into it before anything
// reads it — so this shape is still expressible as regparm(3) with the third
// argument unused, the same trick the declaration above plays with edx.
//
// This entry uses the same mixing algorithm, but divides the length by twelve
// once, up front, with the usual reciprocal multiply at 0x005CC0AE, and counts
// the iterations down, rather than testing the remaining length each time. The
// physical entry keeps its own ECX/EDX replies and original per-use reads.
unsigned NFS_REGPARM3 HashBufferSwapped(const void* data, unsigned initial,
                                        unsigned unused_ecx, unsigned length);

// 0x005CC2A0. A buffer hash with the seed supplied by the caller — the only
// wrapper in the game that does not hardcode 0xABCDEF00. Ordinary cdecl.
// A null buffer and a zero length both give 0, as everywhere else.
unsigned HashBufferWithSeed(const void* data, unsigned length, unsigned initial);

// The two-word value a name gets turned into: the hash and one word the caller
// hands over untouched. What the second word is has not been established —
// nothing in the image calls these three directly, so there is no call site to
// read it off, and a guessed name would be worse than none.
struct HashedName {
    unsigned hash;        // +0x00
    unsigned unknown_04;  // +0x04
};

// 0x005CCC40, 0x005CCC90 and 0x005CCCE0 — three byte-identical copies, one per
// translation unit, none folded. thiscall, `ret 8`, returns `this` in eax.
// An empty or null name gives a zero hash rather than the hash of nothing, and
// the second word is stored either way.
HashedName* NFS_THISCALL HashedNameInit(HashedName* self, const char* text,
                                        unsigned extra);

}  // namespace nfs

// These raw callers keep the Attrib::StringToKey entry in original comparisons.
// The native operand is [attrib_hash] "i"(&::nfs::HashString).
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
#define NFS_ASM_CALL_ATTRIB_KEY_HASH "call %P[attrib_hash]\n\t"
#else
#define NFS_ASM_CALL_ATTRIB_KEY_HASH "call 4539968\n\t"
#endif
