#include "game/lua/state/call_frame_storage.h"
#include "game/text/percent_text.h"
#include "game/string/byte_string.h"
#include "game/lua/strings/string_format.h"

#include "game/lua/strings/interned_string.h"
#include "game/lua/strings/value_concatenation.h"
#include "core/fill.h"
#include "core/original_data/shared/objects.h"

#include <cstdarg>

namespace nfs::lua {

namespace {
struct __attribute__((may_alias)) FormatStack {
    unsigned char unk_00[8];
    Value* volatile top;
    Value* volatile base;
    unsigned char unk_10[8];
    Value* volatile last;
};
static_assert(offsetof(FormatStack, last) == 0x18);
Value* Offset(Value* value, unsigned bytes) {
    return reinterpret_cast<Value*>(reinterpret_cast<unsigned>(value) + bytes);
}
}

void StringFormat::AdvanceTop(ValueStack* state) {
    auto& stack = *reinterpret_cast<FormatStack*>(state);
    const unsigned available = reinterpret_cast<unsigned>(stack.last) -
                               reinterpret_cast<unsigned>(stack.top);
    if (static_cast<int>(available) <= 8) CallFrameStorage::GrowValues(state, 1);
    stack.top = Offset(stack.top, 8);
}

void StringFormat::PushBytes(ValueStack* state, const char* text, unsigned length) {
    auto* const slot = static_cast<volatile Value*>(
        static_cast<volatile ValueStack*>(state)->top);
    // Retain this destination across interning; the callee may move the stack.
    slot->kind = 4;
    slot->payload = reinterpret_cast<unsigned>(InternedString::Intern(state, text, length));
    AdvanceTop(state);
}

// 0x006075E0: the tag is visible even during the inline strlen walk.
void StringFormat::PushText(const char* text, ValueStack* state) {
    auto* const slot = static_cast<volatile Value*>(
        static_cast<volatile ValueStack*>(state)->top);
    slot->kind = 4;
    const unsigned length = nfs::TextLength(text);
    slot->payload = reinterpret_cast<unsigned>(InternedString::Intern(state, text, length));
    AdvanceTop(state);
}

const char* StringFormat::FormatV(ValueStack*, const char*, const unsigned char*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&StringFormat::FormatArguments) : "memory");
}

// 0x00613130: only state is read at entry. The original format and argp
// cells are read later, after allocation/growth and strchr respectively.
const char* StringFormat::FormatArguments(StringFormatArguments& incoming) {
    ValueStack* const state = incoming.state;
    unsigned pieces = 1;
    PushBytes(state, reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)), 0);
    const char* format = incoming.format;
    const char* mark = ::nfs::str::bytes::Find(format, '%');
    const unsigned char* cursor = mark != nullptr ? incoming.arguments : nullptr;
    while (mark != nullptr) {
        PushBytes(state, format, static_cast<unsigned>(mark - format));
        auto* const slot = static_cast<volatile Value*>(
            static_cast<volatile ValueStack*>(state)->top);
        switch (mark[1]) {
        case 's': {
            const char* const text = *reinterpret_cast<const char* const volatile*>(cursor);
            cursor += 4;
            PushText(text, state);
            break;
        }
        case 'c': {
            char text[2];
            text[0] = *static_cast<const volatile unsigned char*>(cursor);
            text[1] = 0;
            cursor += 4;
            slot->kind = 4;
            slot->payload = reinterpret_cast<unsigned>(InternedString::Intern(
                state, text, nfs::TextLength(text)));
            AdvanceTop(state);
            break;
        }
        case 'd': {
            slot->kind = 3;
            // The original FILD occurs after publishing the tag. Keep that
            // order even when the borrowed argument aliases the destination.
            asm volatile("fildl %1\n\tfstps %0"
                         : "=m"(slot->payload)
                         : "m"(*reinterpret_cast<const volatile int*>(cursor)) : "st", "memory");
            cursor += 4;
            AdvanceTop(state);
            break;
        }
        case 'f': {
            slot->kind = 3;
            asm volatile("fldl %1\n\tfstps %0"
                         : "=m"(slot->payload)
                         : "m"(*reinterpret_cast<const volatile double*>(cursor)) : "st", "memory");
            cursor += 8;
            AdvanceTop(state);
            break;
        }
        case '%':
            slot->kind = 4;
            slot->payload = reinterpret_cast<unsigned>(InternedString::Intern(
                state, ::nfs::text::PercentSuffix(), 1));
            AdvanceTop(state);
            break;
        default:
            break;
        }
        pieces += 2;
        format = mark + 2;
        mark = ::nfs::str::bytes::Find(format, '%');
    }
    // Native stores the string tag before walking the tail's bytes.
    PushText(format, state);
    auto& stack = *reinterpret_cast<FormatStack*>(state);
    const unsigned distance = reinterpret_cast<unsigned>(stack.top) -
                              reinterpret_cast<unsigned>(stack.base);
    ValueConcatenation::Run(state, static_cast<int>(pieces + 1),
                            (static_cast<int>(distance) >> 3) - 1);
    stack.top = Offset(stack.top, 0u - pieces * 8u);
    const auto* const result = static_cast<const volatile Value*>(Offset(stack.top, 0xfffffff8u));
    return reinterpret_cast<const char*>(result->payload) + sizeof(InternedString);
}

const char* StringFormat::Format(ValueStack* state, const char* format, ...) {
    va_list arguments;
    va_start(arguments, format);
    const char* const answer = FormatV(state, format,
        reinterpret_cast<const unsigned char*>(arguments));
    va_end(arguments);
    return answer;
}
}  // namespace nfs::lua
