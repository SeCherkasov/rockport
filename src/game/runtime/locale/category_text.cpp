#include "game/runtime/locale/category_text.h"
#include "game/runtime/locale/locale_category_registry.h"
#include "game/memory/runtime_memory.h"
#include "game/string/byte_string.h"
#include "game/runtime/locale/locale_name_grammar.h"
#include <cstddef>

namespace nfs::dead {
void EmitEach_7d3e60(void* sink, int count, ...);
}
namespace nfs::runtime {
struct __attribute__((may_alias)) LocaleTextOutputArguments {
    const char* source;
    char** cursor;
    unsigned* remaining;
};
static_assert(sizeof(LocaleTextOutputArguments) == 12);
static_assert(offsetof(LocaleTextOutputArguments, cursor) == 4);
static_assert(offsetof(LocaleTextOutputArguments, remaining) == 8);

__attribute__((noipa)) void LocaleCategoryText::AppendIncoming(
    volatile LocaleTextOutputArguments& arguments) {
    for (;;) {
        unsigned* const room = arguments.remaining;
        if (*static_cast<volatile unsigned*>(room) == 0) return;
        const char* const source = arguments.source;
        if (*reinterpret_cast<const volatile unsigned char*>(source) == 0) return;

        char** const cursor = arguments.cursor;
        char* const destination = *static_cast<char* volatile*>(cursor);
        const char* const copySource = arguments.source;
        const unsigned char byte =
            *reinterpret_cast<const volatile unsigned char*>(copySource);
        *reinterpret_cast<volatile unsigned char*>(destination) = byte;

        // The byte store can change any of the three incoming pointer cells.
        // Each subsequent load and publication follows the native alias order.
        char** const cursorRead = arguments.cursor;
        char* const position = *static_cast<char* volatile*>(cursorRead);
        char* const next = reinterpret_cast<char*>(
            reinterpret_cast<unsigned>(position) + 1u);
        char** const cursorWrite = arguments.cursor;
        *static_cast<char* volatile*>(cursorWrite) = next;

        const char* const currentSource = arguments.source;
        arguments.source = reinterpret_cast<const char*>(
            reinterpret_cast<unsigned>(currentSource) + 1u);
        unsigned* const remainingRead = arguments.remaining;
        const unsigned count = *static_cast<volatile unsigned*>(remainingRead) - 1u;
        unsigned* const remainingWrite = arguments.remaining;
        *static_cast<volatile unsigned*>(remainingWrite) = count;
    }
}
namespace {
volatile LocaleCategorySlot& At(unsigned category) {
    return LocaleCategorySlotAt(category);
}
char* volatile& Buffer() {
    return LocaleCompositeNameBuffer();
}
} // namespace

bool LocaleCategoryText::EnsureBuffer() {
    if (Buffer() == nullptr) {
        Buffer() = static_cast<char*>(memory::runtime::Allocate(0x351));
        if (Buffer() == nullptr)
            return false;
    }
    Buffer()[0] = '\0';
    return true;
}
void LocaleCategoryText::AppendCategory(unsigned category) {
    // Native7D3BC4/BD6/BDF reads the text, name, then current buffer. The
    // appender holds those values through its three string callbacks.
    const char* const text = At(category).locale;
    const char* const name = At(category).name;
    char* const buffer = Buffer();
    dead::EmitEach_7d3e60(buffer, 3, name, LocaleGrammar().assignment, text);
}
bool LocaleCategoryText::AdjacentCategoriesMatch(unsigned category) {
    const char* const next = At(category + 1).locale;
    const char* const current = At(category).locale;
    return str::bytes::Compare(current, next) == 0;
}
char* LocaleCategoryText::Compose() {
    if (!EnsureBuffer())
        return nullptr;
    bool same = true;
    for (unsigned category = 1; ; ++category) {
        AppendCategory(category);
        if (category >= 5)
            break;
        str::bytes::Append(Buffer(), LocaleGrammar().categorySeparator);
        if (!AdjacentCategoriesMatch(category))
            same = false;
    }
    if (!same)
        return Buffer();
    memory::runtime::Release(Buffer());
    Buffer() = nullptr;
    return At(2).locale;
}
} // namespace nfs::runtime
