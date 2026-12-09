#include "core/original_data/shared/text_tokens.h"
#include "game/string/byte_string.h"
#include "game/lua/debug/chunk_source_label.h"
#include "core/fill.h"
#include "core/original.h"
#include "game/lua/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::lua {
namespace {
using Half = unsigned short __attribute__((may_alias));
char* Bytes(unsigned address) { return reinterpret_cast<char*>(address); }
char* Advance(char* text, unsigned count) {
    return Bytes(reinterpret_cast<unsigned>(text) + count);
}
const char* Advance(const char* text, unsigned count) {
    return Advance(const_cast<char*>(text), count);
}
int Signed(unsigned word) { return __builtin_bit_cast(int, word); }
void AppendForward(char* output, const char* source) {
    const unsigned bytes = TextLength(source) + 1u;
    char* const end = Advance(output, TextLength(output));
    CopyBlock(end, source, bytes);
}
void AppendEllipsis(char* output) {
    char* const end = Advance(output, TextLength(output));
    *reinterpret_cast<volatile SourceLabelWord*>(end) =
        *reinterpret_cast<const volatile SourceLabelWord*>(NFS_AT(rdata_008A40D8));
}
void OpenText(char* output) {
    const unsigned literal = NFS_AT(rdata_008A40CC);
    *reinterpret_cast<volatile SourceLabelWord*>(output) =
        *reinterpret_cast<const volatile SourceLabelWord*>(literal);
    *reinterpret_cast<volatile SourceLabelWord*>(Advance(output, 4)) =
        *reinterpret_cast<const volatile SourceLabelWord*>(literal + 4u);
    *reinterpret_cast<volatile Half*>(Advance(output, 8)) =
        *reinterpret_cast<const volatile Half*>(literal + 8u);
}
void CloseText(char* output) {
    char* const end = Advance(output, TextLength(output));
    *reinterpret_cast<volatile Half*>(end) =
        *reinterpret_cast<const volatile Half*>(NFS_AT(rdata_008A40C8));
    *reinterpret_cast<volatile char*>(Advance(end, 2)) =
        *reinterpret_cast<const volatile char*>(NFS_AT(rdata_008A40CA));
}
}

void ChunkSourceLabel::WriteExplicit(char* output, const char* source, unsigned capacity) {
    ::nfs::str::bytes::CopyPadded(output, Advance(source, 1), capacity);
    *reinterpret_cast<volatile char*>(Advance(output, capacity - 1u)) = 0;
}

void ChunkSourceLabel::WriteFile(char* output, const char* source, unsigned capacity) {
    source = Advance(source, 1);
    const unsigned budget = capacity - 8u;
    const unsigned length = TextLength(source);
    *reinterpret_cast<volatile char*>(output) = 0;
    if (Signed(length) > Signed(budget)) {
        source = Advance(source, length - budget);
        AppendEllipsis(output);
    }
    // Scan source after the output publication: source/output may overlap.
    AppendForward(output, source);
}

void ChunkSourceLabel::WriteText(char* output, const char* source, unsigned capacity) {
    unsigned length = ::nfs::str::bytes::SpanUntilAny(source,
        reinterpret_cast<const char*>(NFS_AT(lineFeedToken)));
    const unsigned budget = capacity - 0x11u;
    if (Signed(length) > Signed(budget)) length = budget;
    OpenText(output);
    if (*reinterpret_cast<const volatile char*>(Advance(source, length)) != 0) {
        ::nfs::str::bytes::AppendBounded(output, source, length);
        AppendEllipsis(output);
    } else {
        AppendForward(output, source);
    }
    CloseText(output);
}

void ChunkSourceLabel::Write(char* output, const char* source, unsigned capacity) {
    const char first = *reinterpret_cast<const volatile char*>(source);
    if (first == '=') {
        WriteExplicit(output, source, capacity);
    } else if (first == '@') {
        WriteFile(output, source, capacity);
    } else {
        WriteText(output, source, capacity);
    }
}
} // namespace nfs::lua
