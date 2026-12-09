#include "game/script/speedscript.h"
#include "game/memory/runtime_memory.h"

#include <bit>
#include <cstdlib>

#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/script/original_data/objects.h"

namespace nfs::script {
namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x00652AD0 -- a tail jump into the CRT allocator at 0x007C66D0. cdecl, one
// stack word.

constexpr auto kIncludeScript = NFS_DATA_LOCATION(rdata_00894254);   // "INCLUDESCRIPT:"

// The object keeps its text buffers as the first word of each 0x54-byte block,
// and a record names its block by the byte at +0x00. Block zero starts at
// +0x54, so the index is taken plus one, exactly as the original's
// `imul ecx,ecx,0x54` over an incremented byte does.
char* BufferOf(void* self, unsigned index) {
    return At<char*>(self, (index + 1u) * 0x54u);
}

// One parsed token. Twelve bytes, and the original zeroes all twelve before
// filling three of the fields.
struct Record {
    unsigned char buffer;   // +0x00 -- which text block the offset is into
    unsigned char label;    // +0x01 -- the token ended in ':'
    unsigned short span;    // +0x02 -- filled by the backward pass at the end
    int offset;             // +0x04 -- where in that block the token starts
    unsigned short kind;    // +0x08 -- what 0x00461C20 called it
    unsigned short pad;
};
static_assert(sizeof(Record) == 12, "the original strides records by twelve");

int SignedWord(unsigned word) { return std::bit_cast<int>(word); }

void PrepareTextAndEntries(void* self, const char* name, const void* source, int size) {
    if (name == nullptr || size < 0 || (size > 0 && source == nullptr)) {
        std::abort();
    }
    auto* const script = static_cast<::nfs::script::SpeedScript*>(self);
    script->field_164 = 0u;
    At<int>(self, 0x00) = 1;

    {
        char* out = reinterpret_cast<char*>(static_cast<unsigned char*>(self) + 4);
        const char* in = name;
        // 461D21..461D30 copied without a limit into the 80-byte name
        // before the text-buffer pointer at +54. Reserve the final NUL.
        unsigned copied = 0;
        while (copied < 79u && *in != '\0') {
            *out = *in;
            in = ::nfs::Opaque(in) + 1;
            out = ::nfs::Opaque(out) + 1;
            ++copied;
        }
        *out = '\0';
    }

    char* const buffer = static_cast<char*>(
        ::nfs::memory::runtime::Allocate(static_cast<unsigned>(size) + 1u));
    if (buffer == nullptr) {
        std::abort();
    }
    script->field_54 = buffer;
    script->field_154 = 0;
    script->field_158 = 0;
    ::nfs::StoreWord(self, 0x15cu, 0);
    SpeedScript::ReserveEntries(self, size / 16 + 0x20);
    script->field_160 = 0;
}

// These out-cells belong to the public Init frame, including recursive includes.
struct ParseState {
    void* self;
    const char* source;
    int size;
    int consumed = 0;
    int kind = 1;
    int offset = 0;
};

void ParseAndPublishEntries(ParseState& state) {
    void* const self = state.self;
    auto* const script = static_cast<SpeedScript*>(self);
    const char* const source = state.source;
    const int size = state.size;
    int& consumed = state.consumed;
    int& kind = state.kind;
    int& offset = state.offset;
    unsigned char more = SpeedScript::ReadNextToken(
        self, script->field_54, static_cast<const char*>(source), size,
        &consumed, &kind);

    while (more != 0) {
        char* const token = script->field_54 + offset;
        int length = 0;
        if (token != nullptr && *token != '\0') {
            // Walked, not measured: the original counts the bytes itself at
            // 0x00461DC0 (`inc ebp; test al,al; jne`) and calls nothing. Spelt
            // as a plain loop, GCC folds it back into a `strlen` call.
            length = static_cast<int>(::nfs::TextLength(token));
        }

        Record* const record = static_cast<Record*>(SpeedScript::AppendZeroedEntry(self));
        record->kind = static_cast<unsigned short>(kind);
        record->offset = offset;

        if (token[length - 1] == ':') {
            record->label = 1u;
            for (int i = 0; i < length; ++i) {
                signed char ch = static_cast<signed char>(token[i]);
                if (ch >= 'a' && ch <= 'z') {
                    ch = static_cast<signed char>(ch & 0x5f);
                }
                token[i] = static_cast<char>(ch);
            }
        }

        const int next = SignedWord(static_cast<unsigned>(offset) +
                                    static_cast<unsigned>(length) + 1u);

        if (script->field_154 >= 2 && record->label == 0u &&
            record[-1].label != 0u) {
            const unsigned previousBuffer = record[-1].buffer;
            const int previousOffset = record[-1].offset;
            const char* const previous =
                BufferOf(self, previousBuffer) + previousOffset;
            if (previous != nullptr) {
                const char* left = previous;
                const char* right = reinterpret_cast<const char*>(NFS_LOCATION_ADDRESS(kIncludeScript));
                char a;
                char b;
                for (;;) {
                    a = *left;
                    b = *right;
                    left = ::nfs::Opaque(left) + 1;
                    right = ::nfs::Opaque(right) + 1;
                    if (a == '\0' || b == '\0' || a != b) {
                        break;
                    }
                }
                if (static_cast<int>(static_cast<signed char>(a)) -
                        static_cast<int>(static_cast<signed char>(b)) ==
                    0) {
                    SpeedScript::LoadIncluded(
                        self, BufferOf(self, record->buffer) + record->offset);
                }
            }
        }

        offset = next;
        more = SpeedScript::ReadNextToken(
            self, script->field_54 + offset, static_cast<const char*>(source),
            size, &consumed, &kind);
    }
}

void PublishLabelSpans(void* self) {
    auto* const script = static_cast<SpeedScript*>(self);
    int nextLabel = script->field_154;
    for (int i = SignedWord(static_cast<unsigned>(nextLabel) - 1u); i >= 0; --i) {
        Record* const record = At<Record*>(self, 0x15c) + i;
        record->span = static_cast<unsigned short>(static_cast<unsigned>(nextLabel) -
                                                   static_cast<unsigned>(i));
        if ((At<Record*>(self, 0x15c) + i)->label != 0u) {
            nextLabel = i;
        }
    }
}
}  // namespace

// 461D00: prepare owned text, publish tokens/includes, then backfill label spans.
void NFS_THISCALL SpeedScript::Init(void* self, const char* name,
                                   const void* source, int size) {
    PrepareTextAndEntries(self, name, source, size);
    ParseState state{self, static_cast<const char*>(source), size};
    ParseAndPublishEntries(state);
    PublishLabelSpans(self);
}
}  // namespace nfs::script

NFS_BIND_CODE(0x00461d00, nfs::script::SpeedScript::Init);
NFS_DIAGNOSTIC_CODE(0x00461d00, nfs::script::SpeedScript::Init);
