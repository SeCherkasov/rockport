#include "game/race/session/session_race_settings.h"
#include "core/fill.h"

namespace nfs::race {
namespace detail {
constinit SessionRaceStartupStorage liveRaceSettings{
    {
        2000, 0, 3, 0x3f000000u, 0, 0, {},
        0, 0, 0, 2, 1, 7, 0, 0, 7, 8, 1, {},
        1, 0, 0, 0, 0, 0, 0, 0, 1, {},
        -1, -1, 0, 0, 0x3f800000u, 0, 1, 0x3f800000u, 0x3f800000u, 2,
        -1, -1, 0, 0, 0, {}
    },
    0
};
}  // namespace detail

void SessionRaceSettings::StoreStartupEntryIndex(unsigned index, int value) {
    using EntryWord = int __attribute__((may_alias));
    // Entries 0..14 overlap the named settings. Write through the complete
    // owner, including its final word, and keep the caller's signed byte.
    const auto at = Address(offsetof(SessionRaceSettings, unk_48) + index * sizeof(EntryWord));
    *reinterpret_cast<volatile EntryWord*>(at) = value;
}

SessionRaceSettings* SessionRaceSettings::Initialize() {
    static_cast<volatile SessionRaceSettings*>(this)->unk_7c = 0;
    ResetDefaults();
    return this;
}

void SessionRaceSettings::ResetDefaults() {
    ZeroWordsBlock(this, 0x21u);
    ResetUnitWordsAndIndices();
    ResetCommonOptions();
    ResetFeatureBytes();
    ResetTrailingOptions();
}

void SessionRaceSettings::ResetUnitWordsAndIndices() {
    auto& fields = *static_cast<volatile SessionRaceSettings*>(this);
    fields.unk_58 = 0x3f800000u;
    fields.unk_64 = 0x3f800000u;
    fields.unk_68 = 0x3f800000u;
    fields.unk_48 = -1;
    fields.unk_4c = -1;
    fields.unk_70 = -1;
    fields.unk_74 = -1;
}

void SessionRaceSettings::ResetCommonOptions() {
    auto& fields = *static_cast<volatile SessionRaceSettings*>(this);
    fields.trackCode = 0x7d0u;
    fields.unk_4 = 0u;
    fields.unk_8 = 0x3u;
    fields.unk_c = 0x3f000000u;
    fields.unk_10 = 0u;
    fields.unk_11 = 0u;
    fields.unk_14 = 0u;
    fields.unk_18 = 0u;
    fields.unk_1c = 0u;
    fields.lapCount = 0x2u;
    fields.unk_24 = 0x1u;
    fields.unk_28 = 0x7u;
    fields.unk_2c = 0u;
    fields.unk_30 = 0u;
    fields.unk_34 = 0x7u;
    fields.unk_35 = 0x8u;
    fields.unk_36 = 0x1u;
    fields.unk_38 = 0x1u;
    fields.unk_3c = 0u;
}

void SessionRaceSettings::ResetFeatureBytes() {
    auto& fields = *static_cast<volatile SessionRaceSettings*>(this);
    fields.unk_40 = 0u;
    fields.unk_41 = 0u;
    fields.unk_43 = 0u;
    fields.unk_42 = 0u;
    fields.unk_44 = 0u;
    fields.unk_45 = 0u;
    fields.unk_46 = 0x1u;
}

void SessionRaceSettings::ResetTrailingOptions() {
    auto& fields = *static_cast<volatile SessionRaceSettings*>(this);
    fields.unk_50 = 0u;
    fields.unk_54 = 0u;
    fields.unk_5c = 0u;
    fields.unk_60 = 0x1u;
    fields.unk_6c = 0x2u;
    fields.unk_78 = 0u;
    fields.unk_7c = 0u;
    fields.unk_80 = 0u;
}
}  // namespace nfs::race
