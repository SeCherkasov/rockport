#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/attrib/profiles/licensed_music_catalogue.h"
#include "game/frontend/career/career_settings.h"
#include "game/frontend/legacy/feplayercardb.h"
#include "game/frontend/settings/option_records.h"

namespace nfs::attrib {

// Both database allocation paths reserve 0x9cb8 bytes. The subobjects retain
// their native layout; the file image is walked explicitly by load and save.
struct __attribute__((may_alias)) UserProfile {
    static UserProfile* NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
        Construct(UserProfile* self);
    static void NFS_THISCALL __attribute__((naked, noipa)) Default(UserProfile* self, int reduced, int unused);
    unsigned WriteImage(void* buffer, unsigned size);
    bool ReadImage(unsigned char* buffer, unsigned size, unsigned announce, unsigned slot);
    static void Release(UserProfile* self);

    static const char* Name(const UserProfile* profile) {
        return reinterpret_cast<const char*>(profile);
    }
    static unsigned char NFS_THISCALL IsProfileNamed(const UserProfile*);
    void SetDefaultCar(unsigned key);

    char name[0x20];
    unsigned char loaded;
    unsigned char unk_21[3];
    frontend::DisplaySettings displaySettings;
    frontend::CareerSettings career;
    unsigned char unk_b4[6];
    struct CareerRecord {
        unsigned char kind;
        unsigned char unk01;
        unsigned short unk02;
    };
    static_assert(sizeof(CareerRecord) == 4);
    CareerRecord careerRecords[0x96];
    unsigned char unk_312[0x12];
    LicensedMusicSlot licensedMusic[0x1e];
    frontend::FEPlayerCarDB carDatabase;
    unsigned char unk_90dc;
    unsigned char unk_90dd[3];
    unsigned pursuitHistory[0x2f6];

    static frontend::FEPlayerCarDB* CarDatabaseAt(UserProfile* profile) {
        // Some native callers form the interior address even from an empty slot.
        return reinterpret_cast<frontend::FEPlayerCarDB*>(
            reinterpret_cast<unsigned>(profile) + offsetof(UserProfile, carDatabase));
    }

private:
    struct DefaultOperation;
    class SaveOperation;
    class LoadOperation;

    static void __attribute__((noipa, force_align_arg_pointer)) DefaultBorrowed(UserProfile* self, int reduced, volatile unsigned* arguments);
};
static_assert(offsetof(UserProfile, name) == 0);
static_assert(offsetof(UserProfile, loaded) == 0x20);
static_assert(offsetof(UserProfile, displaySettings) == 0x24);
static_assert(offsetof(UserProfile, career) == 0xa8);
static_assert(offsetof(UserProfile, careerRecords) == 0xba);
static_assert(offsetof(UserProfile, licensedMusic) == 0x324);
static_assert(offsetof(UserProfile, carDatabase) == 0x414);
static_assert(offsetof(UserProfile, unk_90dc) == 0x90dc);
static_assert(offsetof(UserProfile, pursuitHistory) == 0x90e0);
static_assert(sizeof(UserProfile) == 0x9cb8);

}  // namespace nfs::attrib
