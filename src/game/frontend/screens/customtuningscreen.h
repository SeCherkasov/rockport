#pragma once

#include <cstddef>

namespace nfs::frontend {

struct TextScroller;
struct FEScrollBar;

// Only the screen-owned tuning values are interpreted. The surrounding
// customization snapshot also carries data owned by the external car database.
struct CustomTuningValues {
    unsigned words[7];
};

struct CustomTuningSnapshot {
    unsigned char unk_0[0x138];
    CustomTuningValues rows[3];
    unsigned char unk_18c[0xc];
};

struct __attribute__((may_alias)) CustomTuningScreen {
    union {
        unsigned char pad_0[0x2c];
        struct {
            unsigned table;
            unsigned char unk_4[0xc];
            void* package;
            unsigned char unk_14[0x18];
        };
    };
    union { void* itemHead; void* field_2c; };
    union { void* itemTail; void* field_30; };
    union { void* selectedItem; void* field_34; };
    unsigned char pad_38[0x78];
    union { unsigned labelKey; unsigned field_b0; };
    union { unsigned valueKey; unsigned field_b4; };
    unsigned char pad_b8[4];
    union { unsigned unkBcKey; unsigned field_bc; };
    union { unsigned leftKey; unsigned field_c0; };
    union { unsigned rightKey; unsigned field_c4; };
    union { const char* rowFormat; const char* field_c8; };
    unsigned char pad_cc[0xc];
    union { float rowOffset; float field_d8; };
    unsigned char pad_dc[4];
    union { float rowSpacing; float field_e0; };
    unsigned char pad_e4[0x14];
    union { float nextOffset; float field_f8; };
    unsigned char pad_fc[4];
    union { float rowHeight; float field_100; };
    union { unsigned rowCount; unsigned field_104; };
    union {
        unsigned char pad_108[0x1c];
        struct {
            unsigned char unk_108[4];
            unsigned optionCount;
            unsigned char unk_110[0xe];
            unsigned char unk_11e;
            unsigned char unk_11f[5];
        };
    };
    union { TextScroller* helpText; void* field_124; };
    union { FEScrollBar* helpScrollBar; unsigned char pad_128[4]; };
    union { void* settings; void* field_12c; };
    union {
        unsigned char pad_130[0x19c];
        struct {
            CustomTuningSnapshot snapshot;
            unsigned presetWord;
        };
    };
    union { unsigned char helpShown; unsigned char field_2cc; };
    union { unsigned char resumeAfterSave; unsigned char field_2cd; };
    unsigned char unk_2ce[2];

    void Initialize(void* setup);
    void Destroy();
    static CustomTuningScreen* Create(void* setup);
    void Setup();
    void StoreSettings();
    bool SettingsDidNotChange() const;
    static bool IsTuningAvailable(void* players, void* record, unsigned which);
    static unsigned char CurrentCarHasTuning()
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned SliderKey(unsigned index, unsigned char flag);
    static unsigned SliderRowKey(unsigned index, unsigned char row,
                                 unsigned char flag);
    unsigned ApplyPresetScript(unsigned code);
    void AddTuningSlider(void* players, void* record, unsigned index,
                         unsigned flag);
    void UpdateSliders();
    void StepPreset(int direction);
    void HandleMessage(unsigned message, unsigned a, unsigned b, unsigned c);
    void ShowHelpBlurb();
    void CloseHelp();
};

static_assert(sizeof(CustomTuningValues) == 0x1c);
static_assert(sizeof(CustomTuningSnapshot) == 0x198);
static_assert(sizeof(CustomTuningScreen) == 0x2d0);
static_assert(offsetof(CustomTuningScreen, package) == 0x10);
static_assert(offsetof(CustomTuningScreen, field_2c) == 0x2c);
static_assert(offsetof(CustomTuningScreen, field_30) == 0x30);
static_assert(offsetof(CustomTuningScreen, field_34) == 0x34);
static_assert(offsetof(CustomTuningScreen, field_b0) == 0xb0);
static_assert(offsetof(CustomTuningScreen, field_b4) == 0xb4);
static_assert(offsetof(CustomTuningScreen, field_bc) == 0xbc);
static_assert(offsetof(CustomTuningScreen, field_c0) == 0xc0);
static_assert(offsetof(CustomTuningScreen, field_c4) == 0xc4);
static_assert(offsetof(CustomTuningScreen, field_c8) == 0xc8);
static_assert(offsetof(CustomTuningScreen, field_d8) == 0xd8);
static_assert(offsetof(CustomTuningScreen, field_e0) == 0xe0);
static_assert(offsetof(CustomTuningScreen, field_f8) == 0xf8);
static_assert(offsetof(CustomTuningScreen, field_100) == 0x100);
static_assert(offsetof(CustomTuningScreen, field_104) == 0x104);
static_assert(offsetof(CustomTuningScreen, optionCount) == 0x10c);
static_assert(offsetof(CustomTuningScreen, unk_11e) == 0x11e);
static_assert(offsetof(CustomTuningScreen, helpText) == 0x124);
static_assert(offsetof(CustomTuningScreen, helpScrollBar) == 0x128);
static_assert(offsetof(CustomTuningScreen, field_12c) == 0x12c);
static_assert(offsetof(CustomTuningScreen, snapshot) == 0x130);
static_assert(offsetof(CustomTuningScreen, snapshot.rows) == 0x268);
static_assert(offsetof(CustomTuningScreen, presetWord) == 0x2c8);
static_assert(offsetof(CustomTuningScreen, helpShown) == 0x2cc);
static_assert(offsetof(CustomTuningScreen, field_2cd) == 0x2cd);

}  // namespace nfs::frontend
