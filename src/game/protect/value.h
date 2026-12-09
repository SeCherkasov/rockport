#pragma once

// The pair of transforms the game runs every protected integer through.
//
// A protected integer is never held in the clear: it is kept mangled, and
// every arithmetic operation on one unmangles both operands, does the
// arithmetic, and mangles the answer again. The two directions are these, and
// they are exact inverses of each other — which is the only property the code
// around them relies on, and the one tests/protect_test.cpp checks.
//
// Both are cdecl and both are handed the same key block. What the key block is
// built from is not settled here; the two functions read nine dwords of it and
// nothing else, and the arithmetic never leaves those nine.
//
// The mask splits every value in two. One transform rewrites the bits inside
// the mask as a function of the bits outside it, and the other does the
// mirror image. Each of the two is therefore its own inverse: rewriting the
// inside twice from an outside that never changed puts the inside back. The
// two directions differ only in which half goes first — which is why they undo
// each other, and why neither needs a division or a table to be reversible.
//
// The original carries five dead stores to eax at the top of each of these and
// five more at the bottom, one of which is the address of the function itself.
// They are a watermark, not code: eax is saved and restored around them and
// nothing reads what they write. They are not reproduced, and the fact that
// every one of the fifty-six copies stamps its own address is what shows the
// copies are otherwise identical.

namespace nfs::protect {

// The key block, from the first field these two read. What lies before +0x14
// is untouched by them and is left unnamed.
struct Keys {
    unsigned unknown_00[5];
    unsigned mask;      // +0x14
    unsigned mul_18;    // +0x18
    unsigned add_1c;    // +0x1c
    unsigned mul_20;    // +0x20
    unsigned add_24;    // +0x24
    unsigned add_28;    // +0x28
    unsigned mul_2c;    // +0x2c
    unsigned add_30;    // +0x30
    unsigned mul_34;    // +0x34
};

unsigned Encode(const Keys* keys, unsigned value);
unsigned Decode(const Keys* keys, unsigned value);

}  // namespace nfs::protect
