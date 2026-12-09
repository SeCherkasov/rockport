#pragma once

#include <cstddef>
#include "game/lua/state/value_stack.h"

namespace nfs::lua {

// Pieces are Lua stack values; storage holds the not-yet-published bytes.
struct __attribute__((may_alias)) TextBuffer {
    char* cursor;
    unsigned pieceCount;
    ValueStack* state;
    char storage[0x200];

    static int Flush(TextBuffer* self);
    static int __attribute__((naked, noipa)) FlushEntry();  // ESI, no stack arguments.
    static void __attribute__((naked, noipa)) Coalesce(TextBuffer* self);
    static char* Prepare(TextBuffer* self);
    static void __attribute__((naked, noipa)) Append(TextBuffer* self, const char* text,
                                                   unsigned length);
    static void __attribute__((naked, noipa)) AppendText(TextBuffer* self, const char* text);
    static void Finish(TextBuffer* self);
    static void __attribute__((naked, noipa)) AppendTop(TextBuffer* self);

private:
    static void CoalesceArgument(volatile unsigned* bufferCell);
    static void AppendArguments(volatile unsigned* arguments);
    static void AppendTextArguments(volatile unsigned* arguments);
    static void AppendTopArgument(volatile unsigned* bufferCell);
    static void __attribute__((naked, noipa)) CopyTopAndPop(volatile unsigned* bufferCell,
        TextBuffer* heldBuffer, const char* text, unsigned length, ValueStack* heldState);
    static void __attribute__((naked, noipa)) Publish(TextBuffer* self, unsigned length);
    static void __attribute__((naked, noipa)) PublishAndCoalesce(TextBuffer* self,
                                                               unsigned length);
    static void __attribute__((naked, noipa)) CountAndCoalesce(TextBuffer* self);
};

static_assert(offsetof(TextBuffer, cursor) == 0);
static_assert(offsetof(TextBuffer, pieceCount) == 4);
static_assert(offsetof(TextBuffer, state) == 8);
static_assert(offsetof(TextBuffer, storage) == 0xc);
static_assert(sizeof(TextBuffer) == 0x20c);

}  // namespace nfs::lua
