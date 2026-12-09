#pragma once

#include "game/frontend/screens/uiwidgetmenu.h"
#include "game/frontend/settings/option_records.h"

#include <cstddef>

namespace nfs::frontend {

// Allocation 0x158; the menu is an observed compatible prefix.
struct __attribute__((may_alias)) UIOptionsScreen {
    union {
        UIWidgetMenu menu;
        struct {
            unsigned field_0;
            unsigned char pad_4[0xc];
            void* field_10;
            unsigned char pad_14[0x1c];
            void* field_30;
            unsigned char pad_34[0x7c];
            void* field_b0;
            unsigned char pad_b4[0xc];
            void* field_c0;
            void* field_c4;
            const char* field_c8;
            unsigned char pad_cc[0x8];
            unsigned field_d4;
            unsigned char pad_d8[0x8];
            float field_e0;
            unsigned field_e4;
            unsigned field_e8;
            unsigned field_ec;
            unsigned field_f0;
            unsigned field_f4;
            unsigned field_f8;
            unsigned char pad_fc[0x4];
            float field_100;
            int field_104;
            unsigned char pad_108[0x4];
            unsigned field_10c;
            unsigned char pad_110[0x14];

        };
    };
    union {
        struct {
            unsigned char field_124;
            unsigned char field_125;
            unsigned char pad_126[0x1e];
        };
        struct {
            unsigned char unk_124[0xc];
            LevelSettings* tuningSettings;
            void* unk_134;
            ControlSettings* controlSettings;
            union { PlayerSettings* playerSettings; void* field_13c; };
            OnlineSettings* onlineSettings;
        };
    };
    union { DisplaySettings* displaySettings; void* field_144; };
    union { unsigned displaySelection; unsigned field_148; unsigned char pad_148[4]; };
    union { DisplaySettings* savedDisplaySettings; void* field_14c; };
    union { unsigned savedDisplaySelection; unsigned field_150; };
    unsigned char field_154;
    unsigned char unk_155[3];

    void Initialize(void* setup);
    void Destroy();
    static UIOptionsScreen* Create(void* setup);
    void HandleMessage(unsigned message, void* second, void* third, void* fourth);
    void Rebuild();
    void BuildTuningPage();
    void BuildDisplayPage();
    void BuildControlPage();
    void BuildPlayerPage();
    void BuildOnlinePage();
    bool SettingsMatch();
    void RestoreSettings();
    void RestoreDefaults();
    void CommitDisplaySettings();

    // Eligibility shared by the first control-page row and its saved byte.
    static bool CanChangePrimaryControlSetting();
    static unsigned NFS_THISCALL PrimaryControlEligibilityEntry(UIOptionsScreen*)
        __attribute__((noipa, force_align_arg_pointer));

    // Compatibility result from the existing external commit provider.
    unsigned CommitDisplaySettingsRegisters();

private:
    static unsigned PrimaryControlEligibilityReply();
};

static_assert(sizeof(UIOptionsScreen) == 0x158);
static_assert(offsetof(UIOptionsScreen, tuningSettings) == 0x130);
static_assert(offsetof(UIOptionsScreen, controlSettings) == 0x138);
static_assert(offsetof(UIOptionsScreen, playerSettings) == 0x13c);
static_assert(offsetof(UIOptionsScreen, onlineSettings) == 0x140);
static_assert(offsetof(UIOptionsScreen, field_13c) == 0x13c);
static_assert(offsetof(UIOptionsScreen, field_0) == 0x0);
static_assert(offsetof(UIOptionsScreen, field_10) == 0x10);
static_assert(offsetof(UIOptionsScreen, field_30) == 0x30);
static_assert(offsetof(UIOptionsScreen, field_b0) == 0xb0);
static_assert(offsetof(UIOptionsScreen, field_c0) == 0xc0);
static_assert(offsetof(UIOptionsScreen, field_c4) == 0xc4);
static_assert(offsetof(UIOptionsScreen, field_c8) == 0xc8);
static_assert(offsetof(UIOptionsScreen, field_d4) == 0xd4);
static_assert(offsetof(UIOptionsScreen, field_e0) == 0xe0);
static_assert(offsetof(UIOptionsScreen, field_e4) == 0xe4);
static_assert(offsetof(UIOptionsScreen, field_e8) == 0xe8);
static_assert(offsetof(UIOptionsScreen, field_ec) == 0xec);
static_assert(offsetof(UIOptionsScreen, field_f0) == 0xf0);
static_assert(offsetof(UIOptionsScreen, field_f4) == 0xf4);
static_assert(offsetof(UIOptionsScreen, field_f8) == 0xf8);
static_assert(offsetof(UIOptionsScreen, field_100) == 0x100);
static_assert(offsetof(UIOptionsScreen, field_104) == 0x104);
static_assert(offsetof(UIOptionsScreen, field_10c) == 0x10c);
static_assert(offsetof(UIOptionsScreen, field_124) == 0x124);
static_assert(offsetof(UIOptionsScreen, field_125) == 0x125);
static_assert(offsetof(UIOptionsScreen, pad_126) == 0x126);
static_assert(offsetof(UIOptionsScreen, field_144) == 0x144);
static_assert(offsetof(UIOptionsScreen, field_14c) == 0x14c);
static_assert(offsetof(UIOptionsScreen, field_150) == 0x150);
static_assert(offsetof(UIOptionsScreen, field_154) == 0x154);

}  // namespace nfs::frontend
