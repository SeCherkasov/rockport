#include "core/original_data/shared/text_tokens.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend



// 0x005BABD0, 1680 bytes, thiscall, `ret 0x8` at 0x005BB25D -- `this` in ecx
// (`mov esi,ecx` at 0x005BABE6, parked at [esp+0x38] and read back at
// 0x005BAD3B) and two stack words: a narrow buffer and its size. The database
// knows no caller; the object is reached through a table.
//
// It is the writing half of `nfs::frontend::ParseLabelFile_5c0e20`: the same
// object printed back out in the same '[HEADER]' form the parser insists on,
// and the answer in eax is how many bytes the text would take -- which is the
// running position at every exit, and is what the buffer's own size is
// measured against.
//
// The frame is `sub esp,0x820`. With E the esp that stood at entry, the sink
// the header half hands round is the three words at E-0x820 -- the buffer at
// E-0x820, its size at E-0x81C and the position at E-0x818, written at
// 0x005BABFD, 0x005BAC01 and 0x005BAC05 -- and the 0x800 bytes from E-0x800
// are a scratch line. E-0x804 holds `this` and E-0x814, E-0x810, E-0x80C and
// E-0x808 the cursors of the two loops.
//
// The header is six calls in a chain, and each one answers the sink so that
// the next takes it: '[HEADER]', 'Major version: 3', 'Minor version: 3',
// 'Build number: 22' and 'Languages: ', with the newline at 0x00894304 after
// each -- twice after the build number (0x005BAC5E and 0x005BAC63) -- and the
// count at self+0x00 printed in decimal between the last two. 0x005B6CC0 and
// 0x005B6D50 are both ours (nfs::frontend::AppendText_5b6cc0 and
// AppendDecimal_5b6d50), hence CodeAt.
//
// From 0x005BACC3 the appends are inlined instead, and there are three shapes
// of them. Each writes only if the buffer is there and the position plus what
// is to be written is strictly below the size, and each moves the position on
// whether it wrote or not -- which is what makes the answer a measurement:
//
//   a string   0x005BACC7: `mov dl,[ecx]; inc ecx; test dl,dl; jne` for the
//              length and `rep movsd`+`rep movsb` for the copy, so TextLength
//              and CopyBlock here; a null pointer and an empty string move
//              nothing at all, the position included.
//   one byte   0x005BAD0F: the byte is read out of .rdata at the point of use.
//   a literal  0x005BAD89: two dwords for the eight-byte tags, dword-dword-
//              word-byte for the eleven-byte ones, dword-dword-word for
//              '[COMMENT] ', and a bare word for '] '. The lengths are the
//              tags without their terminators.
//
// The language names come first, the list at self+0x0C walked by its +0x04
// with the name at +0x0C (0x005BACC7..0x005BAD39), one per line.
//
// Then self+0x18 records of 0x1C bytes from self+0x24 (0x005BAD3F,
// 0x005BB23F), each printed as five tagged lines --
//
//   '[LABEL] '     +0x00     '[MAX_SIZE] '  +0x10     '[FLAGS] '  +0x0C
//   '[PLATFORM] '  +0x04     '[COMMENT] '   +0x08
//
// -- and then one line per language again, self+0x00 of them with the bound
// re-read at the bottom of every turn (0x005BB220). Each of those is the
// language's name in brackets, '] ', and the record's value for that language:
// the first word of the eight-byte slot at index j of the array at the
// record's +0x18 (0x005BB0F7), split out into the scratch line by 0x005AFDA0
// -- thiscall, `ret 0x8`, still the game's own, and `this` is handed to it at
// 0x005BB100 although the body never reads ecx.
//
// The walk of the name list is not bounded by the list: it runs self+0x00
// times and steps the node afterwards, so a list shorter than the count reads
// through a null. That is what the original does and it is transcribed.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// The three words the header half hands round, laid out as the original lays
// them out at E-0x820.
struct Sink {
    unsigned char* buffer;
    unsigned size;
    unsigned position;
};

// 0x005B6CC0: append a C string without its terminator and answer the sink.
// cdecl, bare `ret`. Replaced by nfs::frontend::AppendText_5b6cc0, hence
// CodeAt.
using AppendTextFn = Sink*(Sink* sink, const char* text);

// 0x005B6D50: the same for a decimal number. cdecl, bare `ret`. Replaced by
// nfs::frontend::AppendDecimal_5b6d50, hence CodeAt.
using AppendDecimalFn = Sink*(Sink* sink, unsigned value);

// 0x005AFDA0: the wide value at the tail written out narrow, with anything
// outside the printable range spelled between backslashes. thiscall,
// `ret 0x8`. Still the game's own.
using SplitFn = void NFS_THISCALL(void* self, char* destination,
                                  const short* source);

const char* Text(unsigned address) {
    return ::nfs::OpaqueAt<const char>(address);
}

// 0x00894304, the newline; 0x008A2D58, the opening bracket.
constexpr auto kNewline = NFS_DATA_LOCATION(lineFeedToken);
constexpr auto kOpenBracket = NFS_DATA_LOCATION(rdata_008A2D58);
constexpr auto kCloseBracket = NFS_DATA_LOCATION(rdata_008A2D54);

void PutByte(Sink& sink, unsigned address) {
    if (sink.buffer != nullptr && sink.position + 1u < sink.size) {
        sink.buffer[sink.position] =
            static_cast<unsigned char>(*Text(address));
    }
    sink.position += 1u;
}

void PutTwo(Sink& sink, unsigned address) {
    if (sink.buffer != nullptr && sink.position + 2u < sink.size) {
        unsigned char* const to = sink.buffer + sink.position;
        const unsigned char* const from =
            ::nfs::OpaqueAt<const unsigned char>(address);
        __builtin_memcpy(to, from, 2);
    }
    sink.position += 2u;
}

void PutEight(Sink& sink, unsigned address) {
    if (sink.buffer != nullptr && sink.position + 8u < sink.size) {
        unsigned char* const to = sink.buffer + sink.position;
        const unsigned char* const from =
            ::nfs::OpaqueAt<const unsigned char>(address);
        __builtin_memcpy(to, from, 4);
        __builtin_memcpy(to + 4, from + 4, 4);
    }
    sink.position += 8u;
}

void PutTen(Sink& sink, unsigned address) {
    if (sink.buffer != nullptr && sink.position + 10u < sink.size) {
        unsigned char* const to = sink.buffer + sink.position;
        const unsigned char* const from =
            ::nfs::OpaqueAt<const unsigned char>(address);
        __builtin_memcpy(to, from, 4);
        __builtin_memcpy(to + 4, from + 4, 4);
        __builtin_memcpy(to + 8, from + 8, 2);
    }
    sink.position += 10u;
}

void PutEleven(Sink& sink, unsigned address) {
    if (sink.buffer != nullptr && sink.position + 11u < sink.size) {
        unsigned char* const to = sink.buffer + sink.position;
        const unsigned char* const from =
            ::nfs::OpaqueAt<const unsigned char>(address);
        __builtin_memcpy(to, from, 4);
        __builtin_memcpy(to + 4, from + 4, 4);
        __builtin_memcpy(to + 8, from + 8, 2);
        __builtin_memcpy(to + 10, from + 10, 1);
    }
    sink.position += 11u;
}

void PutString(Sink& sink, const char* text) {
    if (text == nullptr) {
        return;
    }
    const unsigned length = ::nfs::TextLength(text);
    if (length == 0u) {
        return;
    }
    if (sink.buffer != nullptr && sink.position + length < sink.size) {
        ::nfs::CopyBlock(sink.buffer + sink.position, text, length);
    }
    sink.position += length;
}

}  // namespace

unsigned NFS_THISCALL DescribeLabelFile_5babd0(void* self,
                                               unsigned char* buffer,
                                               unsigned size) {
    Sink sink;
    sink.buffer = buffer;
    sink.size = size;
    sink.position = 0u;

    char line[0x800];

    AppendTextFn* const put = ::nfs::CodeAt<AppendTextFn>(0x005b6cc0u);
    AppendDecimalFn* const number =
        ::nfs::CodeAt<AppendDecimalFn>(0x005b6d50u);
    const char* const newline = Text(NFS_LOCATION_ADDRESS(kNewline));

    put(put(&sink, Text(NFS_AT(rdata_008A2DE0))), newline);
    put(put(&sink, Text(NFS_AT(rdata_008A2DCC))), newline);
    put(put(&sink, Text(NFS_AT(rdata_008A2DB8))), newline);
    put(put(put(&sink, Text(NFS_AT(rdata_008A2DA4))), newline), newline);
    put(number(put(&sink, Text(NFS_AT(rdata_008A2D98))), At<unsigned>(self, 0x0)),
        newline);

    for (void* node = At<void*>(self, 0xc); node != nullptr;
         node = At<void*>(node, 0x4)) {
        PutString(sink, At<const char*>(node, 0xc));
        PutByte(sink, NFS_LOCATION_ADDRESS(kNewline));
    }

    unsigned char* record = At<unsigned char*>(self, 0x24);
    for (unsigned index = 0u; index < At<unsigned>(self, 0x18);
         ++index, record += 0x1c) {
        PutByte(sink, NFS_LOCATION_ADDRESS(kNewline));

        PutEight(sink, NFS_AT(rdata_008A2D8C));  // "[LABEL] "
        PutString(sink, At<const char*>(record, 0x00));
        PutByte(sink, NFS_LOCATION_ADDRESS(kNewline));

        PutEleven(sink, NFS_AT(rdata_008A2D80));  // "[MAX_SIZE] "
        PutString(sink, At<const char*>(record, 0x10));
        PutByte(sink, NFS_LOCATION_ADDRESS(kNewline));

        PutEight(sink, NFS_AT(rdata_008A2D74));  // "[FLAGS] "
        PutString(sink, At<const char*>(record, 0x0c));
        PutByte(sink, NFS_LOCATION_ADDRESS(kNewline));

        PutEleven(sink, NFS_AT(rdata_008A2D68));  // "[PLATFORM] "
        PutString(sink, At<const char*>(record, 0x04));
        PutByte(sink, NFS_LOCATION_ADDRESS(kNewline));

        PutTen(sink, NFS_AT(rdata_008A2D5C));  // "[COMMENT] "
        PutString(sink, At<const char*>(record, 0x08));
        PutByte(sink, NFS_LOCATION_ADDRESS(kNewline));

        void* node = At<void*>(self, 0xc);
        for (unsigned language = 0u; language < At<unsigned>(self, 0x0);
             ++language) {
            void* const values = At<void*>(record, 0x18);
            ::nfs::CodeAt<SplitFn>(0x005afda0u)(
                self, line,
                At<const short*>(values, language * 8u));

            PutByte(sink, NFS_LOCATION_ADDRESS(kOpenBracket));
            PutString(sink, At<const char*>(node, 0xc));
            PutTwo(sink, NFS_LOCATION_ADDRESS(kCloseBracket));
            PutString(sink, line);
            PutByte(sink, NFS_LOCATION_ADDRESS(kNewline));

            node = At<void*>(node, 0x4);
        }
    }

    return sink.position;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005babd0, nfs::frontend::DescribeLabelFile_5babd0);
NFS_DIAGNOSTIC_CODE(0x005babd0, nfs::frontend::DescribeLabelFile_5babd0);
