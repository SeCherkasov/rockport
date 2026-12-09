#include "game/runtime/text_double_parser.h"
#include "game/string/formatting/formatter.h"
#include "game/runtime/locale/characters.h"
#include "game/lua/values/scalar_text_conversion.h"

#include "game/lua/strings/interned_string.h"
#include "game/lua/original_data/objects.h"


namespace nfs::lua {
namespace {
// Keep the CRT's raw ST0 result until the native float rounding boundary.
void __attribute__((noipa, optimize("no-omit-frame-pointer")))
ReadRounded(const char* text, volatile unsigned* endCell, float* rounded) {
    asm volatile("pushl %%edi\n\tpushl %%esi\n\tcall %P0\n\t"
                 "fstps (%%ebx)\n\taddl $8,%%esp"
                 :: "i"(&runtime::TextDoubleParser::Parse), "S"(text), "D"(endCell), "b"(rounded)
                 : "eax", "ecx", "edx", "cc", "memory",
                   "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

// This scratch buffer owns only formatter output; the incoming cells remain
// borrowed separately. Keep the source float and formatter double x87 packet.
struct NumberTextBuffer {
    char characters[32];

    void __attribute__((noipa, optimize("no-omit-frame-pointer")))
    Format(const volatile unsigned* payload) {
        asm volatile("flds (%%esi)\n\tsubl $8,%%esp\n\tfstpl (%%esp)\n\t"
                     "pushl %0\n\tpushl %%edi\n\tcall %P1\n\taddl $16,%%esp"
                     :: "i"(&::nfs::copy::raw::rdata_008A461C[0]),
                        "i"(&::nfs::str::format::PrintfFormatter::PrintBuffer), "S"(payload), "D"(characters)
                     : "eax", "ecx", "edx", "cc", "memory",
                       "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    }

    unsigned ByteLength() const {
        unsigned length = 0;
        const volatile char* const bytes = characters;
        while (bytes[length] != '\0') ++length;
        return length;
    }
};
static_assert(sizeof(NumberTextBuffer) == 32);
}  // namespace

// These records describe the original two-word cdecl argument cells, not copies.
// Parse deliberately lends its first cell to the CRT as an end-pointer output.
struct __attribute__((may_alias)) ScalarTextConversion::ParsePacket {
    unsigned textOrEndAddress;
    unsigned resultAddress;

    bool HasOnlyTrailingWhitespace(const char* originalText) volatile {
        auto* end = reinterpret_cast<const char*>(textOrEndAddress);
        if (end == originalText) return false;
        while (::nfs::runtime::LocaleCharacters::IsWhitespace(
                   static_cast<unsigned char>(*end)) != 0) {
            end = reinterpret_cast<const char*>(textOrEndAddress + 1u);
            textOrEndAddress = reinterpret_cast<unsigned>(end);
        }
        end = reinterpret_cast<const char*>(textOrEndAddress);
        return *end == '\0';
    }
};

struct __attribute__((may_alias)) ScalarTextConversion::ConversionPacket {
    unsigned stateAddress;
    unsigned valueAddress;
};

int ScalarTextConversion::ParseIncoming(volatile ParsePacket* arguments) {
    static_assert(sizeof(ParsePacket) == 8);
    static_assert(offsetof(ParsePacket, textOrEndAddress) == 0);
    static_assert(offsetof(ParsePacket, resultAddress) == 4);
    const auto* const text = reinterpret_cast<const char*>(arguments->textOrEndAddress);
    float rounded;
    ReadRounded(text, &arguments->textOrEndAddress, &rounded);
    if (!arguments->HasOnlyTrailingWhitespace(text)) return 0;
    // The destination is read from its actual cell only on the success path.
    asm volatile("flds %0\n\tmovl 4(%%esi),%%eax\n\tfstps (%%eax)"
                 :: "m"(rounded), "S"(arguments) : "eax", "memory", "st");
    return 1;
}

int ScalarTextConversion::ConvertIncoming(volatile ConversionPacket* arguments) {
    static_assert(sizeof(ConversionPacket) == 8);
    static_assert(offsetof(ConversionPacket, stateAddress) == 0);
    static_assert(offsetof(ConversionPacket, valueAddress) == 4);
    auto* const value = reinterpret_cast<volatile Value*>(arguments->valueAddress);
    if (value->kind != 3) return 0;
    NumberTextBuffer text;
    text.Format(&value->payload);
    value->kind = 4;
    const unsigned length = text.ByteLength();
    auto* const state = reinterpret_cast<ValueStack*>(arguments->stateAddress);
    InternedString* const string = InternedString::Intern(state, text.characters, length);
    value->payload = reinterpret_cast<unsigned>(string);
    return 1;
}

unsigned ScalarTextConversion::TextLength(ValueStack* state, int index) {
    Value* value;
    if (index > 0) {
        auto& stack = *static_cast<volatile ValueStack*>(state);
        const unsigned address = reinterpret_cast<unsigned>(stack.base)
            + static_cast<unsigned>(index) * 8u - 8u;
        value = reinterpret_cast<Value*>(address);
        if (address >= reinterpret_cast<unsigned>(stack.top)) return 0;
    } else {
        value = state->PseudoIndex(index);
    }
    if (value == nullptr) return 0;
    auto& held = *static_cast<volatile Value*>(value);
    if (held.kind != 4 && ConvertNumber(state, value) == 0) return 0;
    const auto* const text = reinterpret_cast<const InternedString*>(held.payload);
    return text->byteLength;
}

}  // namespace nfs::lua
