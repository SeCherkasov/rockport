#pragma once

#include <cstddef>

namespace nfs::input {

// Device and effect identifiers share the native four-word representation.
struct __attribute__((may_alias)) NativeGuid {
    unsigned words[4];

    bool Equals(const volatile NativeGuid& other) const volatile;
};

static_assert(sizeof(NativeGuid) == 0x10);
static_assert(offsetof(NativeGuid, words) == 0);

}  // namespace nfs::input
