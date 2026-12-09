#include "core/original_data/shared/mixed_record_tokens.h"
#include "core/original_data/shared/online_mixed_operands.h"
#include "game/net/original_data/presence_text_records.h"
#include "core/original_data/shared/shared_text_separators.h"
#include "game/net/containers/network_name_lookup.h"
#include "game/net/transport/protocol_ascii.h"
#include "game/string/formatting/formatter.h"
#include "game/net/transport/transport_stream.h"
#include "game/string/byte_string.h"
#include "game/net/transport/transport_record_writer.h"
#include "game/net/parameters/form_button_reader.h"
#include "game/net/platform/network_clock.h"
#include "game/time/clock.h"
#include "game/string/escaped_fields.h"
#include "game/net/parameters/parameter_text_editor.h"
#include "game/net/parameters/parameter_value_reader.h"
#include "game/net/parameters/parameter_text_reader.h"
#include "game/net/parameters/parameter_lookup.h"
#include "game/net/parameters/escaped_parameter.h"
#include "game/net/containers/filtered_list.h"
#include "game/memory/allocation/heap.h"
#include "game/net/transport/socketrecordprefix.h"
#include "game/net/transport/session_lock.h"
#include "platform/threads.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {
void* Create_855020(int size);
void* Open_856250();
}  // namespace nfs::net



namespace nfs::str {

int ParseInt(const char* text, int fallback);

}  // namespace nfs::str

namespace nfs::time {

unsigned TickCount();

}  // namespace nfs::time


namespace nfs::net {

unsigned PackVersion_83af60(const char* text, unsigned fallback);

}  // namespace nfs::net

namespace nfs::net {


int FormatDollarHex_83ffa0(char* destination, const unsigned* source);
void* Alloc_78af00(unsigned size);

}  // namespace nfs::net

namespace nfs::sweep49 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// A string constant of the image. It is only ever read, and the address is
// exactly the one the original names.
const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

// The block moves below are written as the string operations the original uses
// rather than as loops: at -O3 any loop over bytes turns into a call to memcpy
// or memset, and there is no C runtime of ours beside the game.
void MoveBytes(void* destination, const void* source, unsigned count) {
    unsigned dwords = count >> 2;
    unsigned tail = count & 3u;
    __asm__ volatile("rep movsl"
                     : "+D"(destination), "+S"(source), "+c"(dwords)
                     :
                     : "memory");
    __asm__ volatile("rep movsb"
                     : "+D"(destination), "+S"(source), "+c"(tail)
                     :
                     : "memory");
}

void FillDwords(void* destination, unsigned value, unsigned count) {
    __asm__ volatile("rep stosl"
                     : "+D"(destination), "+c"(count)
                     : "a"(value)
                     : "memory");
}

void ZeroBytes(void* destination, unsigned count) {
    unsigned dwords = count >> 2;
    unsigned tail = count & 3u;
    __asm__ volatile("rep stosl"
                     : "+D"(destination), "+c"(dwords)
                     : "a"(0u)
                     : "memory");
    __asm__ volatile("rep stosb"
                     : "+D"(destination), "+c"(tail)
                     : "a"(0u)
                     : "memory");
}

// The original spells its own string walks out; the barrier keeps GCC from
// recognising them and calling strlen or strcpy, which do not exist here.
__attribute__((optimize("no-tree-loop-distribute-patterns")))
void CopyText(char* destination, const char* source) {
    char character;
    do {
        character = *source;
        *destination = character;
        ++source;
        ++destination;
        __asm__("" : "+r"(source), "+r"(destination));
    } while (character != '\0');
}

}  // namespace

// Bodies of this batch that call each other. The definitions stand below in
// address order; these heads exist only so the earlier ones can reach the
// later ones, and each is the definition's head word for word.
void ReadQuad_8420e0(void* parser, unsigned char* out, const char* name);

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.

// ---------------------------------------------------------------------------
// The script parser. The document is plain text cut into records by markers
// that open with a dollar sign; the object keeps the buffer at [0], its length
// at [4], the cursor at +0x1210 and a scratch copy of the current record at
// +0x210.
// ---------------------------------------------------------------------------

// 0x008420E0 -- read a named value as four bytes. The word the packer returns
// is spread over the four bytes in the order 2, 1, 3, 0 counted from the low
// end, which is what the original writes; an all-zero fourth byte on a
// non-zero word is filled in with 0xFF.
void ReadQuad_8420e0(void* parser, unsigned char* out, const char* name) {
    const unsigned packed = ::nfs::net::PackVersion_83af60(
        ::nfs::net::ParameterLookup::Find(&At<char>(parser, 0x210), name), 0);
    out[0] = static_cast<unsigned char>(packed >> 16);
    out[1] = static_cast<unsigned char>(packed >> 8);
    out[3] = static_cast<unsigned char>(packed >> 24);
    out[2] = static_cast<unsigned char>(packed);
    if (packed != 0 && out[3] == 0) { out[3] = 0xffu; }
}

// The four readers below take the record the parser is standing on and fill in
// a form from it. They are written against the same three helpers the original
// calls, and the colour is the quad of 0x008420E0 spelled out in place -- the
// original inlined it, so it is called by name here.

// 0x008436E0 -- the waiting form: a title, a message and one button. The area
// cleared is 0x471 bytes; the odd byte is the original's own extra `stosb`.
void ReadWait_8436e0(void* parser, void* out) {
    ZeroBytes(out, 0x471);
    char* const record = &At<char>(parser, 0x210);
    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(record, Text(NFS_AT(rdata_008C6BE4))),
        &At<char>(out, 0x0), 0x40, Text(NFS_AT(sharedZeroSentinel)));
    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(record, Text(NFS_AT(rdata_008C67FC))),
        &At<char>(out, 0x40), 0x400, Text(NFS_AT(rdata_008C6BD8)));
    ReadQuad_8420e0(parser, &At<unsigned char>(out, 0x440), Text(NFS_AT(rdata_008C6BCC)));
    ::nfs::net::FormButtonReader::Read(
        parser, &At<char>(out, 0x444), 1);
}

// 0x008437B0 -- the message form: title, image, message, colour and four
// buttons. A first button left empty is filled in with the three bytes the
// image holds at 0x008C6BEC and a leading blank.
void ReadMessage_8437b0(void* parser, void* out) {
    ZeroBytes(out, 0x518);
    char* const record = &At<char>(parser, 0x210);
    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(record, Text(NFS_AT(rdata_008C6BE4))),
        &At<char>(out, 0x0), 0x40, Text(NFS_AT(sharedZeroSentinel)));
    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(record, Text(NFS_AT(rdata_008C6BF0))),
        &At<char>(out, 0x40), 0x20, Text(NFS_AT(sharedZeroSentinel)));
    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(record, Text(NFS_AT(rdata_008C67FC))),
        &At<char>(out, 0x60), 0x400, Text(NFS_AT(sharedZeroSentinel)));
    ReadQuad_8420e0(parser, &At<unsigned char>(out, 0x460), Text(NFS_AT(rdata_008C6BCC)));

    ::nfs::net::FormButtonReader::Read(parser, &At<char>(out, 0x464), 1);
    ::nfs::net::FormButtonReader::Read(parser, &At<char>(out, 0x491), 2);
    ::nfs::net::FormButtonReader::Read(parser, &At<char>(out, 0x4be), 3);
    ::nfs::net::FormButtonReader::Read(parser, &At<char>(out, 0x4eb), 4);

    if (At<unsigned char>(out, 0x465) == 0) {
        At<unsigned short>(out, 0x465) = NFS_OBJ(rdata_008C6BEC);
        At<unsigned char>(out, 0x467) = Global<unsigned char>(NFS_AT(rdata_008C6BEE));
        At<char>(out, 0x464) = ' ';
    }
}

// 0x00843C60 -- write the billing record back out as named values.
void WriteBilling_843c60(void* parser, const void* record) {
    char* const text = &At<char>(parser, 0x210);
    ::nfs::net::PutEscapedParameter(text, 0x1000, Text(NFS_AT(rdata_008C6C9C)),
                                 &At<char>(record, 0x4f8));
    ::nfs::net::PutEscapedParameter(text, 0x1000, Text(NFS_AT(rdata_008C6C90)),
                                 &At<char>(record, 0x55c));
    ::nfs::net::PutEscapedParameter(text, 0x1000, Text(NFS_AT(rdata_008C6C84)),
                                 &At<char>(record, 0x5c0));
    ::nfs::net::PutEscapedParameter(text, 0x1000, Text(NFS_AT(rdata_008C6C78)),
                                 &At<char>(record, 0x688));
    ::nfs::net::PutEscapedParameter(text, 0x1000, Text(NFS_AT(rdata_008C6C6C)),
                                 &At<char>(record, 0x6ec));
    ::nfs::net::PutEscapedParameter(text, 0x1000, Text(NFS_AT(rdata_008C6C64)),
                                 &At<char>(record, 0x750));
    ::nfs::net::PutEscapedParameter(text, 0x1000, Text(NFS_AT(rdata_008A3FB4)),
                                 &At<char>(record, 0x7b4));
    ::nfs::net::PutEscapedParameter(text, 0x1000, Text(NFS_AT(rdata_008C6C58)),
                                 &At<char>(record, 0x7dc));
    ::nfs::net::PutEscapedParameter(text, 0x1000, Text(NFS_AT(rdata_008C6C50)),
                                 &At<char>(record, 0x808));
    ::nfs::net::PutEscapedParameter(text, 0x1000, Text(NFS_AT(rdata_008C6C48)),
                                 &At<char>(record, 0x83a));
    ::nfs::net::PutEscapedParameter(text, 0x1000, Text(NFS_AT(rdata_008C6C3C)),
                                 &At<char>(record, 0x8a4));
    ::nfs::net::PutEscapedParameter(text, 0x1000, Text(NFS_AT(rdata_008C6C30)),
                                 &At<char>(record, 0x8f4));
    ::nfs::net::ParameterTextEditor::PutInteger(text, 0x1000, Text(NFS_AT(rdata_008C6C0C)),
                                  At<int>(record, 0x91c));
    ::nfs::net::ParameterTextEditor::PutInteger(text, 0x1000, Text(NFS_AT(rdata_008C6BF8)),
                                  At<int>(record, 0x920));
}

// 0x00843DD0 -- the offer form: the message form plus a promotion text and a
// second title, and the same four buttons at a different stride.
void ReadOffer_843dd0(void* parser, void* out) {
    ZeroBytes(out, 0x600);
    char* const record = &At<char>(parser, 0x210);
    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(record, Text(NFS_AT(rdata_008C6BE4))),
        &At<char>(out, 0x0), 0x40, Text(NFS_AT(sharedZeroSentinel)));
    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(record, Text(NFS_AT(rdata_008C67FC))),
        &At<char>(out, 0x40), 0x400, Text(NFS_AT(sharedZeroSentinel)));
    ReadQuad_8420e0(parser, &At<unsigned char>(out, 0x440), Text(NFS_AT(rdata_008C6BCC)));
    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(record, Text(NFS_AT(rdata_008C6CB0))),
        &At<char>(out, 0x4f8), 0xc8, Text(NFS_AT(sharedZeroSentinel)));
    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(record, Text(NFS_AT(rdata_008C6CA8))),
        &At<char>(out, 0x5c0), 0x40, Text(NFS_AT(sharedZeroSentinel)));

    ::nfs::net::FormButtonReader::Read(parser, &At<char>(out, 0x444), 1);
    ::nfs::net::FormButtonReader::Read(parser, &At<char>(out, 0x471), 2);
    ::nfs::net::FormButtonReader::Read(parser, &At<char>(out, 0x49e), 3);
    ::nfs::net::FormButtonReader::Read(parser, &At<char>(out, 0x4cb), 4);
}

// 0x00843F40 -- the menu form: a title and eight entries of 0x2D bytes each.
void ReadMenu_843f40(void* parser, void* out) {
    ZeroBytes(out, 0x1a8);
    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(&At<char>(parser, 0x210),
                                          Text(NFS_AT(rdata_008C6BE4))),
        &At<char>(out, 0x0), 0x40, Text(NFS_AT(sharedZeroSentinel)));

    char* entry = &At<char>(out, 0x40);
    int index = 0;
    do {
        index = index + 1;
        ::nfs::net::FormButtonReader::Read(parser, entry, index);
        entry += 0x2d;
    } while (index < 8);
}

// 0x00843FA0 -- the news form. The answer is the position the parser recorded
// at +0x121C; the original leaves it in eax and its callers read it.
char* ReadNews_843fa0(void* parser, void* out) {
    ZeroBytes(out, 0x11c);
    char* const record = &At<char>(parser, 0x210);
    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(record, Text(NFS_AT(rdata_008C6BE4))),
        &At<char>(out, 0x0), 0x40, Text(NFS_AT(sharedZeroSentinel)));
    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(record, Text(NFS_AT(rdata_008C6BF0))),
        &At<char>(out, 0x40), 0x20, Text(NFS_AT(sharedZeroSentinel)));
    ReadQuad_8420e0(parser, &At<unsigned char>(out, 0x114), Text(NFS_AT(rdata_008C6CB8)));

    ::nfs::net::FormButtonReader::Read(parser, &At<char>(out, 0x60), 1);
    ::nfs::net::FormButtonReader::Read(parser, &At<char>(out, 0x8d), 2);
    ::nfs::net::FormButtonReader::Read(parser, &At<char>(out, 0xba), 3);
    ::nfs::net::FormButtonReader::Read(parser, &At<char>(out, 0xe7), 4);
    return At<char*>(parser, 0x121c);
}

// 0x008440A0 -- lay the parser out inside a block of memory the caller owns.
// The first 0x1240 bytes are the object; what is left is the document buffer,
// and ten megabytes is as much of it as the original will use. The comparisons
// are signed, so a size below the object itself is refused.
void* Place_8440a0(void* block, int size) {
    // The clamp and the header subtraction below fold together into the
    // literal 0x00988440 (0x989680 - 0x1240), which reads as an address the
    // original does not have. It keeps the two apart.
    if (size > 0x989680) {
        size = static_cast<int>(::nfs::Opaque(0x989680u));
    } else if (size <= 0x1340) {
        return nullptr;
    }

    ZeroBytes(block, 0x1240);
    At<char*>(block, 0x0) = &At<char>(block, 0x1240);
    At<int>(block, 0x4) = size - 0x1240;
    At<unsigned>(block, 0x123c) = 0;

    void* const scratch = ::nfs::Named<void*(int)>(&::nfs::net::Create_855020)(0x1000);
    At<void*>(block, 0x1224) = scratch;
    if (scratch != nullptr) { return block; }

    void* const held = At<void*>(block, 0x108);
    if (held != nullptr) { ::nfs::memory::HeapFree(held); }
    return nullptr;
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.

// 0x00844340 -- the table is a single shared object. The second caller gets
// the one that exists and a raised count; only the first builds it.
void* Create_844340(int slots) {
    void* const held = Global<void*>(NFS_AT(bss_009C36E4));
    if (held != nullptr) {
        NFS_OBJ(bss_009C36E8) += 1;
        return held;
    }

    const unsigned size = static_cast<unsigned>((slots - 1) * 0x4c + 0x6c);
    void* const table = ::nfs::net::Alloc_78af00(size);
    if (table == nullptr) { return nullptr; }

    ZeroBytes(table, size);
    At<int>(table, 0x0) = slots;
    const unsigned now = ::nfs::time::TickCount();
    At<unsigned>(table, 0x10) = now;
    At<unsigned>(table, 0xc) = now;

    void* const channel = ::nfs::Named<void*()>(&::nfs::net::Open_856250)();
    At<void*>(table, 0x1c) = channel;
    if (channel == nullptr) {
        ::nfs::memory::HeapFree(table);
        return nullptr;
    }

    Global<void*>(NFS_AT(bss_009C36E4)) = table;
    NFS_OBJ(bss_009C36E8) = 1;
    return table;
}

// ---------------------------------------------------------------------------
// The record readers. Each takes the text of one record and fills a struct
// from its named values; the names are the image's own strings and the widths
// are the ones the original passes.
// ---------------------------------------------------------------------------

// 0x00845150 -- the account record.
void ReadAccount_845150(void* out, const char* text) {
    At<int>(out, 0x0) =
        ::nfs::str::ParseInt(::nfs::net::ParameterLookup::Find(text, Text(NFS_AT(rdata_008B6FE0, 0x8))), 0);
    At<int>(out, 0x4) =
        ::nfs::str::ParseInt(::nfs::net::ParameterLookup::Find(text, Text(NFS_AT(rdata_008B7100, 0x8))), 0);
    At<unsigned>(out, 0x8) = ::nfs::net::ParameterValueReader::ParseFlagMask(
        ::nfs::net::ParameterLookup::Find(text, Text(NFS_AT(rdata_008C6CE4, 0x20))), 0);
    At<unsigned>(out, 0xc) = ::nfs::net::ParameterValueReader::ParseFlagMask(
        ::nfs::net::ParameterLookup::Find(text, Text(NFS_AT(rdata_008C6CE4, 0x1c))), 0);
    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(text, Text(NFS_AT(rdata_008C6CE4, 0x18))),
        &At<char>(out, 0x10), 0x10, Text(NFS_AT(sharedZeroSentinel)));
    At<int>(out, 0x20) =
        ::nfs::str::ParseInt(::nfs::net::ParameterLookup::Find(text, Text(NFS_AT(presenceSKey))), 0);
    At<int>(out, 0x24) =
        ::nfs::str::ParseInt(::nfs::net::ParameterLookup::Find(text, Text(NFS_AT(sharedSingleLetterC))), 0);
    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(text, Text(NFS_AT(rdata_008B6F04, 0x8))),
        &At<char>(out, 0x28), 0x24, Text(NFS_AT(sharedZeroSentinel)));
    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(text, Text(NFS_AT(rdata_008C6CE4, 0x14))),
        &At<char>(out, 0x4c), 0x44, Text(NFS_AT(sharedZeroSentinel)));
    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(text, Text(NFS_AT(presencePKey))),
        &At<char>(out, 0x90), 0x44, Text(NFS_AT(sharedZeroSentinel)));
}

// 0x008457B0 -- the roster entry. Bit 4 of the flags marks a private entry;
// bit 1 marks the entry as the one whose name was asked for.
void ReadEntry_8457b0(void* out, const char* text, const char* wanted) {
    ZeroBytes(out, 0xa0);
    At<int>(out, 0x4) =
        ::nfs::str::ParseInt(::nfs::net::ParameterLookup::Find(text, Text(NFS_AT(singleLetterR))), 0);
    At<int>(out, 0x0) =
        ::nfs::str::ParseInt(::nfs::net::ParameterLookup::Find(text, Text(NFS_AT(presencePKey))), 0);
    At<unsigned>(out, 0x8) = 0;
    if (::nfs::str::ParseInt(
            ::nfs::net::ParameterLookup::Find(text, Text(NFS_AT(rdata_008C6CE4, 0x18))), 0) != 0) {
        At<unsigned>(out, 0x8) |= 4u;
    }
    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(text, Text(NFS_AT(rdata_008B6F04, 0x8))),
        &At<char>(out, 0xc), 0x10, Text(NFS_AT(sharedZeroSentinel)));
    ::nfs::net::ParameterTextReader::CopyField(
        ::nfs::net::ParameterLookup::Find(text, Text(NFS_AT(presenceSKey))),
        &At<char>(out, 0x1c), 0x84, Text(NFS_AT(sharedZeroSentinel)));
    if (::nfs::net::ProtocolAscii::CompareNameClasses(&At<char>(out, 0xc), wanted) == 0) {
        At<unsigned>(out, 0x8) |= 1u;
    }
}

// 0x00845890 -- the room record. The text at +0x1C is one of two fixed words
// picked by bit 0x10000 of the mask, and the one at +0x18 is the number at
// +0x10 in decimal.
void ReadRoom_845890(void* out, const char* text) {
    ZeroBytes(out, 0x124);
    At<int>(out, 0x0) = ::nfs::str::ParseInt(
        ::nfs::net::ParameterLookup::Find(text, Text(NFS_AT(rdata_008B6FE0, 0x8))), -1);
    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(text, Text(NFS_AT(rdata_008B6F04, 0x8))),
        &At<char>(out, 0x20), 0x24, Text(NFS_AT(sharedZeroSentinel)));
    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(text, Text(NFS_AT(rdata_008C6D94, 0x1c))),
        &At<char>(out, 0x44), 0x24, Text(NFS_AT(sharedZeroSentinel)));
    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(text, Text(NFS_AT(rdata_008C6D94, 0x18))),
        &At<char>(out, 0x68), 0x10, Text(NFS_AT(sharedZeroSentinel)));
    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(text, Text(NFS_AT(rdata_008C6CE4, 0x14))),
        &At<char>(out, 0x78), 0x84, Text(NFS_AT(sharedZeroSentinel)));
    At<unsigned>(out, 0x8) = ::nfs::net::ParameterValueReader::ParseFlagMask(
        ::nfs::net::ParameterLookup::Find(text, Text(NFS_AT(rdata_008B7100, 0xc))), 0xffffffffu);
    At<int>(out, 0x10) =
        ::nfs::str::ParseInt(::nfs::net::ParameterLookup::Find(text, Text(NFS_AT(rdata_008B7100, 0x8))), 0);
    At<int>(out, 0x14) =
        ::nfs::str::ParseInt(::nfs::net::ParameterLookup::Find(text, Text(NFS_AT(rdata_008C6D94, 0x14))), 0);
    At<int>(out, 0xc) =
        ::nfs::str::ParseInt(::nfs::net::ParameterLookup::Find(text, Text(NFS_AT(onlineLapCountKey))), 0);
    At<unsigned>(out, 0xfc) = ::nfs::str::ReadEscapedQuad(
        ::nfs::net::ParameterLookup::Find(text, Text(NFS_AT(rdata_008C6D94, 0x10))), 0);
    ::nfs::str::format::PrintfFormatter::PrintBuffer(
        &At<char>(out, 0x18), Text(NFS_AT(rdata_0089D748, 0x1c)), At<int>(out, 0x10));
    CopyText(&At<char>(out, 0x1c),
             (At<unsigned>(out, 0x8) & 0x10000u) != 0 ? Text(NFS_AT(rdata_008C6D94, 0xc))
                                                      : Text(NFS_AT(rdata_008C6D94, 0x8)));
    ::nfs::CodeAt<int(const char*, char*, int, const char*)>(0x0083b8a0u)(
        ::nfs::net::ParameterLookup::Find(text, Text(NFS_AT(sharedSingleLetterC))),
        &At<char>(out, 0x100), 0x24, Text(NFS_AT(longListFilterFormat)));
}

// 0x00845A40 -- the address of a service. An address that came without a text
// form is given one: the number at +0x20 written out in the dollar-hex form.
void ReadService_845a40(void* out, const char* text) {
    At<unsigned>(out, 0x20) = ::nfs::net::PackVersion_83af60(
        ::nfs::net::ParameterLookup::Find(text, Text(NFS_AT(sharedSingleLetterA))), 0);
    At<unsigned>(out, 0x220) = ::nfs::net::PackVersion_83af60(
        ::nfs::net::ParameterLookup::Find(text, Text(NFS_AT(rdata_008C6D94, 0x24))), 0);
    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(text, Text(NFS_AT(rdata_008C6D94, 0x20))),
        &At<char>(out, 0x1e0), 0x40, Text(NFS_AT(sharedZeroSentinel)));

    unsigned address = At<unsigned>(out, 0x20);
    if (At<char>(out, 0x1e0) == '\0' && address != 0) {
        ::nfs::net::FormatDollarHex_83ffa0(&At<char>(out, 0x1e0), &address);
    }
}

// 0x008462B0 -- make the table and the pool of the session's own channel if
// they are not there yet.
void Ensure_8462b0(void* self) {
    if (At<void*>(self, 0x8c8) == nullptr) {
        At<void*>(self, 0x8c8) = ::nfs::net::NetworkNameTable::Create(0x3e8, 0x7d0);
    }
    if (At<void*>(self, 0x8cc) == nullptr) {
        At<void*>(self, 0x8cc) =
            ::nfs::net::FilteredList::Create(0x64, 0x64, 0);
    }
}

// 0x00849530 -- take one step of the retry timer. The delay is fifteen plus a
// number the object's own linear generator gives, taken modulo 0x55; the
// generator is the usual multiply-and-add pair, and only the low sixteen bits
// of its state feed the remainder.
int Retry_849530(void* self, int active) {
    if (At<void*>(self, 0x1a8) == nullptr) { return 0; }

    const unsigned state = At<unsigned>(self, 0x1ac);
    const unsigned spread = (state & 0xffffu) % 0x55u;
    At<unsigned>(self, 0x1ac) = state * 0x19660du + 0x3c6ef35fu;
    const int delay = static_cast<int>(spread) + 0xf;

    if (active != 0) {
        // Ours now (nfs::net::BeginSession_849200 in
        // src/game/net/sessions/ecsessionbegin.cpp) -- CodeAt, not OriginalAt. Cdecl
        // with a bare `ret` at 0x00849525 and eight stack words on both sides.
        return ::nfs::CodeAt<int(void*, void*, void*, int, void*, void*, void*,
                                     void*)>(0x00849200u)(
            self, &At<char>(self, 0x24), At<void*>(self, 0x18),
            At<int>(self, 0xa4) / 2 + delay, &At<char>(self, 0xa8),
            &At<char>(self, 0x128), At<void*>(self, 0x8e8), At<void*>(self, 0x8e4));
    }

    At<unsigned>(self, 0x14) =
        ::nfs::net::ReadEndpointClock(At<void*>(self, 0xc)) +
        static_cast<unsigned>(delay) * 0x3e8u;
    if (At<int>(self, 0x10) != 7) { At<int>(self, 0x10) = 7; }
    return 0;
}

// ---------------------------------------------------------------------------
// The runtime under the document layer: a URL splitter, a digest, RC4, SHA-1,
// a big-number helper, and two routines of the C library.
// ---------------------------------------------------------------------------

// 0x00854980 -- split a URL. The text arrives in eax and everything else on
// the stack, which is MSVC handing out a register outside the convention.
//
// The scheme is taken only when the run of lower-case letters is followed by a
// colon and is shorter than the buffer; the host stops at a blank, a slash, a
// question mark or a colon, and the port is written whether one was there or
// not -- a URL without one leaves a zero behind.
const char* NFS_REGPARM3 SplitUrl_854980(const char* text, unsigned, unsigned,
                                         char* scheme, int schemeMax, char* host,
                                         int hostMax, int* port) {
    const char* cursor = text;
    while (*cursor != '\0' && static_cast<signed char>(*cursor) <= ' ') { ++cursor; }

    scheme[0] = '\0';
    const char head = *cursor;
    const char* run = cursor;
    if (static_cast<signed char>(head) >= 'a') {
        signed char letter = static_cast<signed char>(head);
        while (letter <= 'z') {
            letter = static_cast<signed char>(run[1]);
            ++run;
            if (letter < 'a') { break; }
        }
    }
    if (*run == ':' && static_cast<int>(run - cursor) < schemeMax) {
        int taken = 0;
        if (head != ':') {
            char character = head;
            do {
                scheme[taken] = character;
                character = cursor[taken + 1];
                ++taken;
            } while (character != ':');
        }
        cursor += taken + 1;
        scheme[taken] = '\0';
    }

    while (*cursor != '\0' && static_cast<signed char>(*cursor) <= ' ') { ++cursor; }
    if (cursor[0] == '/' && cursor[1] == '/') { cursor += 2; }

    const int limit = hostMax - 1;
    int written = 0;
    while (limit > 0) {
        const char character = *cursor;
        if (static_cast<signed char>(character) <= ' ' || character == '/' ||
            character == '?' || character == ':') {
            break;
        }
        ++cursor;
        host[written] = character;
        ++written;
        if (written >= limit) { break; }
    }
    host[written] = '\0';

    int value = 0;
    if (*cursor == ':') {
        ++cursor;
        if (static_cast<signed char>(*cursor) >= '0') {
            for (;;) {
                if (static_cast<signed char>(*cursor) > '9') { break; }
                value = value * 10 + (*cursor & 0xf);
                ++cursor;
                if (static_cast<signed char>(*cursor) < '0') { break; }
            }
        }
    }
    *port = value;

    while (*cursor != '\0' && static_cast<signed char>(*cursor) <= ' ') { ++cursor; }
    return cursor;
}

// 0x00855480 -- the numeric getters of the request. State 7 means the request
// was thrown away and every question is answered -1; states 5 and 6 are the
// ones that have a body to speak of.
int Ask_855480(void* self, unsigned key) {
    if (key == 0x73717565u) {
        void* const channel = At<void*>(self, 0x0);
        if (channel == nullptr) { return -1; }
        return ::nfs::net::TransportStream::Query(channel, 0x73717565u, nullptr, 0);
    }

    const unsigned state = At<unsigned>(self, 0x60c);
    if (key == 0x646f6e65u) {
        if (state == 7) { return -1; }
        return state == 6 ? 1 : 0;
    }
    if (key == 0x64617461u) {
        if (state == 7) { return -1; }
        if (state == 5 || state == 6) { return At<int>(self, 0x634); }
        return 0;
    }
    if (key == 0x636f6465u) { return At<int>(self, 0x614); }
    if (key == 0x74696d65u) { return At<int>(self, 0x64c); }

    if (state == 7) { return -1; }
    if (state != 5 && state != 6) { return -2; }
    if (key == 0x68656164u) { return At<int>(self, 0x620); }
    if (key == 0x626f6479u) { return At<int>(self, 0x624); }
    if (key == 0x64617465u) { return At<int>(self, 0x618); }
    return 0;
}

// 0x00856430 -- take the message at the head of the queue. The record, when
// one is asked for, is filled from the node's own header; the body is copied
// as far as the caller's room allows and the length written back. The answer
// is the node's second word, read before the node is released.
unsigned Take_856430(void* self, void* body, int* length, void* record) {
    if (self == nullptr) { return 0; }
    void* const node = At<void*>(self, 0x30);
    if (node == nullptr) { return 0; }

    void* const lock = &At<char>(self, 0xc);
    // The shared SessionLock protocol preserves the original blocking record.
    ::nfs::net::SessionLock::Acquire(lock);
    const unsigned answer = At<unsigned>(node, 0xc);

    if (record != nullptr) {
        FillDwords(record, 0, 0x16);
        ::nfs::net::FormatDollarHex_83ffa0(static_cast<char*>(record),
                                           &At<unsigned>(node, 0x8));
        At<unsigned>(record, 0x40) = At<unsigned>(node, 0x8);
        At<unsigned>(record, 0x44) = At<unsigned>(node, 0xc);
        At<unsigned>(record, 0x4c) = At<unsigned char>(node, 0x14);
        const unsigned kind = At<unsigned>(node, 0x4);
        At<unsigned>(record, 0x48) = kind != 0 ? kind : 1u;
        At<unsigned>(record, 0x50) = At<unsigned char>(node, 0x15);
    }

    if (length != nullptr) {
        if (*length > At<int>(node, 0x10)) { *length = At<int>(node, 0x10); }
        if (body != nullptr) {
            MoveBytes(body, &At<char>(node, 0x16), static_cast<unsigned>(*length));
        }
    }

    At<void*>(self, 0x30) = At<void*>(node, 0x0);
    ::nfs::memory::HeapFree(node);
    At<unsigned>(self, 0x34) += 1;
    ::nfs::net::SessionLock::Release(lock);
    return answer;
}

NFS_BIND_CODE(0x008420e0, nfs::sweep49::ReadQuad_8420e0);
NFS_DIAGNOSTIC_CODE(0x008420e0, nfs::sweep49::ReadQuad_8420e0);
NFS_BIND_CODE(0x008436e0, nfs::sweep49::ReadWait_8436e0);
NFS_DIAGNOSTIC_CODE(0x008436e0, nfs::sweep49::ReadWait_8436e0);
NFS_BIND_CODE(0x008437b0, nfs::sweep49::ReadMessage_8437b0);
NFS_DIAGNOSTIC_CODE(0x008437b0, nfs::sweep49::ReadMessage_8437b0);
NFS_BIND_CODE(0x00843c60, nfs::sweep49::WriteBilling_843c60);
NFS_DIAGNOSTIC_CODE(0x00843c60, nfs::sweep49::WriteBilling_843c60);
NFS_BIND_CODE(0x00843dd0, nfs::sweep49::ReadOffer_843dd0);
NFS_DIAGNOSTIC_CODE(0x00843dd0, nfs::sweep49::ReadOffer_843dd0);
NFS_BIND_CODE(0x00843f40, nfs::sweep49::ReadMenu_843f40);
NFS_DIAGNOSTIC_CODE(0x00843f40, nfs::sweep49::ReadMenu_843f40);
NFS_BIND_CODE(0x00843fa0, nfs::sweep49::ReadNews_843fa0);
NFS_DIAGNOSTIC_CODE(0x00843fa0, nfs::sweep49::ReadNews_843fa0);
NFS_BIND_CODE(0x008440a0, nfs::sweep49::Place_8440a0);
NFS_DIAGNOSTIC_CODE(0x008440a0, nfs::sweep49::Place_8440a0);
NFS_BIND_CODE(0x00844340, nfs::sweep49::Create_844340);
NFS_DIAGNOSTIC_CODE(0x00844340, nfs::sweep49::Create_844340);
NFS_BIND_CODE(0x00845150, nfs::sweep49::ReadAccount_845150);
NFS_DIAGNOSTIC_CODE(0x00845150, nfs::sweep49::ReadAccount_845150);
NFS_BIND_CODE(0x008457b0, nfs::sweep49::ReadEntry_8457b0);
NFS_DIAGNOSTIC_CODE(0x008457b0, nfs::sweep49::ReadEntry_8457b0);
NFS_BIND_CODE(0x00845890, nfs::sweep49::ReadRoom_845890);
NFS_DIAGNOSTIC_CODE(0x00845890, nfs::sweep49::ReadRoom_845890);
NFS_BIND_CODE(0x00845a40, nfs::sweep49::ReadService_845a40);
NFS_DIAGNOSTIC_CODE(0x00845a40, nfs::sweep49::ReadService_845a40);
NFS_BIND_CODE(0x008462b0, nfs::sweep49::Ensure_8462b0);
NFS_DIAGNOSTIC_CODE(0x008462b0, nfs::sweep49::Ensure_8462b0);
NFS_BIND_CODE(0x00849530, nfs::sweep49::Retry_849530);
NFS_DIAGNOSTIC_CODE(0x00849530, nfs::sweep49::Retry_849530);
NFS_BIND_CODE(0x00854980, nfs::sweep49::SplitUrl_854980);
NFS_DIAGNOSTIC_CODE(0x00854980, nfs::sweep49::SplitUrl_854980);
NFS_BIND_CODE(0x00855480, nfs::sweep49::Ask_855480);
NFS_DIAGNOSTIC_CODE(0x00855480, nfs::sweep49::Ask_855480);
NFS_BIND_CODE(0x00856430, nfs::sweep49::Take_856430);
NFS_DIAGNOSTIC_CODE(0x00856430, nfs::sweep49::Take_856430);

}  // namespace nfs::sweep49
