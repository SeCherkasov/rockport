#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/frontend/screens/menuscreen.h"

namespace nfs::attrib { struct CollectionHandle; }
namespace nfs::race { struct RaceParameters; }
namespace nfs::frontend {

// The 0x7BF270 constructor and 0x570AE0 allocation witness this 0x12C image.
struct __attribute__((may_alias)) BlacklistRollScreen {
    struct Node;
    struct __attribute__((may_alias)) Links { Node* volatile next; Node* volatile previous; };
    struct __attribute__((may_alias)) Node { Node* volatile next; Node* volatile previous; unsigned volatile key; };
    struct Settings {
        unsigned volatile unk_0;
        unsigned char volatile laps;
        unsigned char volatile unk_5[2];
        unsigned char volatile opponents;
        unsigned char volatile mode;
        unsigned char volatile unk_9;
        unsigned char volatile traffic;
        unsigned char volatile flag;
        unsigned char volatile unk_c[2];
        unsigned char unk_e[2];
        unsigned volatile unk_10;
        unsigned volatile unk_14;
    };
    struct Slider { unsigned volatile table; unsigned char unk_4[0x40]; };

    MenuScreen base;
    Links rivals;
    Node* volatile currentRival;
    Links races;
    Node* volatile currentRace;
    Settings settings;
    unsigned volatile rollCount;
    Slider sliders[3];

    static BlacklistRollScreen* __attribute__((naked, noipa)) NFS_THISCALL Initialize(void*, void*);
    static void NFS_THISCALL Destroy(BlacklistRollScreen*);
    static void __attribute__((naked, noipa)) NFS_THISCALL Notify(BlacklistRollScreen*, unsigned, unsigned, unsigned, unsigned);
    static void NFS_THISCALL PublishFields(BlacklistRollScreen*);
    static void NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
        PublishRivalPerformance(BlacklistRollScreen*);
    static void NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
        RefillChoices(BlacklistRollScreen*);
    static BlacklistRollScreen* __attribute__((naked, noipa)) Create(void*);
    static BlacklistRollScreen* __attribute__((naked, noipa)) NFS_THISCALL Delete(BlacklistRollScreen*, unsigned);

private:
    enum class Notification : unsigned {
        SwitchPackage = 0x911ab364u,
        DiscardPort = 0x406415e3u,
        BeginRoll = 0xc519bfc4u,
        StartRace = 0xe1fde1d1u,
        AdvanceRoll = 0xc98356bau
    };
    enum class HandleCredit : unsigned { None = 0, Race = 1, Frontend = 2 };
    struct Lifetime;
    struct Creation;
    struct HandleOperation;
    struct TuningUpdate;
    static void PublishBoundTuning(void*);
    static void ReleaseTuningHandle(void*);
    static void PublishTuningMeter(Slider*, const volatile unsigned*);
    static void __attribute__((naked, noipa)) NFS_THISCALL ClampTuningBits(Slider*, unsigned);
    struct RivalChoice;
    static void RefillRivals(BlacklistRollScreen*);
    static void AddRivalWithHandle(void*);
    static void ReleaseRivalHandle(void*);
    static void AppendAvailableRaces(BlacklistRollScreen*);
    static void AppendChoice(Links*, Node*);
    static BlacklistRollScreen* InitializeArguments(BlacklistRollScreen*, const volatile unsigned*);
    static void ConstructStorage(void*);
    static void ReleaseLifetime(void*);
    static void ReleaseOne(void*);
    static void DrainRing(Links*);
    static void BindSliders(BlacklistRollScreen*);
    static void __attribute__((naked, noipa)) BindSliderPacket(BlacklistRollScreen*, Slider*, const char*, unsigned);
    static void __attribute__((naked, noipa)) FormatNamePacket(BlacklistRollScreen*, char*, unsigned);
    static void BeginRoll(BlacklistRollScreen*);
    static void AdvanceRoll(BlacklistRollScreen*);
    static void DispatchArguments(BlacklistRollScreen*, const volatile unsigned*);
    static void StartRaceAgainstRival(BlacklistRollScreen*);
    static void RaceWithHandle(void*);
    static void ShowRivalRide(BlacklistRollScreen*);
    static void RideWithHandle(void*);
    static void __attribute__((naked, noipa)) BindFrontendHandle(nfs::attrib::CollectionHandle*, void*, unsigned);
    static void ReleaseHandle(void*);
    static void PrintRivalName(BlacklistRollScreen*, nfs::attrib::CollectionHandle*);
    static void PublishLogo(BlacklistRollScreen*, void*, unsigned, bool);
    static void PublishRivalLogos(BlacklistRollScreen*);
    static void PublishEventDescription(BlacklistRollScreen*, nfs::race::RaceParameters*);
    static void PublishRaceRules(BlacklistRollScreen*, nfs::race::RaceParameters*);
    static bool __attribute__((naked, noipa)) PublishTokenNamePacket(const char*, nfs::race::RaceParameters*, unsigned, unsigned*);
    static void __attribute__((naked, noipa)) PublishModeFlag(BlacklistRollScreen*, unsigned);
    static void __attribute__((naked, noipa)) PublishIntoKind1(const char*, unsigned, unsigned);
    static void __attribute__((naked, noipa)) UpgradeVehicle(nfs::attrib::CollectionHandle*);
    static void __attribute__((naked, noipa)) PublishLength(BlacklistRollScreen*, nfs::race::RaceParameters*, unsigned);
    static void __attribute__((naked, noipa)) PrintNamePacket(BlacklistRollScreen*, const char*, unsigned);
    static BlacklistRollScreen* CreateArguments(const volatile unsigned*);
    static void CreateStorage(void*);
    static void ReleaseCreation(void*);
    static BlacklistRollScreen* DeleteArguments(BlacklistRollScreen*, const volatile unsigned char*);
};
static_assert(sizeof(BlacklistRollScreen::Settings) == 0x18);
static_assert(sizeof(BlacklistRollScreen::Links) == 8);
static_assert(offsetof(BlacklistRollScreen::Node, key) == 8);
static_assert(offsetof(BlacklistRollScreen::Settings, laps) == 4);
static_assert(offsetof(BlacklistRollScreen::Settings, opponents) == 7);
static_assert(offsetof(BlacklistRollScreen::Settings, mode) == 8);
static_assert(offsetof(BlacklistRollScreen::Settings, traffic) == 0xa);
static_assert(offsetof(BlacklistRollScreen::Settings, flag) == 0xb);
static_assert(sizeof(BlacklistRollScreen::Slider) == 0x44);
static_assert(offsetof(BlacklistRollScreen, rivals) == 0x2c);
static_assert(offsetof(BlacklistRollScreen, currentRival) == 0x34);
static_assert(offsetof(BlacklistRollScreen, races) == 0x38);
static_assert(offsetof(BlacklistRollScreen, currentRace) == 0x40);
static_assert(offsetof(BlacklistRollScreen, settings) == 0x44);
static_assert(offsetof(BlacklistRollScreen, rollCount) == 0x5c);
static_assert(offsetof(BlacklistRollScreen, sliders) == 0x60);
static_assert(sizeof(BlacklistRollScreen) == 0x12c);
}  // namespace nfs::frontend
