#include "game/string/byte_string.h"
#include "game/runtime/locale/locale_category_registry.h"
#include "game/runtime/locale/locale_request.h"
#include "game/runtime/locale/locale_name.h"
#include "game/runtime/locale/locale_category.h"
#include "game/runtime/locale/category_text.h"
#include "game/memory/runtime_memory.h"
#include "game/runtime/locale/locale_name_grammar.h"

namespace nfs::runtime {
namespace {
volatile LocaleCategorySlot& At(int category) {
    return LocaleCategorySlotAt(static_cast<unsigned>(category));
}
char* volatile& CompositeText() {
    return LocaleCompositeNameBuffer();
}
const char* Advance(const char* pointer, unsigned bytes) {
    return reinterpret_cast<const char*>(reinterpret_cast<unsigned>(pointer) + bytes);
}
unsigned char ReadByte(const char* text) {
    return *reinterpret_cast<const volatile unsigned char*>(text);
}
void Terminate(char* name, unsigned length) {
    *reinterpret_cast<volatile unsigned char*>(reinterpret_cast<unsigned>(name) + length) = 0;
}
} // namespace

char* LocaleRequest::SelectCategory(const volatile LocaleRequestArguments& input) {
    if (input.wanted != nullptr) {
        const char* const wanted = input.wanted;
        const int category = input.category;
        return LocaleCategory::Apply(category, wanted);
    }
    return At(input.category).locale;
}

char* LocaleRequest::ApplyComposite(const char* cursor, char* name) {
    unsigned succeeded = 0;
    do {
        const char* const separator = str::bytes::FindAny(cursor, LocaleGrammar().categoryNameTerminators);
        if (separator == nullptr)
            return nullptr;
        const unsigned nameLength = reinterpret_cast<unsigned>(separator) -
                                    reinterpret_cast<unsigned>(cursor);
        if (nameLength == 0 || ReadByte(separator) == ';')
            return nullptr;

        int category = 1;
        for (; category <= 5; ++category) {
            const char* const candidate = At(category).name;
            if (nfs::str::bytes::ComparePrefix(candidate, cursor, nameLength) == 0) {
                // Comparison may change the table. Native reloads the name
                // before measuring it, rather than measuring candidate.
                const char* const currentName = At(category).name;
                if (nameLength == str::bytes::Length(currentName))
                    break;
            }
        }

        const char* const value = Advance(separator, 1);
        const unsigned valueLength = str::bytes::SpanUntilAny(value, LocaleGrammar().categorySeparator);
        if (valueLength == 0 && ReadByte(value) != ';')
            return nullptr;
        if (category <= 5) {
            str::bytes::CopyPadded(name, value, valueLength);
            Terminate(name, valueLength);
            if (LocaleCategory::Apply(category, name) != nullptr)
                ++succeeded;
        }
        cursor = Advance(value, valueLength);
        if (ReadByte(cursor) != 0)
            cursor = Advance(cursor, 1);
        // A distinct fresh read follows the optional advance.
    } while (ReadByte(cursor) != 0);
    return succeeded != 0 ? LocaleCategoryText::Compose() : nullptr;
}

char* LocaleRequest::ApplyPlain(const volatile LocaleRequestArguments& input, char* name) {
    // Native reads the category as an unused fifth outgoing word before
    // loading wanted. Expand's proven signature consumes only four words.
    const int category = input.category;
    (void)category;
    const char* const wanted = input.wanted;
    char* const expanded = const_cast<char*>(LocaleName::Expand(
        wanted, name, nullptr, nullptr));
    if (expanded == nullptr)
        return nullptr;

    unsigned succeeded = 0;
    bool allSucceeded = true;
    for (int categoryIndex = 1; categoryIndex <= 5; ++categoryIndex) {
        const char* const current = At(categoryIndex).locale;
        if (str::bytes::Compare(name, current) == 0) {
            ++succeeded;
        } else if (LocaleCategory::Apply(categoryIndex, name) != nullptr) {
            ++succeeded;
        } else {
            allSucceeded = false;
        }
    }
    if (allSucceeded) {
        // Compose may replace the cached string. The release argument is a
        // fresh read, while the answer survives both Compose and Release.
        char* const result = LocaleCategoryText::Compose();
        memory::runtime::Release(CompositeText());
        CompositeText() = nullptr;
        return result;
    }
    return succeeded != 0 ? LocaleCategoryText::Compose() : nullptr;
}

char* LocaleRequest::Dispatch(const volatile LocaleRequestArguments& input, char* name) {
    if (input.category != 0)
        return SelectCategory(input);
    if (input.wanted == nullptr)
        return LocaleCategoryText::Compose();
    // Each byte has its own fresh original wanted-pointer load, as in the
    // native prefix checks. Composite subsequently holds its cursor.
    if (ReadByte(input.wanted) == 'L' &&
        ReadByte(Advance(input.wanted, 1)) == 'C' &&
        ReadByte(Advance(input.wanted, 2)) == '_') {
        return ApplyComposite(input.wanted, name);
    }
    return ApplyPlain(input, name);
}
} // namespace nfs::runtime
