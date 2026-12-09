#pragma once

// The game's own string library, in the 0x00460BF0..0x004611C0 block. It is
// not the CRT: every one of these is a hand-written loop, and several differ
// from the standard function they resemble in ways that matter.
//
// Nothing here allocates, and nothing here is generic. Where the original
// checks a pointer for null it is written out; where it does not, ours does
// not either, and a null argument faults in the same place it always did.

namespace nfs::str {

// Parses the game integer syntax, returning fallback for a null input.
int ParseInt(const char* text, int fallback);

// h = h * 33 + (unsigned char)c, seeded with 0xFFFFFFFF. The two entry points
// are the same loop; the second takes the seed instead of assuming it, which
// is what lets a caller hash a name in pieces.
unsigned Hash(const char* text);
unsigned HashSeeded(const char* text, unsigned seed);

// 0x00460BC0. The same recurrence as Hash, with two differences that decide
// what it is for: 'a'..'z' is folded to upper case before it is added, and the
// byte is widened SIGNED, so anything above 0x7F contributes a negative
// number. Hash widens unsigned (`movzx` at 0x00460C03 against `movsx` at
// 0x00460BE0) — the two disagree on every high byte, and they are not
// interchangeable.
//
// The fold covers only 'a'..'z', and does it with `and 0x5F` inside a range
// test. Digits, spaces and brackets pass through untouched; without the range
// test '2' would become 0x12.
//
// An empty string hashes to 0xFFFFFFFF — the seed, untouched. The input layer
// leans on that: with no gamepad attached it hashes the empty string at
// 0x00890978 and matches no device.
//
// Defined inline so a host test can reach it without the module's logging.
// tests/padhash_test.cpp holds it against eleven DirectInput product names and
// the constants the original compares them with.
inline unsigned HashUpper(const char* text) {
    unsigned hash = 0xFFFFFFFFu;
    for (const char* p = text; *p != '\0'; ++p) {
        hash *= 0x21u;
        int c = static_cast<signed char>(*p);
        if (c >= 'a' && c <= 'z') {
            c &= 0x5F;
        }
        hash += static_cast<unsigned>(c);
    }
    return hash;
}


unsigned HashUpperUnsigned(const char* text);

// 0x004647C0, in format.cpp: EA's bSPrintf, a sprintf over the va_list form
// at 0x004643D0 (bVSPrintf).
int Format(char* destination, const char* format, ...);

// 0x004643D0. Shared variadic-list formatter plus its original timing and
// call-count accounting.
int VSPrintf(char* destination, const char* format, void* arguments);

// Compatibility entry whose size word is ignored by the original formatter.
int FormatIgnoringSize(char* destination, int size, const char* format, ...);

unsigned Length(const char* text);

char* Copy(char* dst, const char* src);
char* CopyN(char* dst, const char* src, unsigned count);
char* CopyBounded(char* dst, const char* src, int size);
char* Concat(char* dst, const char* head, const char* tail);

int Compare(const char* left, const char* right);
int CompareN(const char* left, const char* right, int count);
int CompareNoCase(const char* left, const char* right);
int CompareNoCaseN(const char* first, const char* second, int limit);

char* FindChar(char* text, int ch);
char* ToUpper(char* text);

// 0x00460F80. EA's bStrToLong: hex when the text opens with "0x", decimal
// otherwise. No end pointer and no overflow check.
int ToLong(const char* text);

short* WidenCopy(short* dst, const char* src);
void WidenCopyN(short* out, const char* text, unsigned count);

// The wide half of the file: the same walks over uint16 rather than char.
unsigned WideLength(const unsigned short* text);

}  // namespace nfs::str

namespace nfs::string {

// Shared console/debug output sink and its byte-oriented writers.
unsigned SetDebugTextHandlerAddress(unsigned handler);
void ReportDebugText_45cc70(unsigned level, void* text);
void _stuff_str(void* sink, const unsigned char* text, int count,
                int* position);

}  // namespace nfs::string
