#include "core/original_data/shared/text_tokens.h"
#include "game/net/parameters/form_button_reader.h"
#include "game/string/small_decimal_text.h"
#include "game/net/parameters/parameter_value_reader.h"
#include "game/net/parameters/parameter_lookup.h"
#include "game/string/numbers/integer_parser.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
}  // namespace nfs::net



// 0x008438F0, 876 bytes. cdecl -- bare `ret` at 0x00843C5B -- with two stack
// words: a document at [esp+0x30] and the record to fill at [esp+0x38].
//
// The text the fields are read out of is not the document itself but the block
// 0x210 bytes into it; every one of the twenty-one names goes to 0x0083A670,
// the field finder src/game/net/legacy/playerline.cpp names, and what it answers goes
// on to one of four readers:
//
//   0x0083B210  text into a buffer of a given size, with a fallback
//   0x0083AF60  a colour word
//   0x007C6380  a number out of text
//   0x00842130  a block of the record parsed whole, four times over
//
// The record is cleared first -- 0x249 words, 0x924 bytes, which is as far as
// the last field written reaches -- and the clearing is one `rep stos DWORD`
// in the original, so it is one here too.
//
// The colour is taken apart by hand rather than stored: the word's second byte
// lands at +0x440, its top byte at +0x443, its third at +0x441 and its low
// byte at +0x442, and a colour that is not zero but whose top byte is gets
// 0xFF put there instead -- an opaque alpha for a colour that named none.
//
// Two of the fields are lists rather than text: what 0x0083A670 answers is
// kept as it stands, and a field that is not there at all is replaced by the
// game's own 'UNKNOWN' at 0x008A06D4 -- the address, not a copy of it.
//
// The /GS cookie of the original (0x00906980 at the top, 0x007D6CB0 at the
// bottom) is not reproduced; this build does not have one.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

inline const char* Text(unsigned address) {
    const char* place = reinterpret_cast<const char*>(address);
    __asm__("" : "+r"(place));
    return place;
}

inline void ZeroWords(void* place, unsigned count) {
    void* to = place;
    unsigned n = count;
    unsigned value = 0;
    __asm__ __volatile__("rep stosl"
                         : "+D"(to), "+c"(n), "+a"(value)
                         :
                         : "memory");
}

using ReadColourFn = unsigned(const char* field, int fallback);
using ReadBlockFn = void(void* document, void* place, int which);

const char* Field(const char* text, unsigned name) {
    return ::nfs::net::ParameterLookup::Find(text, Text(name));
}

void ReadInto(const char* text, unsigned name, void* place, int room) {
    ::nfs::net::ParameterValueReader::Read(Field(text, name),
                                           static_cast<char*>(place), room,
                                           Text(NFS_AT(sharedZeroSentinel)));
}

}  // namespace

void ParseForm_8438f0(void* document, void* record) {
    ZeroWords(record, 0x249u);

    const char* const text =
        reinterpret_cast<const char*>(static_cast<unsigned char*>(document) +
                                      0x210);

    ReadInto(text, NFS_AT(rdata_008C6BE4), &At<char>(record, 0x000), 0x40);   // TITLE
    ReadInto(text, NFS_AT(rdata_008C67FC), &At<char>(record, 0x040), 0x400);  // MESG

    // MESG-RGB. The original reads the word once and lays its four bytes down
    // in an order of its own.
    const unsigned colour =
        ::nfs::CodeAt<ReadColourFn>(0x0083af60u)(Field(text, NFS_AT(rdata_008C6BCC)), 0);
    At<unsigned char>(record, 0x440) =
        static_cast<unsigned char>(colour >> 16);
    At<unsigned char>(record, 0x443) =
        static_cast<unsigned char>(colour >> 24);
    At<unsigned char>(record, 0x441) = static_cast<unsigned char>(colour >> 8);
    At<unsigned char>(record, 0x442) = static_cast<unsigned char>(colour);
    if (colour != 0 && static_cast<unsigned char>(colour >> 24) == 0) {
        At<unsigned char>(record, 0x443) = 0xffu;
    }

    ReadInto(text, NFS_AT(rdata_008C6C9C), &At<char>(record, 0x4f8), 0x64);  // FIRSTNAME
    ReadInto(text, NFS_AT(rdata_008C6C90), &At<char>(record, 0x55c), 0x64);  // LASTNAME
    ReadInto(text, NFS_AT(rdata_008C6C84), &At<char>(record, 0x5c0), 0xc8);  // NAMEONCARD
    ReadInto(text, NFS_AT(rdata_008C6C78), &At<char>(record, 0x688), 0x64);  // ADDRESS1
    ReadInto(text, NFS_AT(rdata_008C6C6C), &At<char>(record, 0x6ec), 0x64);  // ADDRESS2
    ReadInto(text, NFS_AT(rdata_008C6C64), &At<char>(record, 0x750), 0x64);  // CITY
    ReadInto(text, NFS_AT(rdata_008A3FB4), &At<char>(record, 0x7b4), 0x28);  // STATE
    ReadInto(text, NFS_AT(rdata_008C6C58), &At<char>(record, 0x7dc), 0x28);  // POSTCODE
    ReadInto(text, NFS_AT(rdata_008C6C50), &At<char>(record, 0x808), 0x32);  // COUNTRY
    ReadInto(text, NFS_AT(rdata_008C6C48), &At<char>(record, 0x83a), 0x64);  // EMAIL
    ReadInto(text, NFS_AT(rdata_008C6C3C), &At<char>(record, 0x8a4), 0x50);  // CARDTYPE
    ReadInto(text, NFS_AT(rdata_008C6C30), &At<char>(record, 0x8f4), 0x28);  // CARDNUMBER

    // CARDLIST and COUNTRYLIST: the field's own text is kept, and a field that
    // is missing leaves 'UNKNOWN' in its place.
    const char* const cards = Field(text, NFS_AT(rdata_008C6C24));
    At<const char*>(record, 0x8a0) = cards;
    if (cards == nullptr) {
        At<const char*>(record, 0x8a0) = Text(NFS_AT(unknownUppercaseText));
    }
    const char* const countries = Field(text, NFS_AT(rdata_008C6C18));
    At<const char*>(record, 0x804) = countries;
    if (countries == nullptr) {
        At<const char*>(record, 0x804) = Text(NFS_AT(unknownUppercaseText));
    }

    // The two dates go through the same 0x20-byte local, one after the other.
    char digits[0x20];
    ::nfs::net::ParameterValueReader::Read(Field(text, NFS_AT(rdata_008C6C0C)), digits,
                                           0x20, str::kSmallDecimalText->one);
    At<int>(record, 0x91c) = ::nfs::str::numbers::IntegerParser::Decimal32(digits);

    ::nfs::net::ParameterValueReader::Read(Field(text, NFS_AT(rdata_008C6BF8)), digits,
                                           0x20, Text(NFS_AT(rdata_008C6C04)));
    At<int>(record, 0x920) = ::nfs::str::numbers::IntegerParser::Decimal32(digits);

    // Four blocks of 0x2D bytes each, numbered from one.
    ::nfs::net::FormButtonReader::Read(document, &At<char>(record, 0x444),
                                            1);
    ::nfs::net::FormButtonReader::Read(document, &At<char>(record, 0x471),
                                            2);
    ::nfs::net::FormButtonReader::Read(document, &At<char>(record, 0x49e),
                                            3);
    ::nfs::net::FormButtonReader::Read(document, &At<char>(record, 0x4cb),
                                            4);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x008438f0, nfs::net::ParseForm_8438f0);
NFS_DIAGNOSTIC_CODE(0x008438f0, nfs::net::ParseForm_8438f0);
