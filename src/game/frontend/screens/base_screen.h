#pragma once

#include "core/original.h"

#include <cstddef>

namespace nfs::frontend {

// The shared screen prefix; derived screens retain their own storage and tables.
struct __attribute__((may_alias)) BaseScreen {
    union { unsigned table; unsigned field_0; };
    unsigned char field_4;
    unsigned char pad_5[3];
    unsigned field_8;
    union {
        struct { unsigned char field_c; unsigned char pad_d[7]; };
        struct {
            unsigned char unk_c;
            unsigned char unk_d[3];
            const char* packageName;
        };
    };
    unsigned field_14;
    unsigned field_18;
    unsigned field_1c;
    unsigned char field_20;
    unsigned char pad_21[3];
    union { void* textInputRecord; void* field_24; };
    union { unsigned char textInputPhase; unsigned char field_28; };
    unsigned char unk_29[3];

    void Initialize(void* setup);
    BaseScreen* __attribute__((force_align_arg_pointer))
    InitializeDerived(void* setup, unsigned derivedTable);
    unsigned Destroy();
    static unsigned NFS_THISCALL DestroyStorage(void* storage)
        __attribute__((force_align_arg_pointer));
    static BaseScreen* NFS_THISCALL DeleteStorage(BaseScreen*, unsigned)
        __attribute__((naked, noipa));
    void RefreshInputAnnouncements();
    void BeginTextInput(unsigned key, unsigned modeWord, const char* text,
                        unsigned unusedWord, int limit);
    void EndTextInput();
    char* GetEditedString();
    bool CheckKeyboard(unsigned key);
    void* ShowJoinDialog(int result);
};

static_assert(sizeof(BaseScreen) == 0x2c);
static_assert(offsetof(BaseScreen, table) == 0);
static_assert(offsetof(BaseScreen, field_4) == 4);
static_assert(offsetof(BaseScreen, field_8) == 8);
static_assert(offsetof(BaseScreen, field_c) == 0xc);
static_assert(offsetof(BaseScreen, pad_d) == 0xd);
static_assert(offsetof(BaseScreen, packageName) == 0x10);
static_assert(offsetof(BaseScreen, field_14) == 0x14);
static_assert(offsetof(BaseScreen, field_18) == 0x18);
static_assert(offsetof(BaseScreen, field_1c) == 0x1c);
static_assert(offsetof(BaseScreen, field_20) == 0x20);
static_assert(offsetof(BaseScreen, field_24) == 0x24);
static_assert(offsetof(BaseScreen, field_28) == 0x28);

}  // namespace nfs::frontend
