#pragma once

#include <cstddef>

namespace nfs::race {

// Session/frontend settings reset by 0x00733B00. This 0x84-byte view is
// the complete reset span, not a claim about a containing allocation.
// It is distinct from the database-backed RaceParameters attribute owner.
struct __attribute__((may_alias)) SessionRaceSettings {
    // The startup index table starts at +0x48 and extends past the reset span.
    static constexpr int kStartupEntryIndexCapacity = 16;

    unsigned trackCode;
    unsigned unk_4;
    unsigned unk_8;
    unsigned unk_c;
    unsigned char unk_10;
    unsigned char unk_11;
    unsigned char pad_12[0x2];
    unsigned unk_14;
    unsigned unk_18;
    unsigned unk_1c;
    unsigned lapCount;
    unsigned unk_24;
    unsigned unk_28;
    unsigned unk_2c;
    unsigned unk_30;
    unsigned char unk_34;
    unsigned char unk_35;
    unsigned char unk_36;
    unsigned char pad_37[0x1];
    unsigned unk_38;
    unsigned unk_3c;
    unsigned char unk_40;
    unsigned char unk_41;
    unsigned char unk_42;
    unsigned char unk_43;
    unsigned char unk_44;
    unsigned char unk_45;
    unsigned char unk_46;
    unsigned char pad_47[0x1];
    int unk_48;
    int unk_4c;
    unsigned unk_50;
    unsigned unk_54;
    unsigned unk_58;
    unsigned unk_5c;
    unsigned unk_60;
    unsigned unk_64;
    unsigned unk_68;
    unsigned unk_6c;
    int unk_70;
    int unk_74;
    unsigned unk_78;
    unsigned unk_7c;
    unsigned char unk_80;
    unsigned char unk_81[3];

    static SessionRaceSettings& Current();
    static unsigned Address(unsigned byteOffset = 0);
    static unsigned char LowByte(const unsigned& word) {
        return *reinterpret_cast<const unsigned char*>(&word);
    }
    static unsigned char LowByte(const volatile unsigned& word) {
        return *reinterpret_cast<const volatile unsigned char*>(&word);
    }
    static void StoreStartupEntryIndex(unsigned index, int value);
    SessionRaceSettings* Initialize();
    void ResetDefaults();
    // Restore the existing session block and complete the startup transition.
    static void RestoreFromStartupSettings();
    static void InitializeStartupTrack();
    // Launch the existing free-roam session description and selected race.
    static void LaunchFreeRoam() __attribute__((force_align_arg_pointer));

private:
    static int PublishFreeRoamSettings(void* context);
    static void BuildFreeRoamEntries(int limit);
    static void CreateAndSelectFreeRoamRace(void* handle);
    void ResetUnitWordsAndIndices();
    void ResetCommonOptions();
    void ResetFeatureBytes();
    void ResetTrailingOptions();
};
static_assert(offsetof(SessionRaceSettings, trackCode) == 0x0);
static_assert(offsetof(SessionRaceSettings, unk_4) == 0x4);
static_assert(offsetof(SessionRaceSettings, unk_8) == 0x8);
static_assert(offsetof(SessionRaceSettings, unk_c) == 0xc);
static_assert(offsetof(SessionRaceSettings, unk_10) == 0x10);
static_assert(offsetof(SessionRaceSettings, unk_11) == 0x11);
static_assert(offsetof(SessionRaceSettings, unk_14) == 0x14);
static_assert(offsetof(SessionRaceSettings, unk_18) == 0x18);
static_assert(offsetof(SessionRaceSettings, unk_1c) == 0x1c);
static_assert(offsetof(SessionRaceSettings, lapCount) == 0x20);
static_assert(offsetof(SessionRaceSettings, unk_24) == 0x24);
static_assert(offsetof(SessionRaceSettings, unk_28) == 0x28);
static_assert(offsetof(SessionRaceSettings, unk_2c) == 0x2c);
static_assert(offsetof(SessionRaceSettings, unk_30) == 0x30);
static_assert(offsetof(SessionRaceSettings, unk_34) == 0x34);
static_assert(offsetof(SessionRaceSettings, unk_35) == 0x35);
static_assert(offsetof(SessionRaceSettings, unk_36) == 0x36);
static_assert(offsetof(SessionRaceSettings, unk_38) == 0x38);
static_assert(offsetof(SessionRaceSettings, unk_3c) == 0x3c);
static_assert(offsetof(SessionRaceSettings, unk_40) == 0x40);
static_assert(offsetof(SessionRaceSettings, unk_41) == 0x41);
static_assert(offsetof(SessionRaceSettings, unk_42) == 0x42);
static_assert(offsetof(SessionRaceSettings, unk_43) == 0x43);
static_assert(offsetof(SessionRaceSettings, unk_44) == 0x44);
static_assert(offsetof(SessionRaceSettings, unk_45) == 0x45);
static_assert(offsetof(SessionRaceSettings, unk_46) == 0x46);
static_assert(offsetof(SessionRaceSettings, unk_48) == 0x48);
static_assert(offsetof(SessionRaceSettings, unk_4c) == 0x4c);
static_assert(offsetof(SessionRaceSettings, unk_50) == 0x50);
static_assert(offsetof(SessionRaceSettings, unk_54) == 0x54);
static_assert(offsetof(SessionRaceSettings, unk_58) == 0x58);
static_assert(offsetof(SessionRaceSettings, unk_5c) == 0x5c);
static_assert(offsetof(SessionRaceSettings, unk_60) == 0x60);
static_assert(offsetof(SessionRaceSettings, unk_64) == 0x64);
static_assert(offsetof(SessionRaceSettings, unk_68) == 0x68);
static_assert(offsetof(SessionRaceSettings, unk_6c) == 0x6c);
static_assert(offsetof(SessionRaceSettings, unk_70) == 0x70);
static_assert(offsetof(SessionRaceSettings, unk_74) == 0x74);
static_assert(offsetof(SessionRaceSettings, unk_78) == 0x78);
static_assert(offsetof(SessionRaceSettings, unk_7c) == 0x7c);
static_assert(offsetof(SessionRaceSettings, unk_80) == 0x80);

static_assert(sizeof(SessionRaceSettings) == 0x84);

namespace detail {
struct SessionRaceStartupStorage {
    SessionRaceSettings settings;
    // Entry 15 is outside the 0x84 bytes reset by the frontend.
    unsigned lastStartupEntryIndex;
};
static_assert(offsetof(SessionRaceStartupStorage, lastStartupEntryIndex) == 0x84);
static_assert(sizeof(SessionRaceStartupStorage) == 0x88);
static_assert(offsetof(SessionRaceSettings, unk_48) +
                  SessionRaceSettings::kStartupEntryIndexCapacity * sizeof(unsigned) ==
              sizeof(SessionRaceStartupStorage));

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern SessionRaceStartupStorage liveRaceSettings __asm__("nfs_session_race_settings");
#endif

inline SessionRaceStartupStorage* RaceSettingsStorage() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return &liveRaceSettings;
#else
    return reinterpret_cast<SessionRaceStartupStorage*>(0x00904fb8u);
#endif
}
}  // namespace detail

inline SessionRaceSettings& SessionRaceSettings::Current() {
    return detail::RaceSettingsStorage()->settings;
}

[[gnu::always_inline]] inline unsigned SessionRaceSettings::Address(unsigned byteOffset) {
    return reinterpret_cast<unsigned>(detail::RaceSettingsStorage()) + byteOffset;
}

}  // namespace nfs::race
