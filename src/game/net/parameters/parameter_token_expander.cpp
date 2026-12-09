#include "game/net/parameters/parameter_token_expander.h"
#include "game/net/parameters/parameter_lookup.h"
#include "game/net/parameters/parameter_value_reader.h"
#include "game/net/parameters/escaped_parameter.h"
#include "game/string/byte_string.h"
#include "game/memory/byte_memory.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {
namespace {

// One byte read through inline asm, so that GCC cannot recognise the walks
// below and emit calls to `strlen`: the original makes no call there, and the
// original spells every one of these walks out inline.
inline unsigned ReadByte(const char* at) {
    unsigned value;
    __asm__ volatile("movzbl (%1), %0" : "=r"(value) : "r"(at) : "memory");
    return value;
}

unsigned TextLength(const char* text) {
    const char* cursor = text;
    while (ReadByte(cursor) != 0u) {
        ++cursor;
    }
    return static_cast<unsigned>(cursor - text);
}

void CopyForward(void* destination, const void* source, unsigned count) {
    void* out = destination;
    const void* in = source;
    unsigned left = count;
    __asm__ volatile("rep movsb" : "+D"(out), "+S"(in), "+c"(left) : : "memory");
}

// The source and line are borrowed for the operation. Replacement buffers live
// through both overlapping copies and are reused when the scan restarts.
class TokenExpansion {
public:
    TokenExpansion(char* text, int capacity, const char* fields)
        : line(text), room(capacity), source(fields),
          find(::nfs::str::bytes::Find) {}

    bool FindToken() {
        first = find(line, '$');
        if (first == nullptr) { return false; }
        second = find(first + 1, '$');
        return second != nullptr;
    }

    bool PrepareReplacement() {
        const int nameLength = static_cast<int>(second - first) - 1;
        if (nameLength >= 0x80) { return false; }
        CopyForward(name, first + 1, static_cast<unsigned>(nameLength));
        name[nameLength] = 0;

        // The old int local only transported the complete lookup reply into
        // Read's first word. Keep it a borrowed pointer, including null.
        const char* const found = ParameterLookup::Find(source, name);
        ParameterValueReader::Read(
            found, rendered, 0x80,
            reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)));
        ::nfs::net::PutEscapedParameter(name, __builtin_bit_cast(int, static_cast<unsigned>(0x80u)), nullptr, rendered);

        kept = static_cast<int>(TextLength(name));
        // This is a signed-byte comparison: high bytes are trimmed too.
        while (kept > 0 && static_cast<signed char>(name[kept - 1]) <= 0x20) {
            --kept;
            name[kept] = 0;
        }
        return true;
    }

    bool Rewrite() {
        char* tail = second + TextLength(second);
        if (static_cast<int>(tail - line) + kept >= room) { return false; }

        // Move the tail, including its terminator, before copying the answer.
        ::nfs::memory::Copy(first + kept, second + 1,
                                           static_cast<unsigned>(tail - second));
        CopyForward(first, name, static_cast<unsigned>(kept));
        return true;
    }

private:
    using FindFn = char*(const char*, int);
    char* line;
    int room;
    const char* source;
    FindFn* const find;
    char name[0x80];
    char rendered[0x84];
    char* first;
    char* second;
    int kept;
};

}  // namespace

// 0x00842780: cdecl3, void, plain RET. Restart from the beginning after each
// rewrite so a replacement can itself contain a token. No recursion limit is
// added to the existing expansion policy.
void ParameterTokenExpander::Expand(char* line, int room, const char* source) {
    TokenExpansion expansion{line, room, source};
    while (expansion.FindToken()) {
        if (!expansion.PrepareReplacement()) { return; }
        if (!expansion.Rewrite()) { return; }
    }
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00842780, nfs::net::ParameterTokenExpander::Expand);
NFS_DIAGNOSTIC_CODE(0x00842780, nfs::net::ParameterTokenExpander::Expand);
