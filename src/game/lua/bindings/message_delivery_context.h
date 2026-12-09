#pragma once

#include <cstddef>

namespace nfs::lua {
struct ValueStack;
using MessageTableBuilder = void(ValueStack* state, void* message);

// Proven delivery prefix only: no allocation size or constructor is implied.
struct __attribute__((may_alias)) MessageDeliveryContext {
    unsigned char unk_00[0x1c];
    void* volatile message;
    MessageTableBuilder* volatile builder;
    unsigned char volatile tableReady;
    unsigned char unk_25[3];
    ValueStack* volatile state;

    static void BuildEmptyTable(ValueStack* state, void*);
    void EnsureTable();

private:
    void PushNilArgument();
};
static_assert(offsetof(MessageDeliveryContext, message) == 0x1c);
static_assert(offsetof(MessageDeliveryContext, builder) == 0x20);
static_assert(offsetof(MessageDeliveryContext, tableReady) == 0x24);
static_assert(offsetof(MessageDeliveryContext, state) == 0x28);
} // namespace nfs::lua
