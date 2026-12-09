#include "core/original_data/shared/online_mixed_operands.h"
#include "game/net/original_data/presence_text_records.h"
#include "core/original_data/shared/shared_text_separators.h"
#include "game/net/stats/presence_record.h"
#include "game/net/sessions/request_completion_session.h"
#include "game/net/parameters/parameter_text_editor.h"
#include "game/net/parameters/escaped_parameter.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"




// 0x0078CEA0 -- write six fields of a record into one key/value line and hand
// it to the session.
//
// thiscall, `ret 0x74`, and the 0x74 bytes are one record of 0x70 by value
// followed by a single word. The caller at 0x007914D4 shows both: `push 0x1`,
// then `sub esp,0x70` with 0x1C words copied over it, then the call. So the
// object is in ecx, the record is the first stack argument and the word is the
// second.
//
// The line is the 0x50 bytes at [esp+0x8], cleared whole before anything is
// written into it -- the original does that as one byte, then 0x13 words, a
// half and a byte, which is 0x50 in all.
//
// Six fields go in, each with a one-letter key, and the order is the
// original's:
//
//   `E` 0x0089DCD0  the word at +0x20, as a number
//   `S` 0x008B68EC  the text at +0x28
//   `P` 0x008B68E8  the word at +0x48, as a number
//   `W` 0x008B68E4  the text at +0x4C
//   `V` 0x008B68E0  the word at +0x6C, as a number
//   `R` 0x008B68DC  the word at +0x24, as a number
//
// The two texts are reached with `lea` (0x0078CED2 and 0x0078CF04), the four
// numbers with `mov`; that is the whole difference between the two kinds of
// call.
//
// The line then goes to 0x008379B0 against the session at +0xF8 of the object,
// with the trailing word as its second argument and nothing for the handle or
// the extra. Its answer is what stays in eax at the `ret`.

namespace nfs::net {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

inline const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}


inline unsigned Number(const PresenceRecord& record, unsigned offset) {
    return record.word[offset / 4u];
}

inline const char* Field(const PresenceRecord& record, unsigned offset) {
    return reinterpret_cast<const char*>(record.word) + offset;
}

// 0x0083A980 -- cdecl, four stack words. Ours: nfs::net::ParameterTextEditor::PutInteger.
// 0x0083C880 -- cdecl, four stack words. Ours: nfs::net::PutEscapedParameter.
// 0x008379B0 -- cdecl, five stack words: RequestCompletionSession::Commit.

constexpr int kLineBytes = 0x50;

}  // namespace

int NFS_THISCALL PublishRecordLine_78cea0(void* self, PresenceRecord record,
                                          int trailing) {
    char line[kLineBytes];
    ::nfs::ZeroWordsBlock(line, sizeof line / 4u);

    ::nfs::net::ParameterTextEditor::PutInteger(line, kLineBytes, Text(NFS_AT(onlineEventKey)),
                                            __builtin_bit_cast(int, Number(record, 0x20)));
    ::nfs::net::PutEscapedParameter(line, kLineBytes, Text(NFS_AT(presenceSKey)),
                                          Field(record, 0x28));
    ::nfs::net::ParameterTextEditor::PutInteger(line, kLineBytes, Text(NFS_AT(presencePKey)),
                                            __builtin_bit_cast(int, Number(record, 0x48)));
    ::nfs::net::PutEscapedParameter(line, kLineBytes, Text(NFS_AT(presenceWKey)),
                                          Field(record, 0x4c));
    ::nfs::net::ParameterTextEditor::PutInteger(line, kLineBytes, Text(NFS_AT(presenceVersionKey)),
                                            __builtin_bit_cast(int, Number(record, 0x6c)));
    ::nfs::net::ParameterTextEditor::PutInteger(line, kLineBytes, Text(NFS_AT(singleLetterR)),
                                            __builtin_bit_cast(int, Number(record, 0x24)));

    return RequestCompletionSession::Commit(
        static_cast<RequestCompletionSession*>(At<void*>(self, 0xf8)), reinterpret_cast<void*>(trailing), 0, line, 0);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0078cea0, nfs::net::PublishRecordLine_78cea0);
NFS_DIAGNOSTIC_CODE(0x0078cea0, nfs::net::PublishRecordLine_78cea0);
