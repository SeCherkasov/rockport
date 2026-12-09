#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::attrib { struct UserProfile; }

namespace nfs::frontend {

// DefaultRaceSettings58FEA0 views each record four bytes after the constructor
// record start. Keep the accepted +20 byte/pointer view alongside +1C; the
// shifted records alias the constructor records and must not define a second
// database class.
struct __attribute__((may_alias)) cFrontendDatabase_Record {
    unsigned char field_0;
    unsigned char field_1;
    unsigned char field_2;
    unsigned char field_3;
    unsigned char field_4;
    unsigned char field_5;
    unsigned char field_6;
    unsigned char field_7;
    unsigned char field_8;
    unsigned char field_9;
    unsigned char pad_a[0x2];
    void* field_c;
    void* field_10;
    unsigned char pad_14[0x4];

    void InitializeForCar(void* car) volatile;
    void ReplaceCar(void* previous, void* car) volatile;
};
static_assert(offsetof(cFrontendDatabase_Record, field_0) == 0x0);
static_assert(offsetof(cFrontendDatabase_Record, field_1) == 0x1);
static_assert(offsetof(cFrontendDatabase_Record, field_2) == 0x2);
static_assert(offsetof(cFrontendDatabase_Record, field_3) == 0x3);
static_assert(offsetof(cFrontendDatabase_Record, field_4) == 0x4);
static_assert(offsetof(cFrontendDatabase_Record, field_5) == 0x5);
static_assert(offsetof(cFrontendDatabase_Record, field_6) == 0x6);
static_assert(offsetof(cFrontendDatabase_Record, field_7) == 0x7);
static_assert(offsetof(cFrontendDatabase_Record, field_8) == 0x8);
static_assert(offsetof(cFrontendDatabase_Record, field_9) == 0x9);
static_assert(offsetof(cFrontendDatabase_Record, field_c) == 0xc);
static_assert(offsetof(cFrontendDatabase_Record, field_10) == 0x10);
static_assert(sizeof(cFrontendDatabase_Record) == 0x18);

// The frontend database owns the current profile, per-race settings and
// startup session state. Its EA name is recorded by allocation tag8A2AF4.
struct __attribute__((may_alias)) cFrontendDatabase {
    struct __attribute__((may_alias)) RaceSettingsRecord {
        unsigned field_00;
        unsigned char field_04, field_05, field_06, field_07;
        unsigned char field_08, field_09, field_0a, field_0b;
        unsigned char field_0c, field_0d, unknown_0e[2];
        unsigned field_10, field_14;

        unsigned SelectedCarKey() const volatile { return field_10; }
    };

    unsigned char field_00, field_01, unknown_02, field_03, field_04;
    unsigned char unknown_05[3];
    unsigned initialCarChecksum;
    unsigned char field_0c, field_0d, unknown_0e[2];
    attrib::UserProfile* userProfile;
    attrib::UserProfile* secondaryProfile;
    unsigned field_18;
    static constexpr int RaceSettingsCount = 11;
    RaceSettingsRecord raceSettings[RaceSettingsCount];
    unsigned field_124;
    void* profileBackup;
    unsigned sessionMode;
    unsigned char unknown_130[4];
    unsigned char unknown_134[0x100];
    unsigned char unknown_234[0x570 - 0x234];
    unsigned char unknown_570[0xb78 - 0x570];

    // Native58FEA0 starts this alternate record view at +20, while5992E0
    // constructs raceSettings at +1C. The last view's unused trailing word
    // overlaps field_124; neither representation owns a second allocation.
    cFrontendDatabase_Record& DefaultRaceRecord(unsigned index) {
        return *reinterpret_cast<cFrontendDatabase_Record*>(
            reinterpret_cast<unsigned char*>(this) + 0x20u + index * 0x18u);
    }

    // EAX is transported for address callers, without defining a semantic
    // result for native BeginSession/CreateDatabase's void operations.
    static unsigned Create();
    static cFrontendDatabase* Current();

    RaceSettingsRecord* RaceSettingsAt(int index) {
        const int chosen = index >= RaceSettingsCount ? static_cast<int>(field_18) : index;
        // The native accessor uses a signed upper bound; negative indices are
        // translated with the same 32-bit address arithmetic.
        return reinterpret_cast<RaceSettingsRecord*>(
            reinterpret_cast<unsigned>(raceSettings) +
            static_cast<unsigned>(chosen) * sizeof(RaceSettingsRecord));
    }

    const volatile RaceSettingsRecord& ActiveRaceSettings() {
        return *RaceSettingsAt(RaceSettingsCount);
    }

    bool UsesCareerCar() const volatile {
        const auto& lowByte = reinterpret_cast<const volatile unsigned char&>(sessionMode);
        return (lowByte & 1u) != 0;
    }
    static void NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
        ResetDemoCareer(cFrontendDatabase* self);
    static void NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
        DestroyProfiles(cFrontendDatabase* self);
    static void NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
        EnsureProfile(cFrontendDatabase* self, int slot);
    static cFrontendDatabase* NFS_THISCALL Construct(cFrontendDatabase* self);
    static unsigned NFS_THISCALL BeginSession(cFrontendDatabase* self);
    // The native placeholder does not inspect its receiver or either word.
    static void NFS_STDCALL SetPlayersJoystickPort(unsigned player, unsigned port);
    static void NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
        DefaultRaceSettings(cFrontendDatabase* self);
    static void NFS_THISCALL BuildRideForPlayerContext(
        cFrontendDatabase* self, int slot, void* destination);
    static void NFS_THISCALL __attribute__((naked, noipa))
        RetargetRaceCars(cFrontendDatabase* self, void* previous);
    bool ReadProfileSlot(unsigned char* buffer, unsigned size, int slot);
    unsigned WriteProfileImage(void* buffer, unsigned size);
    static void NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
        EndSession(cFrontendDatabase* self);

    static void NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
        CreateProfileBackup(cFrontendDatabase* self, unsigned char wanted);
    static void NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
        RestoreProfileBackup(cFrontendDatabase* self);
    static unsigned char NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
        ConsumeProfileBackupChanges(cFrontendDatabase* self);

private:
    static void __attribute__((noipa, force_align_arg_pointer))
        RetargetRaceCarsBorrowed(cFrontendDatabase*, void* const volatile* previousIncoming);
    void PublishSecondaryProfileFields();
    void ResetCurrentSessionProfile();
    void ClearSessionUnlockState();
    void ResetSessionManagers();
    void ReleaseProfileBackup();
    unsigned char CompareProfileBackup(unsigned currentImage);
    struct Construction;
    static void AllocateAndBegin(void* payload);
    static void ConstructProfile(void* payload);
    static void ReleaseUnconstructed(void* payload);
    void InitializeRaceSettings();
    void InitializeDatabaseState();
    unsigned InitializeSessionProfile();
    unsigned SnapshotInitialCarChecksum();
};

static_assert(sizeof(cFrontendDatabase::RaceSettingsRecord) == 0x18);
static_assert(offsetof(cFrontendDatabase::RaceSettingsRecord, field_10) == 0x10);
static_assert(offsetof(cFrontendDatabase, field_18) == 0x18);
static_assert(offsetof(cFrontendDatabase, initialCarChecksum) == 0x8);
static_assert(offsetof(cFrontendDatabase, userProfile) == 0x10);
static_assert(offsetof(cFrontendDatabase, secondaryProfile) == 0x14);
static_assert(offsetof(cFrontendDatabase, raceSettings) == 0x1c);
static_assert(offsetof(cFrontendDatabase, profileBackup) == 0x128);
static_assert(offsetof(cFrontendDatabase, sessionMode) == 0x12c);
static_assert(offsetof(cFrontendDatabase, unknown_134) == 0x134);
static_assert(offsetof(cFrontendDatabase, unknown_570) == 0x570);
static_assert(sizeof(cFrontendDatabase) == 0xb78);

}  // namespace nfs::frontend
