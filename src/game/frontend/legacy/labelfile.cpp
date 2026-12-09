#include "game/frontend/text/fewidestring.h"
#include "game/memory/runtime_memory.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/frontend/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
bool NFS_FASTCALL NarrowCopy_5afd60(const short* source, char* destination);
bool NFS_THISCALL SetText_5b59c0(void* self, const char* name);
int NFS_REGPARM3 CompareFolded_5afc80(const char* narrow, unsigned , const short* wide);
int NFS_REGPARM3 CompareFolded_5afcf0(const char* narrow, unsigned , const short* wide);
void NFS_THISCALL AddLabel_5c0d00(void* self, const char* name, int index, void* text);
void NFS_THISCALL Reserve_5b6790(void* self, unsigned count);
}  // namespace nfs::frontend


// 0x005C0E20, 1217 bytes, thiscall over two stack words: `mov ebp,ecx` at
// 0x005C0E45 and `ret 0x8` at 0x005C12DE. The database knows no caller -- it
// is reached through a table -- and the answer is the byte in al: zero when a
// line could not be read or the file did not open with '[HEADER]', one at the
// end.
//
// The MSVC exception frame -- `push 0xffffffff; push 0x8744cb; mov eax,fs:0x0`
// and the state word at [esp+0x193C] (0x005C0E76) -- is not reproduced; this
// module is built with -fno-exceptions. The `call 0x007C94B0` at 0x005C0E3A is
// `_alloca_probe` with 0x1914 in eax, that is `sub esp,0x1914`, and not a call
// at all.
//
// The frame is what names the buffers. With F the esp that stands after the
// four register pushes, the locals are: F+0x13 a flag byte, F+0x14 the record
// index, F+0x18 the word 0x005AFEE0 writes through, F+0x1C an eight-byte text
// object (both its words are zeroed at 0x005C0E4F and 0x005C0E53 and its first
// word is freed at 0x005C12BB), F+0x24 a 0x100-byte narrow buffer, F+0x124 a
// 0x800-byte narrow buffer and F+0x924 a 0x1000-byte wide one that reaches the
// exception record at F+0x1924. Every `lea` in the body lands in one of those,
// which is where the sizes below come from.
//
// The body reads a text file line by line through 0x005AFEE0 -- thiscall,
// `ret 0x10`, four words: the wide line, the first argument, the address of
// the F+0x18 word and the second argument -- and fills the object's records.
//
// It opens by insisting on '[HEADER]' (0x005AFC80, which takes the narrow
// string in eax and the wide one in ecx) and then reads on until a line folds
// equal to 'Languages' (0x005AFCF0, the same shape). The line after that is
// narrowed by 0x005AFD60 and read for a count: the scan starts at the tenth
// byte and walks to the first digit or to the end (0x005C0EE2..0x005C0F06),
// and the digits are gathered by the usual `ecx*10 + c - '0'`
// (0x005C0F2D..0x005C0F31). That count goes to 0x005B6790.
//
// Then one line per language, self+0x0 of them, the bound re-read at the
// bottom of every turn (0x005C0FE0). A line that will not read is skipped. The
// wide line is narrowed by hand here rather than by 0x005AFD60, and the hand
// copy refuses: a unit outside -0x80..0x7F (the signed 16-bit tests at
// 0x005C0FA0 and 0x005C0FA6) abandons the whole line. The narrowed text goes
// to 0x005B59C0 on the n-th entry of the list at self+0xC -- and the walk of
// that list can end on null, in which case the original calls anyway
// (0x005C0FC3 writes the terminator and jumps straight to the call).
//
// After that comes the record loop, which runs while 0x005AFEE0 keeps
// answering non-zero (the byte kept at F+0x13, tested at 0x005C12A9). An empty
// line does nothing. Otherwise the line is matched against five tags, and the
// tail of the line -- the wide buffer stepped past the tag and its terminator,
// which is why the offsets are +8, +11, +10, +8 and +11 units -- is split out
// by 0x005AFDA0:
//
//   '[LABEL]' takes the value into the small buffer, builds the text object
//     through 0x0057E8C0 and 0x005C0D00, hashes the value with the
//     uppercasing `key * 0x21 + c` written out inline (0x005C1086..0x005C109E,
//     starting from -1) and looks that key up among the self+0x18 records at
//     self+0x24, stride 0x1C, key at +0x14. Not found is -1, and -1 is what
//     the offsets below are then multiplied by.
//   '[PLATFORM]' and '[COMMENT]' replace the record's +0x4 and +0x8: free the
//     old, zero the slot, measure, allocate and copy. The measure and the copy
//     are byte loops in the original and no calls, so they are TextLength and
//     a byte loop here; written plainly, GCC folds them into `strlen` and
//     `strcpy`.
//   '[FLAGS]' hands the record's +0xC to 0x005B66C0, which is the same
//     free-measure-allocate-copy with the source in esi and the slot in edi.
//   '[MAX_SIZE]' splits the value out and does nothing else with it.
//
// The record array's base at self+0x24 is read afresh inside every branch,
// after the call that branch makes, exactly where the original reads it -- it
// is not hoisted above the calls.
//
// One test of the original is left out: at 0x005C0F0F the digit cursor is
// compared against zero before the number is gathered, and that cursor is an
// address inside the frame, so it can never be null.
//
// Anything else is looked for among the same self+0xC list by name: the name
// at each entry's +0xC is folded against the wide line one unit in, and on a
// match the wide line three units past the name is handed to 0x005BCD20 and
// the result to 0x005BCCD0 on the entry's eight-byte slot inside the array at
// the record's +0x18.

namespace nfs::frontend {
namespace {


// The original pushes the address of its own string in .rdata; a literal of
// ours would put a second copy in the module, and a string edited in the image
// would then never reach us.
const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x005AFEE0: read one line. thiscall, `ret 0x10`. Still the game's own.
using ReadLineFn = char NFS_THISCALL(void* self, short* line, void* source,
                                     void** held, void* context);

// 0x005AFC80 and 0x005AFCF0: fold a narrow string against a wide one. The
// narrow one arrives in eax and the wide one in ecx, which is regparm(3) with
// the middle argument unused. Replaced by nfs::frontend::CompareFolded_5afc80
// and CompareFolded_5afcf0, hence CodeAt.
using CompareFn = int NFS_REGPARM3(const char* narrow, unsigned,
                                   const short* wide);

// 0x005AFD60: narrow a wide string. fastcall -- source in ecx, destination in
// edx. Replaced by nfs::frontend::NarrowCopy_5afd60, hence CodeAt.
using NarrowFn = bool NFS_FASTCALL(const short* source, char* destination);

// 0x005B6790: reserve `count` records. thiscall, `ret 0x4`. Replaced by
// nfs::frontend::Reserve_5b6790, hence CodeAt.
using ReserveFn = void NFS_THISCALL(void* self, unsigned count);

// 0x005B59C0: give an entry its text. thiscall, `ret 0x4`. Replaced by
// nfs::frontend::SetText_5b59c0, hence CodeAt.
using SetTextFn = bool NFS_THISCALL(void* self, const char* text);

// 0x005AFDA0: split the value out of a line. thiscall, `ret 0x8`. Still the
// game's own.
using SplitFn = void NFS_THISCALL(void* self, char* destination,
                                  const short* tail);

// 0x005C0D00: thiscall, `ret 0xC`. Still the game's own.
using TakeValueFn = void NFS_THISCALL(void* self, const char* value, int mode,
                                      void* text);

// 0x00652AD0 and 0x00652B10: the allocator and the free relay, cdecl, one
// word. Both ours, hence CodeAt.

// 0x005B66C0: free what the slot holds and put a copy of the source there.
// The source arrives in esi and the slot in edi, and nothing on the stack.
NFS_PASS_ESI_EDI_CDECL_R(0, void, ReplaceText_5b66c0,
                         (const char* /*source*/, void** /*slot*/),
                         0x005b66c0u)

// The original's copy is a byte loop and makes no call; written plainly it
// becomes `strcpy`, which is not next to the game. The barrier is the same one
// TextLength uses and emits nothing.
inline void TextCopy(char* destination, const char* source) {
    const char* from = source;
    char* to = destination;
    for (;;) {
        from = ::nfs::Opaque(from);
        to = ::nfs::Opaque(to);
        const char one = *from;
        *to = one;
        ++from;
        ++to;
        if (one == '\0') {
            break;
        }
    }
}

constexpr unsigned kSmallBytes = 0x100u;
constexpr unsigned kNarrowBytes = 0x800u;
constexpr unsigned kWideUnits = 0x800u;

}  // namespace

bool NFS_THISCALL ParseLabelFile_5c0e20(void* self, void* source,
                                        void* context) {
    void* text[2] = {nullptr, nullptr};
    void* held = nullptr;
    int record = 0;

    char small[kSmallBytes];
    char narrow[kNarrowBytes];
    short wide[kWideUnits];

    ReadLineFn* const readLine = ::nfs::CodeAt<ReadLineFn>(0x005afee0u);
    CompareFn* const foldFirst = ::nfs::Named<CompareFn>(&::nfs::frontend::CompareFolded_5afc80);
    CompareFn* const fold = ::nfs::Named<CompareFn>(&::nfs::frontend::CompareFolded_5afcf0);
    SplitFn* const split = ::nfs::CodeAt<SplitFn>(0x005afda0u);

    if (readLine(self, wide, source, &held, context) == 0) {
        return false;
    }
    if (foldFirst(Text(NFS_AT(rdata_008A2DE0)), 0u, wide) != 0) {  // "[HEADER]"
        return false;
    }

    for (;;) {
        if (readLine(self, wide, source, &held, context) == 0) {
            return false;
        }
        if (fold(Text(NFS_AT(rdata_008A2F78)), 0u, wide) == 0) {  // "Languages"
            break;
        }
    }

    ::nfs::Named<NarrowFn>(&::nfs::frontend::NarrowCopy_5afd60)(wide, narrow);

    // From the tenth byte to the first digit, or to the end of the text.
    unsigned index = 9u;
    char scanned = narrow[9];
    if (scanned != '\0') {
        while (!(scanned >= '0' && scanned <= '9')) {
            scanned = narrow[index + 1u];
            ++index;
            if (scanned == '\0') {
                break;
            }
        }
    }

    int counted = 0;
    for (const char* digit = narrow + index;; ++digit) {
        const char one = *digit;
        if (one == '\0' || one < '0' || one > '9') {
            break;
        }
        counted = counted * 10 + static_cast<int>(one) - 0x30;
    }

    ::nfs::Named<ReserveFn>(&::nfs::frontend::Reserve_5b6790)(self, static_cast<unsigned>(counted));

    for (unsigned language = 0u; language < At<unsigned>(self, 0x0);
         ++language) {
        if (readLine(self, wide, source, &held, context) == 0) {
            continue;
        }

        char* out = narrow;
        if (wide[0] != 0) {
            const short* in = wide;
            short unit = *in;
            bool refused = false;
            for (;;) {
                if (unit < -0x80 || unit > 0x7f) {
                    refused = true;
                    break;
                }
                *out = static_cast<char>(*in);
                ++in;
                unit = *in;
                ++out;
                if (unit == 0) {
                    break;
                }
            }
            if (refused) {
                continue;
            }
        }
        *out = '\0';

        void* entry = At<void*>(self, 0xc);
        if (entry != nullptr) {
            unsigned seen = 0u;
            while (seen != language) {
                entry = At<void*>(entry, 0x4);
                ++seen;
                if (entry == nullptr) {
                    break;
                }
            }
        }
        ::nfs::Named<SetTextFn>(&::nfs::frontend::SetText_5b59c0)(entry, narrow);
    }

    for (;;) {
        wide[8] = 0;
        const char more = readLine(self, wide, source, &held, context);

        if (wide[0] != 0) {
            if (fold(Text(NFS_AT(rdata_008A2F70)), 0u, wide) == 0) {  // "[LABEL]"
                split(self, small, wide + 8);
                reinterpret_cast<::nfs::frontend::FEWideString*>(text)->AssignNarrow(nullptr);
                ::nfs::Named<TakeValueFn>(&::nfs::frontend::AddLabel_5c0d00)(self, small, 0,
                                                            text);

                unsigned key = 0xffffffffu;
                const signed char* letter =
                    reinterpret_cast<const signed char*>(small);
                signed char one = *letter;
                while (one != 0) {
                    key *= 0x21u;
                    if (one >= 0x61 && one <= 0x7a) {
                        one = static_cast<signed char>(one + 0xe0);
                    }
                    key += static_cast<unsigned char>(one);
                    one = letter[1];
                    ++letter;
                }

                int found = -1;
                const unsigned total = At<unsigned>(self, 0x18);
                if (total != 0u) {
                    unsigned char* cell =
                        static_cast<unsigned char*>(At<void*>(self, 0x24)) +
                        0x14;
                    unsigned at = 0u;
                    for (;;) {
                        if (At<unsigned>(cell, 0x0) == key) {
                            found = static_cast<int>(at);
                            break;
                        }
                        ++at;
                        cell += 0x1c;
                        if (at >= total) {
                            break;
                        }
                    }
                }
                record = found;
            } else if (fold(Text(NFS_AT(rdata_008A2F64)), 0u, wide) == 0) {
                split(self, narrow, wide + 11);
                void** const slot = reinterpret_cast<void**>(
                    static_cast<unsigned char*>(At<void*>(self, 0x24)) +
                    record * 0x1c + 0x4);
                ::nfs::memory::runtime::Release(*slot);
                *slot = nullptr;
                *slot = ::nfs::memory::runtime::Allocate(
                    ::nfs::TextLength(narrow) + 1u);
                TextCopy(static_cast<char*>(*slot), narrow);
            } else if (fold(Text(NFS_AT(rdata_008A2F58)), 0u, wide) == 0) {  // "[COMMENT]"
                split(self, narrow, wide + 10);
                void** const slot = reinterpret_cast<void**>(
                    static_cast<unsigned char*>(At<void*>(self, 0x24)) +
                    record * 0x1c + 0x8);
                ::nfs::memory::runtime::Release(*slot);
                *slot = nullptr;
                *slot = ::nfs::memory::runtime::Allocate(
                    ::nfs::TextLength(narrow) + 1u);
                TextCopy(static_cast<char*>(*slot), narrow);
            } else if (fold(Text(NFS_AT(rdata_008A2F50)), 0u, wide) == 0) {  // "[FLAGS]"
                split(self, narrow, wide + 8);
                ReplaceText_5b66c0(
                    narrow,
                    reinterpret_cast<void**>(
                        static_cast<unsigned char*>(At<void*>(self, 0x24)) +
                        record * 0x1c + 0xc));
            } else if (fold(Text(NFS_AT(rdata_008A2F44)), 0u, wide) == 0) {
                split(self, narrow, wide + 11);
            } else {
                void* entry = At<void*>(self, 0xc);
                unsigned place = 0u;
                while (entry != nullptr) {
                    const char* const name = At<const char*>(entry, 0xc);
                    if (fold(name, 0u, wide + 1) == 0) {
                        reinterpret_cast<::nfs::frontend::FEWideString*>(text)->AssignWide(
                            reinterpret_cast<const unsigned short*>(
                                wide + 3 + ::nfs::TextLength(name)));
                        void* const table = At<void*>(
                            static_cast<unsigned char*>(
                                At<void*>(self, 0x24)) +
                                record * 0x1c,
                            0x18);
                        reinterpret_cast<::nfs::frontend::FEWideString*>(
                            static_cast<unsigned char*>(table) + place * 8u)->AssignHolder(
                                reinterpret_cast<const unsigned short* const*>(text));
                        break;
                    }
                    entry = At<void*>(entry, 0x4);
                    ++place;
                }
            }
        }

        if (more == 0) {
            break;
        }
    }

    if (text[0] != nullptr) {
        ::nfs::memory::runtime::Release(text[0]);
    }
    return true;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005c0e20, nfs::frontend::ParseLabelFile_5c0e20);
NFS_DIAGNOSTIC_CODE(0x005c0e20, nfs::frontend::ParseLabelFile_5c0e20);
