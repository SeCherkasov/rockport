#pragma once

#include "game/lua/state/value_stack.h"

namespace nfs::lua {

struct __attribute__((may_alias)) StringFormatArguments {
    ValueStack* volatile state;
    const char* volatile format;
    const unsigned char* volatile arguments;
};
static_assert(offsetof(StringFormatArguments, format) == 4);
static_assert(offsetof(StringFormatArguments, arguments) == 8);
static_assert(sizeof(StringFormatArguments) == 12);

// Lua's small formatter publishes its pieces on the interpreter stack. It is
// deliberately distinct from printf (including unknown conversion handling).
class StringFormat {
public:
    static const char* __attribute__((naked, noipa)) FormatV(
        ValueStack*, const char*, const unsigned char*);
    static const char* Format(ValueStack* state, const char* format, ...);
    static void PushText(const char* text, ValueStack* state);

private:
    static const char* FormatArguments(StringFormatArguments& arguments);
    static void PushBytes(ValueStack* state, const char* text, unsigned length);
    static void AdvanceTop(ValueStack* state);
};

}  // namespace nfs::lua
