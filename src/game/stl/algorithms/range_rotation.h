#pragma once

namespace nfs::stl {
// Raw element records; these describe the existing rotation widths only.
struct RotationPair { unsigned value[2]; };
struct RotationBlock { unsigned value[6]; };
static_assert(sizeof(RotationPair) == 8);
static_assert(sizeof(RotationBlock) == 24);

// Mutation-only kernel clients discard the native EAX residue. The original
// five-word overload calls read only first/middle/last; both tag words are unused.
void RotateWords(void* first, void* middle, void* last);
void RotatePairs(void* first, void* middle, void* last);

// The empty wrapper returns the middle address bits; nonempty rotation returns
// its kernel's complete raw word: signed GCD on a no-work path, zero after cycles.
unsigned RotateWordRange(unsigned* first, unsigned* middle, unsigned* last)
    __attribute__((force_align_arg_pointer));
unsigned RotatePairRange(RotationPair* first, RotationPair* middle, RotationPair* last)
    __attribute__((force_align_arg_pointer));
unsigned RotateBlockRange(RotationBlock* first, RotationBlock* middle, RotationBlock* last)
    __attribute__((force_align_arg_pointer));
}  // namespace nfs::stl
