#pragma once

namespace nfs::containers {
// Signed word distance from last to first, using the native wrapped byte delta.
int WordDistance(const void* first, const void* last);
// Copy four-byte values forward, preserving the per-element null guard.
unsigned* CopyWords(unsigned* first, unsigned* last, unsigned* destination);
// Fill raw words forward, loading the value only for a non-null destination.
unsigned* FillWords(unsigned* destination, unsigned count, const unsigned* value);
// Fill a raw range, reading the source value again for each destination word.
unsigned* FillWordRange(unsigned* first, unsigned* last, const unsigned* value);
// Move a raw word span to destination and return its resulting end.
// Byte count uses the signed 32-bit address difference rounded down to a word.
void* MoveWordsForward(const void* first, const void* last, void* destination)
    __attribute__((force_align_arg_pointer));
// Copy a raw word span so that its final byte precedes destinationEnd.
void* MoveWordsBackward(const unsigned* first, const unsigned* last,
                        unsigned char* destinationEnd);
// Copy the range while excluding the current value at excludedValue.
// The value is reloaded after each destination publication, including aliases.
unsigned* CopyWordsExcept(const unsigned* first, const unsigned* last,
                          unsigned* destination, const unsigned* excludedValue);
// Return the first matching word or last; an empty range does not read value.
// The nonempty range snapshots the complete value before its first element.
unsigned* FindWord(unsigned* first, unsigned* last, const unsigned* value);
// Find the first matching word, then compact the tail in place.
unsigned* RemoveWords(unsigned* first, unsigned* last, const unsigned* value);
}  // namespace nfs::containers
