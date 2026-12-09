#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::frontend {

// Observed 0x4c row. Initialization leaves the links, extent, color and padding
// untouched; image and payload cleanup remain external policies.
struct __attribute__((may_alias)) IconPanelItem {
    union { unsigned table; unsigned field_0; };
    union {
        struct { void* next; void* previous; };
        unsigned char pad_4[8];
    };
    union { unsigned key; unsigned unk_0c; unsigned field_c; };
    union { void* image; unsigned field_10; };
    union {
        struct {
            union { float x; unsigned xWord; unsigned field_14; };
            union { float y; unsigned yWord; unsigned field_18; };
            unsigned color;
        };
        unsigned unk_14[3];
    };
    union { unsigned char disabled; unsigned char field_20; };
    union {
        struct {
            union { unsigned char placeholder; unsigned char field_21; };
            unsigned char unk_22[2];
        };
        unsigned char unk_21[3];
    };
    union { float width; unsigned widthWord; };
    union { float height; unsigned heightWord; };
    union { void* payload; void* field_2c; unsigned unk_2c; };
    union { void* secondaryPayload; void* field_30; unsigned unk_30; };
    union { float targetScale; unsigned targetScaleWord; unsigned unk_34; unsigned field_34; };
    union { float started; unsigned startedWord; unsigned unk_38; unsigned field_38; };
    union { float duration; unsigned durationWord; unsigned unk_3c; unsigned field_3c; };
    union { float initialScale; unsigned initialScaleWord; unsigned unk_40; unsigned field_40; };
    union { unsigned char settled; unsigned char unk_44; unsigned char field_44; };
    union { unsigned char unk_45; unsigned char field_45; };
    union { unsigned char unk_46; unsigned char field_46; };
    unsigned char unk_47;
    union { unsigned optionalWord; unsigned unk_48; unsigned field_48; };

    // The choices use the existing pause catalogue names, not new row classes.
    enum class PauseOption : unsigned {
        Inline, ResumeRace, SwitchToTuning, RestartRace, SwitchToOptions, ResumeFreeRoam, QuitMainMenu, QuitQuickRace, QuitRaceToFreeRoam, QuitRace
    };
    IconPanelItem* InitializePauseOption(PauseOption option, unsigned key,
        void* payload, void* secondaryPayload, unsigned char available = 0);
    static IconPanelItem* NFS_THISCALL InitializePauseResumeRaceEntry(IconPanelItem*,
        unsigned, void*, void*) __attribute__((naked, noipa));
    static IconPanelItem* NFS_THISCALL InitializePauseSwitchToTuningEntry(IconPanelItem*,
        unsigned, void*, void*) __attribute__((naked, noipa));
    static IconPanelItem* NFS_THISCALL InitializePauseRestartRaceEntry(IconPanelItem*,
        unsigned, void*, void*) __attribute__((naked, noipa));
    static IconPanelItem* NFS_THISCALL InitializePauseSwitchToOptionsEntry(IconPanelItem*,
        unsigned, void*, void*) __attribute__((naked, noipa));
    static IconPanelItem* NFS_THISCALL InitializePauseResumeFreeRoamEntry(IconPanelItem*,
        unsigned, void*, void*, unsigned) __attribute__((naked, noipa));
    static IconPanelItem* NFS_THISCALL InitializePauseQuitMainMenuEntry(IconPanelItem*,
        unsigned, void*, void*) __attribute__((naked, noipa));
    static IconPanelItem* NFS_THISCALL InitializePauseQuitQuickRaceEntry(IconPanelItem*,
        unsigned, void*, void*) __attribute__((naked, noipa));
    static IconPanelItem* NFS_THISCALL InitializePauseQuitRaceToFreeRoamEntry(IconPanelItem*,
        unsigned, void*, void*) __attribute__((naked, noipa));
    static IconPanelItem* NFS_THISCALL InitializePauseQuitRaceEntry(IconPanelItem*,
        unsigned, void*, void*) __attribute__((naked, noipa));

    __attribute__((force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
    IconPanelItem* Initialize(unsigned key, void* payload, void* secondaryPayload);
    IconPanelItem* InitializeDerived(unsigned key, void* payload,
                                     void* secondaryPayload, unsigned derivedTable);
    __attribute__((force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
    IconPanelItem* InitializeBookEnd(unsigned key);
    __attribute__((force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
    void Destroy();
    __attribute__((force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
    IconPanelItem* Delete(const unsigned& flags);
    __attribute__((force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
    void AdoptImage(void* image);
    __attribute__((force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
    void BeginScaleAnimation(float target, float duration);

    static IconPanelItem* NFS_THISCALL InitializeStorage(IconPanelItem* item, unsigned key, void* payload, void* secondaryPayload)
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")));
    static IconPanelItem* NFS_THISCALL InitializeBookEndStorage(IconPanelItem* item, unsigned key)
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")));
    static void NFS_THISCALL DestroyStorage(IconPanelItem* item)
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")));
    static void NFS_THISCALL DestroyBookEndStorage(IconPanelItem* item)
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")));
    static IconPanelItem* NFS_THISCALL DeleteStorage(IconPanelItem* item, unsigned flags)
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")));
    static IconPanelItem* NFS_THISCALL DeleteBookEndStorage(IconPanelItem* item, unsigned flags)
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")));
    static void NFS_THISCALL AdoptImageStorage(IconPanelItem* item, void* image)
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")));
    static void NFS_THISCALL BeginScaleAnimationStorage(IconPanelItem* item, unsigned target, unsigned duration)
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")));

private:
    static IconPanelItem* InitializePauseOptionIncoming(IconPanelItem*,
        volatile unsigned* arguments, PauseOption)
        __attribute__((noipa, force_align_arg_pointer));
    __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
    IconPanelItem* InitializeArguments(unsigned key, void* const& payload,
                                       void* const& secondaryPayload);
    __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
    void BeginScaleAnimationWords(unsigned target, unsigned duration);
};
static_assert(sizeof(IconPanelItem) == 0x4c);
static_assert(offsetof(IconPanelItem, next) == 4);
static_assert(offsetof(IconPanelItem, image) == 0x10);
static_assert(offsetof(IconPanelItem, disabled) == 0x20);
static_assert(offsetof(IconPanelItem, width) == 0x24);
static_assert(offsetof(IconPanelItem, targetScale) == 0x34);
static_assert(offsetof(IconPanelItem, settled) == 0x44);
static_assert(offsetof(IconPanelItem, optionalWord) == 0x48);
}  // namespace nfs::frontend
