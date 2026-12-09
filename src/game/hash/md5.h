#pragma once

#include "core/original.h"

// MD5, RFC 1321, unmodified.
//
// That it is MD5 is not read off a string — there is no such string in the
// image. It was proved from the transform at 0x00650410, which MSVC unrolled
// into 798 instructions with a single branch: all sixty-four round constants
// appear in order and equal floor(|sin(i+1)| * 2^32); the shift schedule is
// 7/12/17/22, 5/9/14/20, 4/11/16/23, 6/10/15/21 in order; the message-word
// index of every round matches k, 5k+1, 3k+5, 7k mod 16; and the four round
// functions are the RFC's F, G, H and I. Nothing is changed, which is why the
// host test can hold it against the RFC's own vectors.
//
// The context is a class with thiscall entry points. Its first four bytes are
// never touched by any of the five functions here — most likely a vtable
// pointer put there by a constructor that is not in this cluster. The separate
// unwind operation below restores that word without touching the digest state.

namespace nfs::hash {

struct Md5 {
    unsigned      unknown_00;   // +0x00  restored only by unwind cleanup
    unsigned      length;       // +0x04  bytes fed so far
    unsigned      state[4];     // +0x08  A, B, C, D
    unsigned char block[64];    // +0x18  the partial block
    unsigned char finished;     // +0x58  a digest is present
    unsigned char digest[16];   // +0x59
    char          text[33];     // +0x69  the digest in lower-case hex, NUL-ended
};
static_assert(sizeof(Md5) == 0x8c, "");

// 0x0056D360. Restore the dispatch word during native exception cleanup.
void NFS_THISCALL Md5ResetDispatch(Md5* self);

// 0x00650410. One 64-byte block into the state.
void NFS_THISCALL Md5Transform(Md5* self);

// 0x0065B6E0. Feed bytes. A negative length means the data is a C string and
// its length is to be measured. Feeding after a digest was taken starts over.
void NFS_THISCALL Md5Update(Md5* self, const char* data, int length);

// 0x00650CB0. Pad, absorb the length, run the last transform, and write out
// both the sixteen bytes and their hex text.
void NFS_THISCALL Md5Finish(Md5* self);

// 0x0065B760 / 0x0065B790. The digest and its text, finishing first if needed.
// Both answer null if nothing was ever fed.
const unsigned char* NFS_THISCALL Md5Digest(Md5* self);
const char* NFS_THISCALL Md5DigestText(Md5* self);

}  // namespace nfs::hash
