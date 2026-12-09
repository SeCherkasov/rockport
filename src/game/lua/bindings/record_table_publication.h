#pragma once

#include "game/lua/state/value_stack.h"

namespace nfs::lua {

// The record pointer is read from the original caller after table/key callbacks.
struct __attribute__((may_alias)) RecordPublicationArguments {
    ValueStack* volatile state;
    const void* volatile record;
};
static_assert(offsetof(RecordPublicationArguments, record) == 4);
static_assert(sizeof(RecordPublicationArguments) == 8);

class RecordTablePublication final {
public:
    static void __attribute__((noipa)) Signed(
        const RecordPublicationArguments& arguments, const char* key);
    static void __attribute__((noipa)) Unsigned(
        const RecordPublicationArguments& arguments, const char* key);
    static void __attribute__((noipa)) NumberBits(
        const RecordPublicationArguments& arguments, const char* key);
    static void __attribute__((noipa)) Flag(
        const RecordPublicationArguments& arguments, const char* key);
    static void __attribute__((noipa)) OptionalText(
        const RecordPublicationArguments& arguments);
};

}  // namespace nfs::lua
