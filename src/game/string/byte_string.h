#pragma once

namespace nfs::str::bytes {
// Null-terminated byte strings used by the file and runtime services. Callers
// supply valid pointers and enough output storage; these functions allocate
// nothing. Copy retains the aligned word reads and stores of the data ABI.
char* Copy(char* destination, const char* source);
char* Append(char* destination, const char* source);
unsigned Length(const char* text);
// Returns at most limit; limit zero reads neither the text nor a terminator.
unsigned LengthBounded(const char* text, unsigned limit);
// Comparisons return -1, 0 or 1 by unsigned byte order.
int Compare(const char* left, const char* right);
// Measure the left span first, including its terminator when it fits.
int ComparePrefix(const char* left, const char* right, unsigned count);
int CompareAsciiNoCase(const char* first, const char* second);
int CompareAsciiNoCasePrefix(const char* first, const char* second, unsigned count);
// Find accepts the terminator; bounded append writes a final terminator unless count is zero.
char* Find(const char* text, int character);
// First complete match, or null; an empty pattern returns text unchanged.
// Both pointers designate null-terminated strings; no null-pointer extension.
const char* FindSubstring(const char* text, const char* pattern);
// Copy at most count bytes, padding the remaining output with zeros.
// A full copy need not terminate; zero count leaves both pointers untouched.
char* CopyPadded(char* destination, const char* source, unsigned count);
// Native fixed buffer copy: copy/pad all size bytes, then zero the last byte.
// Returns destination; callers supply a nonzero size.
char* CopyPaddedTerminated(char* destination, const char* source, unsigned size);
// Copy through the first null or capacity - 1 bytes, then terminate. Returns
// the number of copied bytes. Non-positive capacity leaves both pointers untouched.
int CopyTerminated(char* destination, int capacity, const char* source);
char* AppendBounded(char* destination, const char* source, unsigned count);
// Returns the first non-terminator byte present in set, or null.
const char* FindAny(const char* text, const char* set);
unsigned SpanUntilAny(const char* text, const char* set);
}  // namespace nfs::str::bytes
