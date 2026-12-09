#pragma once

#include <cstddef>

namespace nfs::input {

// Registered interface prefix; the external member has its own lifecycle.
struct __attribute__((may_alias)) PlayerInterface {
    void Initialize(void* registry);
    void Destroy();

    unsigned table;
    void* registrationList;
    void* member[2];
};

static_assert(sizeof(PlayerInterface) == 0x10);
static_assert(offsetof(PlayerInterface, member) == 8);

}  // namespace nfs::input
