#include "game/frontend/settings/controller_action_map.h"
#include "game/race/session/session_race_settings.h"
#include "game/text/game_language.h"
#include "game/frontend/settings/live_display_settings.h"

#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
alignas(16) constinit LiveDisplaySettingsStorage NFS_COPY_NAME(liveDisplaySettingsStorage) = {
    {
        .registryVersion = 0x1u,
        .unk_04 = 0x84u,
        .unk_08 = 0x0u,
        .unk_0c = 0x0u,
        .unk_10 = 0x1u,
        .unk_14 = 0x0u,
        .unk_18 = 0x0u,
        .unk_1c = 0x0u,
        .unk_20 = 0x1u,
        .unk_24 = 0x0u,
        .unk_28 = 0x0u,
        .unk_2c = 0x1u,
        .unk_30 = 0x0u,
        .unk_34 = 0x1u,
        .unk_38 = 0x1u,
        .unk_3c = 0x1u,
        .unk_40 = 0x0u,
        .unk_44 = 0x0u,
        .unk_48 = 0x0u,
        .unk_4c = 0x0u,
        .unk_50 = 0x0u,
        .unk_54 = 0x0u,
        .unk_58 = 0x0u,
        .unk_5c = 0x1u,
        .unk_60 = 0x1u,
        .unk_64 = 0x1u,
        .unk_68 = 0x0u,
        .unk_6c = 0x0u,
        .unk_70 = 0x1u,
        .unk_74 = 0x0u,
        .unk_78 = 0x0u,
        .unk_7c = 0x0u,
        .unk_80 = 0x0u,
    },
    {0x0u, 0x1u, 0x84u},
};
}  // namespace nfs::frontend

// Existing binary clients still use these names to reach individual fields.
#define DISPLAY_SETTING_ALIAS(name, field, offset) \
    static_assert(offsetof(nfs::frontend::DisplaySettings, field) == offset); \
    NFS_COPY_ALIAS(name, liveDisplaySettingsStorage, offset)
static_assert(offsetof(nfs::frontend::DisplaySettings, registryVersion) == 0x00);
DISPLAY_SETTING_ALIAS(data_009017B4, unk_04, 0x04);
DISPLAY_SETTING_ALIAS(data_009017B8, unk_08, 0x08);
DISPLAY_SETTING_ALIAS(data_009017BC, unk_0c, 0x0C);
DISPLAY_SETTING_ALIAS(data_009017C0, unk_10, 0x10);
DISPLAY_SETTING_ALIAS(data_009017C4, unk_14, 0x14);
DISPLAY_SETTING_ALIAS(data_009017C8, unk_18, 0x18);
DISPLAY_SETTING_ALIAS(data_009017CC, unk_1c, 0x1C);
DISPLAY_SETTING_ALIAS(data_009017D0, unk_20, 0x20);
DISPLAY_SETTING_ALIAS(data_009017D4, unk_24, 0x24);
DISPLAY_SETTING_ALIAS(data_009017D8, unk_28, 0x28);
DISPLAY_SETTING_ALIAS(data_009017DC, unk_2c, 0x2C);
DISPLAY_SETTING_ALIAS(data_009017E0, unk_30, 0x30);
DISPLAY_SETTING_ALIAS(data_009017E4, unk_34, 0x34);
DISPLAY_SETTING_ALIAS(data_009017E8, unk_38, 0x38);
DISPLAY_SETTING_ALIAS(data_009017EC, unk_3c, 0x3C);
DISPLAY_SETTING_ALIAS(data_009017F0, unk_40, 0x40);
DISPLAY_SETTING_ALIAS(data_009017F4, unk_44, 0x44);
DISPLAY_SETTING_ALIAS(data_009017F8, unk_48, 0x48);
DISPLAY_SETTING_ALIAS(data_009017FC, unk_4c, 0x4C);
DISPLAY_SETTING_ALIAS(data_00901800, unk_50, 0x50);
DISPLAY_SETTING_ALIAS(data_00901804, unk_54, 0x54);
DISPLAY_SETTING_ALIAS(data_00901808, unk_58, 0x58);
DISPLAY_SETTING_ALIAS(data_0090180C, unk_5c, 0x5C);
DISPLAY_SETTING_ALIAS(data_00901810, unk_60, 0x60);
DISPLAY_SETTING_ALIAS(data_00901814, unk_64, 0x64);
DISPLAY_SETTING_ALIAS(data_00901818, unk_68, 0x68);
DISPLAY_SETTING_ALIAS(data_0090181C, unk_6c, 0x6C);
DISPLAY_SETTING_ALIAS(data_00901820, unk_70, 0x70);
DISPLAY_SETTING_ALIAS(data_00901824, unk_74, 0x74);
DISPLAY_SETTING_ALIAS(data_00901828, unk_78, 0x78);
DISPLAY_SETTING_ALIAS(data_00901830, unk_80, 0x80);
#undef DISPLAY_SETTING_ALIAS

namespace nfs::frontend {
namespace {
constexpr unsigned kControllerProfileCount = 5;
struct ControllerActionMaps {
    unsigned driving[kControllerProfileCount][2];
    unsigned frontend[kControllerProfileCount][2];
};

constexpr ControllerActionMaps kControllerActionMaps{
    .driving = {
        {0x73928352u, 0xad37e45au},
        {0x35229e26u, 0x58341ec2u},
        {0xeaa1761du, 0x58cb8bb8u},
        {0xe7901eccu, 0xcfa829ccu},
        {0x80d3785au, 0x2bc75215u},
    },
    .frontend = {
        {0xcaae372fu, 0x26190ac6u},
        {0xcaae372fu, 0x26190ac6u},
        {0xcaae372fu, 0x26190ac6u},
        {0xcaae372fu, 0x26190ac6u},
        {0xcaae372fu, 0x26190ac6u},
    },
};
static_assert(sizeof(ControllerActionMaps) == 0x50);

using Word __attribute__((may_alias, aligned(1))) = unsigned;
using HalfWord __attribute__((may_alias, aligned(1))) = unsigned short;

template <class T>
volatile T& ReadGlobal(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}

volatile Word& WordAt(void* record, unsigned offset) {
    return *reinterpret_cast<volatile Word*>(static_cast<unsigned char*>(record) + offset);
}

volatile HalfWord& HalfWordAt(void* record, unsigned offset) {
    return *reinterpret_cast<volatile HalfWord*>(static_cast<unsigned char*>(record) + offset);
}

volatile unsigned char& ByteAt(void* record, unsigned offset) {
    return *(static_cast<volatile unsigned char*>(record) + offset);
}

template <unsigned Count>
bool EqualRecords(const void* record, const void* other) {
    const auto* first = static_cast<const volatile Word*>(record);
    const auto* second = static_cast<const volatile Word*>(other);
    for (unsigned index = 0; index < Count; ++index) {
        const unsigned left = first[index];
        const unsigned right = second[index];
        if (left != right) {
            return false;
        }
    }
    return true;
}

template <unsigned Count>
void CopyRecord(void* record, const void* source) {
    auto* target = static_cast<volatile Word*>(record);
    const auto* from = static_cast<const volatile Word*>(source);
    for (unsigned index = 0; index < Count; ++index) {
        const unsigned word = from[index];
        target[index] = word;
    }
}
}  // namespace

unsigned ControllerActionMapHash(ControllerActionContext context,
                                 unsigned profileIndex, bool alternate) {
    // Profiles load the index verbatim. Use the default profile for an invalid
    // index, leaving the saved record and its selected column intact.
    const unsigned row = profileIndex < kControllerProfileCount
        ? profileIndex : 0u;
    const auto& rows = context == ControllerActionContext::Frontend
        ? kControllerActionMaps.frontend : kControllerActionMaps.driving;
    return rows[row][alternate];
}

void LevelSettings::Initialize() {
    auto* const fields = static_cast<volatile LevelSettings*>(this);
    fields->levelWords[0] = 0x3f800000u;
    fields->levelWords[1] = 0x3f800000u;
    fields->levelWords[2] = 0x3f4ccccdu;
    fields->levelWords[3] = 0x3f4ccccdu;
    fields->levelWords[4] = 0x3f800000u;
    fields->levelWords[5] = 0x3f800000u;
    fields->levelWords[6] = 0x3f800000u;
    fields->levelWords[7] = 0x3f800000u;
    fields->levelWords[8] = 0x3f800000u;
    fields->unk_24 = 1;
    // The native provider returns 1 without reading its receiver. Keep the
    // global read between the two stores.
    (void)ReadGlobal<void*>(NFS_AT(bss_00911FA8));
    fields->unk_24 = 1;
    fields->unk_28 = 1;
    fields->unk_2c = 1;
    fields->unk_30 = 0;
}

void PlayerSettings::Initialize() {
    auto* const fields = static_cast<volatile PlayerSettings*>(this);
    fields->unk_00[0] = 1;
    fields->unk_00[1] = 1;
    fields->unk_00[2] = 1;
    fields->unk_00[3] = 1;
    fields->unk_00[5] = 1;
    fields->unk_00[6] = 1;
    fields->unk_00[4] = 1;
    fields->controllerVariant = 1;
    fields->controllerIndex = 0;
    fields->unk_10 = 0;
    fields->unk_0c = 2;
    fields->unk_11 = 0;
    fields->unk_12 = 1;
}

void PlayerSettings::ResetDefaults() {
    auto* const fields = static_cast<volatile PlayerSettings*>(this);
    fields->unk_00[0] = 1;
    fields->unk_00[1] = 1;
    fields->unk_00[2] = 1;
    fields->unk_00[3] = 1;
    fields->unk_00[5] = 1;
    fields->unk_00[6] = 1;
    fields->unk_10 = 0;
    fields->unk_0c = 2;
    fields->unk_11 = 0;
    fields->unk_12 = 1;
}

unsigned PlayerSettings::ControllerAttributes(
    const int& which, const unsigned char& overrideSelection) const {
    const auto* const fields = static_cast<const volatile PlayerSettings*>(this);
    bool alternate = fields->controllerVariant != 0;
    const unsigned char overrideValue =
        static_cast<const volatile unsigned char&>(overrideSelection);
    unsigned index = fields->controllerIndex;
    if (overrideValue != 0) {
        index = 0;
        alternate = true;
    }
    const int table = static_cast<const volatile int&>(which);
    if (table == 0) {
        return ControllerActionMapHash(
            ControllerActionContext::Frontend, index, alternate);
    }
    if (table == 1) {
        return ControllerActionMapHash(
            ControllerActionContext::Driving, index, alternate);
    }
    return 0;
}

void ControlSettings::Initialize() {
    auto* const fields = static_cast<volatile ControlSettings*>(this);
    fields->unk_00[0] = 1;
    fields->unk_00[1] = 1;
    fields->unk_00[2] = 1;
    fields->unk_00[4] = 1;
    fields->unk_0c = 1;
    fields->unk_0f = 1;
    fields->unk_00[5] = 0;
    fields->flags = 0xffffffffu;
    fields->unk_0d = 2;
    fields->unk_0e = 0;
    fields->unk_10 = 0x42ff0000u;
    fields->unk_00[3] = ::nfs::text::GameLanguage::Current() != 0 ? 1 : 0;
}

void ControlSettings::SetFlags(unsigned mask, unsigned char enabled) {
    const unsigned enabledWord = enabled;
    (void)SetFlagsRegisters(mask, enabledWord);
}

unsigned ControlSettings::SetFlagsRegisters(const unsigned& mask,
                                           const unsigned& enabled) {
    auto* const fields = static_cast<volatile ControlSettings*>(this);
    const unsigned char on =
        *reinterpret_cast<const volatile unsigned char*>(&enabled);
    if (on != 0) {
        const unsigned previous = fields->flags;
        const unsigned selectedMask = static_cast<const volatile unsigned&>(mask);
        fields->flags = previous | selectedMask;
        return selectedMask;
    }
    const unsigned selectedMask = static_cast<const volatile unsigned&>(mask);
    const unsigned previous = fields->flags;
    const unsigned answer = previous & ~selectedMask;
    fields->flags = answer;
    return answer;
}

namespace online_profile_tail {
namespace {
void* AtCursor(unsigned cursor) { return reinterpret_cast<void*>(cursor); }
unsigned long long Registers(unsigned eax, unsigned edx) {
    return static_cast<unsigned long long>(edx) << 32 | eax;
}
}  // namespace

// The first reserved word and the actual argument-cell reset precede this
// stage. Read the second word from that borrowed cell, after the first store.
// Every source read is followed by its store, including overlapping word runs.
__attribute__((noinline, used)) unsigned long long WriteFields(
        const OnlineSettings* owner, unsigned cursor, unsigned end,
        const volatile unsigned& reserved) {
    const auto* const fields = static_cast<const volatile OnlineSettings*>(owner);
    if (cursor + 4u <= end) {
        const unsigned value = reserved;
        WordAt(AtCursor(cursor), 0) = value;
        cursor += 4;
    }
    if (cursor + 1u <= end) {
        const unsigned char value = fields->unk_40;
        ByteAt(AtCursor(cursor), 0) = value;
        ++cursor;
    }
    if (cursor + 1u <= end) {
        const unsigned char value = fields->unk_41;
        ByteAt(AtCursor(cursor), 0) = value;
        ++cursor;
    }
    if (cursor + 1u <= end) {
        const unsigned char value = fields->unk_42;
        ByteAt(AtCursor(cursor), 0) = value;
        ++cursor;
    }
    if (cursor + kWordsPerRun * sizeof(unsigned) <= end) {
        for (unsigned index = 0; index < kWordsPerRun; ++index) {
            const unsigned value = fields->unk_70[index];
            WordAt(AtCursor(cursor), index * sizeof(unsigned)) = value;
        }
        cursor += kWordsPerRun * sizeof(unsigned);
    }
    if (cursor + kWordsPerRun * sizeof(unsigned) <= end) {
        for (unsigned index = 0; index < kWordsPerRun; ++index) {
            const unsigned value = fields->unk_70[kSecondRunWord + index];
            WordAt(AtCursor(cursor), index * sizeof(unsigned)) = value;
        }
        cursor += kWordsPerRun * sizeof(unsigned);
    }
    return Registers(cursor, end);
}

// The three bytes were consumed by the entry before its late EBX save.
// Refused word runs retain their destination fields but still advance input.
__attribute__((noinline, used)) unsigned long long ReadWordRuns(
        OnlineSettings* owner, unsigned cursor, unsigned end) {
    auto* const fields = static_cast<volatile OnlineSettings*>(owner);
    if (cursor + kWordsPerRun * sizeof(unsigned) <= end) {
        for (unsigned index = 0; index < kWordsPerRun; ++index) {
            const unsigned value = WordAt(AtCursor(cursor), index * sizeof(unsigned));
            fields->unk_70[index] = value;
        }
    }
    cursor += kWordsPerRun * sizeof(unsigned);
    if (cursor + kWordsPerRun * sizeof(unsigned) <= end) {
        for (unsigned index = 0; index < kWordsPerRun; ++index) {
            const unsigned value = WordAt(AtCursor(cursor), index * sizeof(unsigned));
            fields->unk_70[kSecondRunWord + index] = value;
        }
    }
    cursor += kWordsPerRun * sizeof(unsigned);
    return Registers(cursor, reinterpret_cast<unsigned>(owner));
}
}  // namespace online_profile_tail

void OnlineSettings::Initialize() {
    ByteAt(this, 0x5d) = 0;
    ByteAt(this, 0x5c) = 3;
    ByteAt(this, 0x5e) = 0;
    WordAt(this, 0x60) = 0;
    ByteAt(this, 0x64) = 0;
    if (ReadGlobal<unsigned>(NFS_AT(bss_00926064)) != 0) {
        WordAt(this, 0x34) = 1;
        const auto& settings = static_cast<volatile ::nfs::race::SessionRaceSettings&>(::nfs::race::SessionRaceSettings::Current());
        ByteAt(this, 0x5d) = ::nfs::race::SessionRaceSettings::LowByte(settings.unk_4);
        ByteAt(this, 0x5c) = ::nfs::race::SessionRaceSettings::LowByte(settings.lapCount);
    }
    WordAt(this, 0x0) = 1;
    ByteAt(this, 0xc) = 1;
    ByteAt(this, 0xd) = 1;
    ByteAt(this, 0xf) = 1;
    ByteAt(this, 0x2b) = 1;
    ByteAt(this, 0x40) = 1;
    ByteAt(this, 0x41) = 1;
    WordAt(this, 0x54) = 1;
    ByteAt(this, 0x4) = 2;
    WordAt(this, 0x8) = 3;
    WordAt(this, 0x68) = 0;
    WordAt(this, 0x6c) = 0;
    ByteAt(this, 0xe) = 0;
    ByteAt(this, 0x38) = 0;
    ByteAt(this, 0x10) = 0;
    ByteAt(this, 0x39) = 0;
    ByteAt(this, 0x3a) = 0;
    ByteAt(this, 0x3f) = 0;
    ByteAt(this, 0x43) = 0;
    ByteAt(this, 0x44) = 0;
    WordAt(this, 0x2c) = 6;
    ByteAt(this, 0x42) = 0;
    WordAt(this, 0x11) = 0;
    WordAt(this, 0x15) = 0;
    WordAt(this, 0x19) = 0;
    ByteAt(this, 0x1d) = 0;
    WordAt(this, 0x1e) = 0;
    WordAt(this, 0x22) = 0;
    WordAt(this, 0x26) = 0;
    ByteAt(this, 0x2a) = 0;
    WordAt(this, 0x70) = 0;
    WordAt(this, 0x74) = 0;
    WordAt(this, 0x78) = 0;
    WordAt(this, 0x7c) = 0;
    WordAt(this, 0x80) = 0;
    WordAt(this, 0x84) = 0;
    WordAt(this, 0x88) = 0;
    WordAt(this, 0x8c) = 0;
    WordAt(this, 0x90) = 0;
    WordAt(this, 0x94) = 0;
    WordAt(this, 0x98) = 0;
    WordAt(this, 0x9c) = 0;
    WordAt(this, 0xa0) = 0;
    WordAt(this, 0xa4) = 0;
    WordAt(this, 0xa8) = 0;
    WordAt(this, 0xac) = 0;
    WordAt(this, 0xb0) = 0;
    WordAt(this, 0xb4) = 0;
    WordAt(this, 0xb8) = 0;
    WordAt(this, 0xbc) = 0;
    WordAt(this, 0xc0) = 0;
    WordAt(this, 0xc4) = 0;
    WordAt(this, 0xc8) = 0;
    WordAt(this, 0xcc) = 0;
    WordAt(this, 0xd0) = 0;
    HalfWordAt(this, 0x3b) = 0;
    ByteAt(this, 0x3d) = 0;
    WordAt(this, 0xe9) = 0;
    WordAt(this, 0xed) = 0;
    WordAt(this, 0xf1) = 0;
    WordAt(this, 0xf5) = 0;
    WordAt(this, 0xf9) = 0;
    ByteAt(this, 0xfd) = 0;
    WordAt(this, 0x4c) = 0;
    WordAt(this, 0x50) = 0;
}

void OnlineSettings::ResetDefaults() {
    auto* const fields = static_cast<volatile OnlineSettings*>(this);
    fields->unk_40 = 1;
    fields->unk_41 = 1;
    fields->unk_42 = 0;
}

void DisplaySettings::Initialize() {
    auto* const fields = static_cast<volatile DisplaySettings*>(this);
    fields->unk_6c = 0;
    fields->unk_08 = 0;
    fields->unk_0c = 0;
    fields->unk_10 = 1;
    fields->unk_14 = 0;
    fields->unk_20 = 1;
    fields->unk_24 = 0;
    fields->unk_3c = 1;
    fields->unk_44 = 0;
    fields->unk_48 = 0;
    fields->unk_60 = 1;
    fields->unk_2c = 1;
    fields->unk_30 = 0;
    fields->unk_34 = 1;
    fields->unk_40 = 0;
    fields->unk_4c = 0;
    fields->unk_50 = 0;
    fields->unk_54 = 0;
    fields->unk_5c = 1;
    fields->unk_58 = 0;
    fields->unk_68 = 0;
    fields->unk_28 = 0;
    fields->unk_74 = 0;
    fields->registryVersion = 1;
    fields->unk_04 = 0x84;
    fields->unk_70 = 1;
    fields->unk_38 = 1;
    fields->unk_64 = 1;
    fields->unk_78 = 0;
    fields->unk_7c = 0;
    fields->unk_80 = 0;
}

bool LevelSettings::Matches(const LevelSettings* other) const {
    return EqualRecords<0xd>(this, other);
}

void LevelSettings::CopyFrom(const LevelSettings* source) {
    CopyRecord<0xd>(this, source);
}

bool ControlSettings::Matches(const ControlSettings* other) const {
    return EqualRecords<5>(this, other);
}

void ControlSettings::CopyFrom(const ControlSettings* source) {
    CopyRecord<5>(this, source);
}

bool PlayerSettings::Matches(const PlayerSettings* other) const {
    return EqualRecords<5>(this, other);
}

void PlayerSettings::CopyFrom(const PlayerSettings* source) {
    CopyRecord<5>(this, source);
}

bool OnlineSettings::Matches(const OnlineSettings* other) const {
    return EqualRecords<0x40>(this, other);
}

void OnlineSettings::CopyFrom(const OnlineSettings* source) {
    CopyRecord<0x40>(this, source);
}

bool DisplaySettings::Matches(const DisplaySettings* other) const {
    return EqualRecords<0x21>(this, other);
}

void DisplaySettings::CopyFrom(const DisplaySettings* source) {
    CopyRecord<0x21>(this, source);
}

}  // namespace nfs::frontend
