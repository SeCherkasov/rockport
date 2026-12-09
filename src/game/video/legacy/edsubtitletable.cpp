#include "core/original_data/shared/mixed_record_tokens.h"
#include "core/original_data/shared/text_tokens.h"
#include "core/original_data/shared/shared_text_separators.h"
#include "game/video/subtitles/subtitle_shared_text.h"
#include "game/array/element_lifetime.h"
#include "game/video/subtitles/subtitle_field_parser.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "core/original_data/shared/objects.h"
#include "game/video/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::video {
}  // namespace nfs::video



// ---------------------------------------------------------------------------
// 0x007F8974 -- the tab-separated overlay table of the movie player.
//
// Why `video` and not `net`, which the routing verdict says.
//
// The verdict is built from callers, vtable neighbours and shared globals, and
// this body has none of the three: `select src from xref where dst=0x7f8974`
// is empty, it stands in no table, and the only global it touches is the
// allocator hook at 0x00909E54 that half the image touches. What is left is
// the two neighbourhoods, and both of them say the same thing.
//
// In `.text` the run it sits in is the AV player, end to end: 0x007F78E6
// carries 'AV::VideoStreamBuffer' and 'AV::AudioStreamBuffer', 0x007F831A
// carries 'AV::audiobuff', 0x007F9E82 'VP6_CODEC_INTERNAL::GetFrameFromList',
// 0x007FA552 and 0x007FA5A3 'MAD_CODEC_INTERNAL::CreateIorP' and
// '...::CreateB', and 0x007FA2B8 'MyAllocator::Alloc'. The tree already calls
// that run `video` -- src/game/video/legacy/codecs.cpp owns 0x007F9173..0x007FB0F9
// and names it "the video codecs the game plays its movies with".
//
// In `.rdata` the thirteen column names of this body lie in one block at
// 0x008C2724..0x008C2788 -- BOTTOM, LEFT, CENTER, TOP, RIGHT, G, JUSTIFY_Y,
// JUSTIFY_X, HEIGHT, WIDTH, Y, X, STRINGID, FRAME -- and MSVC lays a
// translation unit's literals down together. The block above it holds the
// 'AV::...' names, the block below it 'MyAllocator::Alloc' and the two codec
// texts. The names themselves settle what the table is: a row per FRAME, a
// STRINGID to draw, a box (X, Y, WIDTH, HEIGHT), a justification pair, a
// SHAPE and an ARGB colour. That is a movie subtitle/overlay script, parsed
// once when the movie is loaded.
//
// What the body does.
//
// `this` is two words: [0] the record array, [4] how many records it holds.
// The argument is the whole script text, writable, and its length. Records are
// 0x34 bytes and are built by 0x007F87FA, which seeds X=32, Y=350, WIDTH=600,
// HEIGHT=50, STRINGID=-1, FRAME=-1, JUSTIFY_X=JUSTIFY_Y=2 (CENTER) and colour
// 0xFFFFFFFF -- a 640x480 caption box.
//
// The parse is three passes over the same text.
//
//   1. 0x007F8A43..0x007F8AC5. Walk every character. At each field start (a
//      tab, or the first character of a line) ask 0x007F8751 whether the text
//      there begins with one of the thirteen column names, and remember the
//      line number of the first field that answers yes. That line is the
//      header. No header means no table: both words of `this` are zeroed and
//      the body returns (0x007F8AC7).
//   2. 0x007F8AD3..0x007F8C1B. The record count is `lines - header - 1`. One
//      block of `count * 0x34 + 4` bytes comes from 0x007F84B0, the count goes
//      in its first word, and 0x00404DB0 runs the constructor over the rest.
//      Then the header line is walked again, and the running field number of
//      each recognised name is stored as that column's index.
//   3. 0x007F8C34..0x007F90CF. Every field of every data line below the header
//      is matched against those thirteen indices and parsed into the record
//      being filled. FRAME, STRINGID, X, Y, WIDTH, HEIGHT and SHAPE are words;
//      A, R, G and B are bytes; JUSTIFY_X and JUSTIFY_Y go through 0x007F8639,
//      which spells RIGHT=0, TOP=1, CENTER=2, LEFT=3, BOTTOM=4.
//
//      Two things carry across rows. The value handed to the number parser as
//      its default is the same field of the *previous* record, so a column
//      left empty inherits (0x007F8CE4 and the eight arms that copy it), and
//      at every newline the record just finished is copied forward over the
//      next one (`rep movsd` of 0xD dwords at 0x007F8C77). The forward copy
//      clamps its destination to the last record; the field writes do not
//      clamp at all, so a script with more data lines than the header count
//      predicted writes past the array. That is the original's arithmetic and
//      it is reproduced here unchanged -- `make bounds` compares the two
//      sides, and narrowing ours would be a divergence, not a fix.
//
// Conventions. `mov ebx,ecx` at 0x007F8983 without ecx ever being written, and
// `ret 0x8`: thiscall with two stack arguments. Nothing is returned -- the
// image has no reference to this address at all, so there is no caller to ask,
// and every exit leaves in eax whatever the last block put there.
//
// The /GS cookie is absent here, so nothing of that kind had to be skipped.
// ---------------------------------------------------------------------------

namespace nfs::shape22 {
// 0x007F84B0 is a byte-for-byte twin of 0x007F823D and the tree replaces both
// with this one body: the request goes to the handler in 0x00909E54 with the
// fixed text at 0x00890978, our size, two zeroes and the handler's own state.
unsigned Report_7f823d(void* argument);
}  // namespace nfs::shape22

namespace nfs::video {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

// Thirteen columns, in the order 0x007F89B7..0x007F8A1A stores their names and
// 0x007F90DC dispatches them.
constexpr unsigned kColumns = 13u;
constexpr unsigned kFrameColumn = 0u;
constexpr unsigned kStringIdColumn = 1u;
constexpr unsigned kXColumn = 2u;
constexpr unsigned kYColumn = 3u;
constexpr unsigned kWidthColumn = 4u;
constexpr unsigned kHeightColumn = 5u;
constexpr unsigned kJustifyXColumn = 6u;
constexpr unsigned kJustifyYColumn = 7u;
constexpr unsigned kShapeColumn = 8u;
constexpr unsigned kAlphaColumn = 9u;
constexpr unsigned kRedColumn = 10u;
constexpr unsigned kGreenColumn = 11u;
constexpr unsigned kBlueColumn = 12u;

// The record, as 0x007F87FA lays it out.
constexpr unsigned kRecordBytes = 0x34u;
constexpr unsigned kRecordWords = 0xdu;  // the operand of the `rep movsd`
constexpr unsigned kFieldX = 0x00u;
constexpr unsigned kFieldY = 0x04u;
constexpr unsigned kFieldWidth = 0x08u;
constexpr unsigned kFieldHeight = 0x0cu;
constexpr unsigned kFieldStringId = 0x10u;
constexpr unsigned kFieldFrame = 0x14u;
constexpr unsigned kFieldJustifyX = 0x18u;
constexpr unsigned kFieldJustifyY = 0x1cu;
constexpr unsigned kFieldShape = 0x20u;
constexpr unsigned kFieldAlpha = 0x24u;
constexpr unsigned kFieldRed = 0x25u;
constexpr unsigned kFieldGreen = 0x26u;
constexpr unsigned kFieldBlue = 0x27u;

// `this`.
constexpr unsigned kRecords = 0x00u;
constexpr unsigned kCount = 0x04u;

constexpr char kTab = '\t';
constexpr char kNewline = '\n';

// -------------------------------------------------------------------------
// 0x007F8751 -- does the text at *cursor start with one of `count` names?
//
// MSVC 7.1 put the sixth argument in eax and left five on the stack, so the
// call goes through a thunk of the same shape as the NFS_PASS_... family in
// src/core/preserve.h: load the register argument out of our own frame before
// the copies, so the offsets below are the ones at entry, copy the five stack
// words across, call, drop them, return. The target's own `ret` is bare, so
// the five words are ours to drop.
//
// What it does: 0x007F85AC first skips leading whitespace, moving *cursor
// forward and taking the same count off *remaining. Then, for every starting
// position in what is left, it tries every name in turn; the first full match
// wins. On a match *cursor is left past the name, *remaining is reduced by
// everything consumed, and *matched is the name's index. On no match at all
// *cursor and *remaining are zeroed and *matched is -1.
// -------------------------------------------------------------------------
__attribute__((naked)) void MatchColumnName([[maybe_unused]] char** cursor,
                                            [[maybe_unused]] const char* const*
                                                names,
                                            [[maybe_unused]] const unsigned*
                                                lengths,
                                            [[maybe_unused]] unsigned count,
                                            [[maybe_unused]] int* matched,
                                            [[maybe_unused]] unsigned*
                                                remaining) {
    __asm__ volatile("mov 0x18(%%esp), %%eax\n\t"
                     "push 0x14(%%esp)\n\t"
                     "push 0x14(%%esp)\n\t"
                     "push 0x14(%%esp)\n\t"
                     "push 0x14(%%esp)\n\t"
                     "push 0x14(%%esp)\n\t"
                     "mov " NFS_ASM_IMM(0) ", %%edx\n\t"
                     "call *%%edx\n\t"
                     "lea 0x14(%%esp), %%esp\n\t"
                     "ret"
                     ::"i"(0x007f8751u));
    __builtin_unreachable();
}

// One numeric column. `previous` is the record the default is read out of and
// `offset` the byte offset of the record being filled; both arms of the
// original reload the array out of `this` on either side of the call, and so
// does this.
void ReadWordColumn(void* self, unsigned previous, unsigned offset,
                    unsigned field, unsigned remaining, char* start) {
    int value = At<int>(At<void*>(self, kRecords), previous + field);
    char* cursor = start;
    unsigned left = remaining;
    SubtitleFieldParser::ParseNumber(&cursor, &left, &value);
    At<int>(At<void*>(self, kRecords), offset + field) = value;
}

// The same for the four colour bytes. The parser works on a word, so the byte
// is widened going in (`movzx` at 0x007F8FA3) and narrowed coming out.
void ReadByteColumn(void* self, unsigned previous, unsigned offset,
                    unsigned field, unsigned remaining, char* start) {
    int value = At<unsigned char>(At<void*>(self, kRecords), previous + field);
    char* cursor = start;
    unsigned left = remaining;
    SubtitleFieldParser::ParseNumber(&cursor, &left, &value);
    At<unsigned char>(At<void*>(self, kRecords), offset + field) =
        static_cast<unsigned char>(value);
}

// A justification column. A word it does not know leaves the field alone and
// the previous record's value is carried over instead (0x007F8E2F).
void ReadJustifyColumn(void* self, unsigned previous, unsigned offset,
                       unsigned field, unsigned remaining, char* start) {
    const int spelled = SubtitleFieldParser::ParseJustification(start, remaining);
    if (spelled != -1) {
        At<int>(At<void*>(self, kRecords), offset + field) = spelled;
        return;
    }
    void* const records = At<void*>(self, kRecords);
    At<int>(records, offset + field) = At<int>(records, previous + field);
}

}  // namespace

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using Report_7f823dFn = decltype(::nfs::shape22::Report_7f823d);

void NFS_THISCALL ParseOverlayTable_7f8974(void* self, char* text,
                                           unsigned length) {
    const char* const names[kColumns] = {
        reinterpret_cast<const char*>(NFS_AT(rdata_008C2788)),  // FRAME
        reinterpret_cast<const char*>(NFS_AT(rdata_008C277C)),  // STRINGID
        ::nfs::video::RoomFieldX(),  // X
        ::nfs::video::RoomFieldY(),  // Y
        ::nfs::video::SubtitleWidth(),  // WIDTH
        reinterpret_cast<const char*>(NFS_AT(rdata_008C2764)),  // HEIGHT
        reinterpret_cast<const char*>(NFS_AT(rdata_008C2758)),  // JUSTIFY_X
        reinterpret_cast<const char*>(NFS_AT(rdata_008C274C)),  // JUSTIFY_Y
        reinterpret_cast<const char*>(NFS_AT(shapeFieldToken)),  // SHAPE
        reinterpret_cast<const char*>(NFS_AT(sharedSingleLetterA)),  // A
        reinterpret_cast<const char*>(NFS_AT(singleLetterR)),  // R
        ::nfs::video::RoomFieldG(),  // G
        reinterpret_cast<const char*>(NFS_AT(sharedSingleLetterB)),  // B
    };

    // 0x007F8A21..0x007F8A41: the length of each name, measured with the same
    // `inc/test/jne` walk the original wrote inline.
    unsigned lengths[kColumns];
    for (unsigned i = 0u; i < kColumns; ++i) {
        lengths[i] = ::nfs::TextLength(names[i]);
    }

    // Thirteen slots, one per name, holding the field number that name was
    // found at on the header line. The original writes thirteen separate
    // stores of -1; the primitive is used here only so that `-O3` cannot fold
    // the thirteen into a `memset` call the original never makes.
    int column[kColumns];
    ::nfs::FillWords(column, 0xffffffffu, kColumns);

    unsigned index = 0u;
    int headerLine = -1;
    int lines = 0;
    bool atFieldStart = true;

    // --- pass one: find the header line -----------------------------------
    if (length != 0u) {
        do {
            char* const at = text + index;
            if (*at == kTab || atFieldStart) {
                atFieldStart = false;
                if (headerLine == -1) {
                    unsigned remaining = length - index;
                    char* cursor = at;
                    int matched;
                    MatchColumnName(&cursor, names, lengths, kColumns, &matched,
                                    &remaining);
                    if (matched != -1) {
                        headerLine = lines;
                    }
                }
            }
            if (*at == kNewline) {
                ++lines;
                atFieldStart = true;
            }
            ++index;
        } while (index < length);
    }

    // 0x007F8AC7. No header, or no text at all: the table is empty and the
    // object says so. This is the refusal the original opens with and it is
    // the only one it has.
    if (headerLine == -1) {
        At<void*>(self, kRecords) = nullptr;
        At<int>(self, kCount) = 0;
        return;
    }

    // --- pass two: the array, then the header line ------------------------
    const int recordCount = lines - headerLine - 1;
    void* const block = reinterpret_cast<void*>(::nfs::Named<Report_7f823dFn>(&::nfs::shape22::Report_7f823d)(
        reinterpret_cast<void*>(static_cast<unsigned>(recordCount) *
                                    kRecordBytes +
                                4u)));
    void* records = nullptr;
    if (block != nullptr) {
        At<int>(block, 0u) = recordCount;
        records = static_cast<unsigned char*>(block) + 4;
        ::nfs::array::ForEachStridedElement(
            records, kRecordBytes, recordCount,
            ::nfs::CodeAddress<::nfs::array::ElementLifetimeCallback*>(0x007f87fau));
    }
    At<int>(self, kCount) = recordCount;
    At<void*>(self, kRecords) = records;

    // 0x007F8B1A: step to the first character of the header line, counting
    // newlines. The counter is compared before the step, so a header line of
    // zero stops at index zero.
    index = 0u;
    int fieldNumber = 0;
    {
        int seen = 0;
        for (;;) {
            if (text[index] == kNewline) {
                ++seen;
            }
            if (headerLine == seen) {
                break;
            }
            ++index;
            if (index >= length) {
                break;
            }
        }
    }
    atFieldStart = true;

    // 0x007F8B3D: walk the header line, numbering its fields and remembering
    // where each known name stands. A field whose name is not one of the
    // thirteen still takes a number.
    while (index < length) {
        char* const at = text + index;
        if (*at == kTab || atFieldStart) {
            atFieldStart = false;
            unsigned remaining = length - index;
            char* cursor = at;
            int matched;
            MatchColumnName(&cursor, names, lengths, kColumns, &matched,
                            &remaining);
            if (static_cast<unsigned>(matched) < kColumns) {
                column[matched] = fieldNumber;
            }
            ++fieldNumber;
        }
        if (*at == kNewline) {
            ++index;
            atFieldStart = true;
            break;
        }
        ++index;
    }

    // --- pass three: the data lines ---------------------------------------
    fieldNumber = 0;
    if (index >= length) {
        return;
    }

    unsigned recordOffset = 0u;
    int recordIndex = -1;
    char* fieldStart = text + index;

    do {
        char* const at = fieldStart;
        const char first = *at;

        if (first != kTab && !atFieldStart) {
            if (first != kNewline) {
                ++index;
                ++fieldStart;
                continue;
            }

            // 0x007F8C47 -- the row ends. The next record starts as a copy of
            // the one just finished, so that a column absent from the next row
            // keeps this row's value. The destination is clamped to the last
            // record; the offset the fields are written at, below, is not.
            fieldNumber = 0;
            ++recordIndex;
            recordOffset += kRecordBytes;
            atFieldStart = true;

            const unsigned wanted = static_cast<unsigned>(recordIndex) + 1u;
            const unsigned last = At<unsigned>(self, kCount) - 1u;
            const unsigned into = (wanted >= last) ? last : wanted;
            unsigned char* const base =
                static_cast<unsigned char*>(At<void*>(self, kRecords));
            ::nfs::CopyWords(base + into * kRecordBytes,
                             base + recordOffset - kRecordBytes, kRecordWords);

            ++index;
            ++fieldStart;
            continue;
        }

        if (first == kTab && !atFieldStart) {
            // Step over the separator; the field begins after it.
            ++index;
            ++fieldStart;
        }

        // 0x007F8C91 -- measure the field and cut it out of the text for the
        // duration of the parse.
        unsigned span = 0u;
        if (index < length) {
            unsigned probe = index;
            for (;;) {
                const char c = fieldStart[span];
                if (c == kTab || c == kNewline) {
                    break;
                }
                ++span;
                ++probe;
                if (probe >= length) {
                    break;
                }
            }
        }

        const unsigned end = index + span;
        char saved = '\0';
        if (end != length) {
            saved = text[end];
            text[end] = '\0';
        }

        atFieldStart = false;

        // The default handed to the parser comes from the previous record --
        // the current one on the very first row, where the constructor's
        // values stand.
        const unsigned previous =
            static_cast<unsigned>(recordIndex > 0 ? recordIndex : 0) *
            kRecordBytes;
        const unsigned remaining = length - index;

        if (fieldNumber == column[kFrameColumn]) {
            ReadWordColumn(self, previous, recordOffset, kFieldFrame, remaining,
                           fieldStart);
        } else if (fieldNumber == column[kStringIdColumn]) {
            ReadWordColumn(self, previous, recordOffset, kFieldStringId,
                           remaining, fieldStart);
        } else if (fieldNumber == column[kWidthColumn]) {
            ReadWordColumn(self, previous, recordOffset, kFieldWidth, remaining,
                           fieldStart);
        } else if (fieldNumber == column[kHeightColumn]) {
            ReadWordColumn(self, previous, recordOffset, kFieldHeight,
                           remaining, fieldStart);
        } else if (fieldNumber == column[kJustifyXColumn]) {
            ReadJustifyColumn(self, previous, recordOffset, kFieldJustifyX,
                              remaining, fieldStart);
        } else if (fieldNumber == column[kJustifyYColumn]) {
            ReadJustifyColumn(self, previous, recordOffset, kFieldJustifyY,
                              remaining, fieldStart);
        } else if (fieldNumber == column[kShapeColumn]) {
            ReadWordColumn(self, previous, recordOffset, kFieldShape, remaining,
                           fieldStart);
        } else if (fieldNumber == column[kXColumn]) {
            ReadWordColumn(self, previous, recordOffset, kFieldX, remaining,
                           fieldStart);
        } else if (fieldNumber == column[kYColumn]) {
            ReadWordColumn(self, previous, recordOffset, kFieldY, remaining,
                           fieldStart);
        } else if (fieldNumber == column[kAlphaColumn]) {
            ReadByteColumn(self, previous, recordOffset, kFieldAlpha, remaining,
                           fieldStart);
        } else if (fieldNumber == column[kRedColumn]) {
            ReadByteColumn(self, previous, recordOffset, kFieldRed, remaining,
                           fieldStart);
        } else if (fieldNumber == column[kGreenColumn]) {
            ReadByteColumn(self, previous, recordOffset, kFieldGreen, remaining,
                           fieldStart);
        } else if (fieldNumber == column[kBlueColumn]) {
            ReadByteColumn(self, previous, recordOffset, kFieldBlue, remaining,
                           fieldStart);
        }

        ++fieldNumber;
        if (end != length) {
            text[end] = saved;
        }
    } while (index < length);
}

}  // namespace nfs::video

NFS_BIND_CODE(0x007f8974, nfs::video::ParseOverlayTable_7f8974);
NFS_DIAGNOSTIC_CODE(0x007f8974, nfs::video::ParseOverlayTable_7f8974);
