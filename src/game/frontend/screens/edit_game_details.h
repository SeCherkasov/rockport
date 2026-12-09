#pragma once

#include "game/frontend/screens/base_screen.h"
#include "game/frontend/widgets/slider_row_list.h"
#include "game/frontend/widgets/option_text_datum.h"
#include "core/opaque.h"

namespace nfs::race { struct RaceParameters; }

namespace nfs::frontend {

struct __attribute__((may_alias)) RaceModeChoice {
    unsigned table;
    OptionRowLink link;
    unsigned kind;
    unsigned nameKey;
    unsigned widgetTag;
};
struct __attribute__((may_alias)) RaceTrackChoice {
    OptionRowLink link;
    const race::RaceParameters* track;
    unsigned char enabled;
    unsigned char unk_0d[3];
    unsigned unk_10;
};

// Borrowed package-element prefix; fields after the tag remain unspecified.
struct __attribute__((may_alias)) RaceModeWidget {
    unsigned char unk_00[0x18];
    unsigned kind;
    unsigned flags;
    unsigned unk_20;
    unsigned tag;
};

// Observed prefix only: the native allocation's complete size is not inferred.
struct __attribute__((may_alias)) EditGameDetails {
    union {
        BaseScreen base;
        struct { unsigned char unk_00[0x10]; char* field_10; unsigned char unk_14[0x18]; };
    };
    union {
        SliderRowList options;
        struct {
            void* field_2c; unsigned char unk_30[0x20]; void* field_50;
            unsigned char unk_54[4]; void* field_58; unsigned char unk_5c[0x84];
        };
    };
    union { OptionRowLink modes; struct { void* field_e0; void* unk_e4; }; };
    union { OptionRowLink circuits; struct { void* field_e8; void* unk_ec; }; };
    union { OptionRowLink sprints; struct { void* field_f0; void* unk_f4; }; };
    union { OptionRowLink drags; struct { void* field_f8; void* unk_fc; }; };
    union { RaceModeChoice* mode; void* field_100; };
    union { RaceTrackChoice* circuit; void* field_104; };
    union { RaceTrackChoice* sprint; void* field_108; };
    union { RaceTrackChoice* drag; void* field_10c; };
    union { RaceTrackChoice* selectedTrack; void* field_110; };
    union { unsigned laps; unsigned field_114; };
    union { unsigned racers; unsigned field_118; };
    unsigned char traffic;
    unsigned char catchUp;
    unsigned char collision;

    // Native cdecl factory; allocation failure does not read the setup home.
    static EditGameDetails* __attribute__((noipa, force_align_arg_pointer,
        optimize("no-optimize-sibling-calls"))) Create(void* setup);
    EditGameDetails* Initialize(void* setup);
    void Destroy();
    // Storage-facing original thiscall entry; no stack arguments or result contract.
    static void NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
        DestroyStorage(void* storage);
    void SetupRows();
    void ApplySelectedMode();
    void PublishTrackDetails();
    void StepSelectedOption(const int& forward);
    void HandleMessage(unsigned message, void* widget);
    int TakeMouseArrow(const unsigned& code);
    void PublishPositionSelection();

private:
    struct Allocation;
    static EditGameDetails* __attribute__((noipa, force_align_arg_pointer))
        CreateBorrowed(void* const volatile* setup);
    static void __attribute__((noipa, force_align_arg_pointer)) ConstructAllocation(void*);
    static void __attribute__((noipa, force_align_arg_pointer)) ReleaseAllocation(void*);
    struct Lifetime;
    struct RoomSettings { const race::RaceParameters* chosen; int tag; unsigned char laps; unsigned char racers; };
    static void Construct(void*);
    static void DestroyBody(void*);
    static void ReleasePart(void*);
    static void UnwindLifetime(void*);
    static void ClearTrackChoices(OptionRowLink*);
    void CloseAndAnnounce();
    void SelectMousePosition(void* widget);
    void PressMouseArrow(unsigned arrowName, unsigned announcement);
    static void* FindPackageWidget(const char* package, unsigned key);
    void BuildOptionRows(char* text);
    void BuildModes();
    void BuildTrackCatalogues();
    RoomSettings ReadRoomSettings();
    void RestoreMode(const race::RaceParameters* chosen);
    void RestoreTrack(const RoomSettings& settings);
    void PublishInitialCaptions(const RoomSettings& settings, char* text);
    void* PublishFlags();
    void ArmControls(void* stack);
    void AddCaption(const char* text, bool enabled);
    void ClearWidgetEntry(unsigned widget, unsigned entry);
    void* ClearInlineWidgetPair(unsigned first, unsigned second, unsigned entry,
                               bool prepareControls = false);
    void* DatumAt(int index);
    void PublishCount(unsigned& count, int index, char* text);
    void ToggleFlag(unsigned char& flag, int index);
    void FormatTrackName(char* text, int size);
    void FormatTrackLength(char* text, int size);
    void PublishLapDetail(char* text);
    static void Append(OptionRowLink* head, OptionRowLink* link);
    static RaceModeChoice* ModeOf(OptionRowLink* link);
    static OptionRowLink* LinkOf(RaceModeChoice* choice);
    static OptionRowLink* StepLink(OptionRowLink* link, OptionRowLink* head, bool forward);
    static char* DatumText(void* datum);
    static char* ColumnText(void* datum);
};

static_assert(sizeof(RaceModeChoice) == 0x18);
static_assert(offsetof(RaceModeChoice, link) == 4);
static_assert(offsetof(RaceModeChoice, kind) == 0xc);
static_assert(offsetof(RaceModeChoice, nameKey) == 0x10);
static_assert(offsetof(RaceModeChoice, widgetTag) == 0x14);
static_assert(sizeof(RaceTrackChoice) == 0x14);
static_assert(offsetof(RaceTrackChoice, track) == 8);
static_assert(offsetof(RaceTrackChoice, enabled) == 0xc);
static_assert(offsetof(RaceTrackChoice, unk_10) == 0x10);
static_assert(offsetof(RaceModeWidget, flags) == 0x1c);
static_assert(offsetof(RaceModeWidget, tag) == 0x24);
static_assert(offsetof(EditGameDetails, field_10) == 0x10);
static_assert(offsetof(EditGameDetails, options) == 0x2c);
static_assert(offsetof(EditGameDetails, field_50) == 0x50);
static_assert(offsetof(EditGameDetails, field_58) == 0x58);
static_assert(offsetof(EditGameDetails, modes) == 0xe0);
static_assert(offsetof(EditGameDetails, circuits) == 0xe8);
static_assert(offsetof(EditGameDetails, sprints) == 0xf0);
static_assert(offsetof(EditGameDetails, drags) == 0xf8);
static_assert(offsetof(EditGameDetails, mode) == 0x100);
static_assert(offsetof(EditGameDetails, circuit) == 0x104);
static_assert(offsetof(EditGameDetails, sprint) == 0x108);
static_assert(offsetof(EditGameDetails, drag) == 0x10c);
static_assert(offsetof(EditGameDetails, selectedTrack) == 0x110);
static_assert(offsetof(EditGameDetails, laps) == 0x114);
static_assert(offsetof(EditGameDetails, racers) == 0x118);
static_assert(offsetof(EditGameDetails, traffic) == 0x11c);
static_assert(offsetof(EditGameDetails, catchUp) == 0x11d);
static_assert(offsetof(EditGameDetails, collision) == 0x11e);
}  // namespace nfs::frontend
