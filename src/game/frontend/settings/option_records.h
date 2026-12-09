#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::frontend {

// These records describe stored options; UIOptionsScreen owns their allocations.
struct __attribute__((may_alias)) LevelSettings {
    unsigned levelWords[9];
    unsigned unk_24;
    unsigned unk_28;
    unsigned unk_2c;
    unsigned unk_30;

    void Initialize();
    bool Matches(const LevelSettings* other) const;
    void CopyFrom(const LevelSettings* source);
};

struct __attribute__((may_alias)) ControlSettings {
    unsigned char unk_00[6];
    unsigned char unk_06[2];
    unsigned flags;
    unsigned char unk_0c;
    unsigned char unk_0d;
    unsigned char unk_0e;
    unsigned char unk_0f;
    unsigned unk_10;

    void Initialize();
    bool Matches(const ControlSettings* other) const;
    void CopyFrom(const ControlSettings* source);
    void SetFlags(unsigned mask, unsigned char enabled);

    // Physical compatibility: enabling returns the mask, clearing the new flags.
    unsigned SetFlagsRegisters(const unsigned& mask, const unsigned& enabled);
};

struct __attribute__((may_alias)) PlayerSettings {
    unsigned char unk_00[7];
    unsigned char controllerVariant;
    unsigned controllerIndex;
    unsigned unk_0c;
    unsigned char unk_10;
    unsigned char unk_11;
    unsigned char unk_12;
    unsigned char unk_13;

    void Initialize();
    bool Matches(const PlayerSettings* other) const;
    void CopyFrom(const PlayerSettings* source);
    // This reset intentionally retains the selected controller and other bytes.
    void ResetDefaults();
    unsigned ControllerAttributes(const int& which,
                                  const unsigned char& overrideSelection) const;
};

struct __attribute__((may_alias)) OnlineSettings {
    unsigned unk_00;
    unsigned char unk_04;
    unsigned char unk_05[3];
    unsigned unk_08;
    unsigned char unk_0c;
    unsigned char unk_0d;
    unsigned char unk_0e;
    unsigned char unk_0f;
    unsigned char unk_10;
    unsigned char unk_11[13];
    unsigned char unk_1e[13];
    unsigned char unk_2b;
    unsigned unk_2c;
    unsigned unk_30;
    unsigned unk_34;
    unsigned char unk_38;
    unsigned char unk_39;
    unsigned char unk_3a;
    unsigned char unk_3b[3];
    unsigned char unk_3e;
    unsigned char unk_3f;
    unsigned char unk_40;
    unsigned char unk_41;
    unsigned char unk_42;
    unsigned char unk_43;
    unsigned char unk_44;
    unsigned char unk_45[7];
    unsigned unk_4c;
    unsigned unk_50;
    unsigned unk_54;
    unsigned unk_58;
    unsigned char unk_5c;
    unsigned char unk_5d;
    unsigned char unk_5e;
    unsigned char unk_5f;
    unsigned unk_60;
    unsigned char unk_64;
    unsigned char unk_65[3];
    unsigned unk_68;
    unsigned unk_6c;
    unsigned unk_70[25];
    unsigned char unk_d4[0x15];
    char accountName[0x15];
    unsigned char unk_fe[2];

    void Initialize();
    bool Matches(const OnlineSettings* other) const;
    void CopyFrom(const OnlineSettings* source);
    // Fixed profile tail: the writer advances only for fields that fit;
    // the reader skips reserved words and advances over every field.
    void* NFS_THISCALL WriteProfileTail(void* record) const;
    void* NFS_THISCALL ReadProfileTail(void* record);

    // Only the three bytes at 0x40..0x42 are reset here.
    void ResetDefaults();
};

// These stages operate between the physical argument/byte/triplet boundaries.
namespace online_profile_tail {
inline constexpr unsigned kBytes = 0x36;
inline constexpr unsigned kWordsPerRun = 5;
inline constexpr unsigned kSecondRunWord = (0x98 - 0x70) / sizeof(unsigned);
unsigned long long WriteFields(const OnlineSettings* owner, unsigned cursor,
                               unsigned end, const volatile unsigned& reserved);
unsigned long long ReadWordRuns(OnlineSettings* owner, unsigned cursor,
                                unsigned end);
}  // namespace online_profile_tail

struct __attribute__((may_alias)) DisplaySettings {
    unsigned registryVersion;
    unsigned unk_04;
    unsigned unk_08;
    unsigned unk_0c;
    unsigned unk_10;
    unsigned unk_14;
    unsigned unk_18;
    unsigned unk_1c;
    unsigned unk_20;
    unsigned unk_24;
    unsigned unk_28;
    unsigned unk_2c;
    unsigned unk_30;
    unsigned unk_34;
    unsigned unk_38;
    unsigned unk_3c;
    unsigned unk_40;
    unsigned unk_44;
    unsigned unk_48;
    unsigned unk_4c;
    unsigned unk_50;
    unsigned unk_54;
    unsigned unk_58;
    unsigned unk_5c;
    unsigned unk_60;
    unsigned unk_64;
    unsigned unk_68;
    unsigned unk_6c;
    unsigned unk_70;
    unsigned unk_74;
    unsigned unk_78;
    unsigned unk_7c;
    unsigned unk_80;

    void Initialize();
    bool Matches(const DisplaySettings* other) const;
    void CopyFrom(const DisplaySettings* source);
};

static_assert(sizeof(LevelSettings) == 0x34);
static_assert(sizeof(ControlSettings) == 0x14);
static_assert(sizeof(PlayerSettings) == 0x14);
static_assert(sizeof(OnlineSettings) == 0x100);
static_assert(sizeof(DisplaySettings) == 0x84);
static_assert(offsetof(LevelSettings, unk_24) == 0x24);
static_assert(offsetof(ControlSettings, flags) == 0x8);
static_assert(offsetof(PlayerSettings, controllerVariant) == 0x7);
static_assert(offsetof(PlayerSettings, controllerIndex) == 0x8);
static_assert(offsetof(PlayerSettings, unk_13) == 0x13);
static_assert(offsetof(OnlineSettings, unk_11) == 0x11);
static_assert(offsetof(OnlineSettings, unk_1e) == 0x1e);
static_assert(offsetof(OnlineSettings, unk_40) == 0x40);
static_assert(offsetof(OnlineSettings, unk_5c) == 0x5c);
static_assert(offsetof(OnlineSettings, unk_70) == 0x70);
static_assert(offsetof(OnlineSettings, accountName) == 0xe9);
static_assert(offsetof(OnlineSettings, unk_fe) == 0xfe);
static_assert(offsetof(DisplaySettings, unk_6c) == 0x6c);

}  // namespace nfs::frontend
