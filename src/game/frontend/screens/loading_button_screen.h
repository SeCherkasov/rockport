#pragma once

#include <cstddef>

namespace nfs::frontend {

// The observed screen prefix, not an allocation-size declaration.
struct __attribute__((may_alias)) LoadingButtonScreen {
    union { unsigned table; void* field_0; };
    unsigned char unk_4[0xc];
    union { const char* packageName; void* field_10; };
    unsigned char unk_14[0x18];
    union { unsigned unk_2c; unsigned field_2c; };
    union { unsigned unk_30; unsigned field_30; };
    union { unsigned textureKey; void* field_34; };

    LoadingButtonScreen* Initialize(volatile unsigned& setupCell);
    void Destroy();
    void RefreshButtons();
};

static_assert(offsetof(LoadingButtonScreen, table) == 0);
static_assert(offsetof(LoadingButtonScreen, packageName) == 0x10);
static_assert(offsetof(LoadingButtonScreen, unk_2c) == 0x2c);
static_assert(offsetof(LoadingButtonScreen, unk_30) == 0x30);
static_assert(offsetof(LoadingButtonScreen, textureKey) == 0x34);

}  // namespace nfs::frontend
