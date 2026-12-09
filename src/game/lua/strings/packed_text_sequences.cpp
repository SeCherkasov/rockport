#include "game/lua/strings/packed_text_sequences.h"
#include "game/lua/strings/interned_string.h"

#include "game/runtime/locale/collation.h"

namespace nfs::lua {
namespace {
unsigned TextLength(const char* text) {
    const volatile unsigned char* cursor =
        reinterpret_cast<const volatile unsigned char*>(text);
    unsigned length = 0;
    while (*cursor != 0) {
        ++cursor;
        ++length;
    }
    return length;
}

bool SameName(const char* first, const char* second) {
    const volatile unsigned char* a =
        reinterpret_cast<const volatile unsigned char*>(first);
    const volatile unsigned char* b =
        reinterpret_cast<const volatile unsigned char*>(second);
    for (;;) {
        const unsigned char left = *a;
        const unsigned char right = *b;
        if (left != right) return false;
        if (left == 0) return true;
        ++a;
        ++b;
    }
}
}  // namespace

int PackedTextSequences::Compare(const InternedString* first,
                                 const InternedString* second) {
    unsigned firstRemaining = first->byteLength;
    unsigned secondRemaining = second->byteLength;
    const char* a = reinterpret_cast<const char*>(first) + sizeof(InternedString);
    const char* b = reinterpret_cast<const char*>(second) + sizeof(InternedString);
    for (;;) {
        const int order = runtime::LocaleCollation::Collate(b, a);
        if (order != 0) return order;

        const unsigned length = TextLength(b);
        if (length == firstRemaining) return length != secondRemaining ? 1 : 0;
        if (length == secondRemaining) return -1;

        const unsigned step = length + 1u;
        a += step;
        b += step;
        secondRemaining -= step;
        firstRemaining -= step;
    }
}

int PackedTextSequences::FindName(const char* name, const char* const* names) {
    unsigned index = 0;
    const char* entry = names[0];
    while (entry != nullptr) {
        if (SameName(entry, name)) return static_cast<int>(index);
        entry = names[index + 1u];
        ++index;
    }
    return -1;
}
}  // namespace nfs::lua
