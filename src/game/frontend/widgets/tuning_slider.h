#pragma once
#if defined(__x86_64__)
#include "game/frontend/widgets/widget_numeric.h"
#else

#include "game/frontend/widgets/slider_control.h"

#include <cstddef>

namespace nfs::frontend {

struct __attribute__((may_alias)) TuningSlider {
    using Control = SliderControl;

    union { unsigned table; unsigned field_0; };
    unsigned char pad_4[0x26];
    union { unsigned char accepted; unsigned char field_2a; };
    unsigned char pad_2b[1];
    union { void* label; void* field_2c; };
    union { void* valueText; void* field_30; };
    unsigned char pad_34[0x28];
    union { void* group; void* field_5c; };
    union {
        Control left;
        struct {
            unsigned field_60;
            unsigned char pad_64[0x18];
            float field_7c;
            float field_80;
            unsigned char pad_84[4];
            float field_88;
            unsigned char pad_8c[0x10];
        };
    };
    union {
        Control right;
        struct {
            unsigned field_9c;
            unsigned char pad_a0[0x18];
            float field_b8;
            float field_bc;
            unsigned char pad_c0[4];
            float field_c4;
            unsigned char pad_c8[0x10];
        };
    };
    union { unsigned captionKey; unsigned field_d8; };
    union { unsigned unkDcWord; unsigned field_dc; };
    union { unsigned minimumWord; float minimum; float field_e0; };
    union { unsigned maximumWord; float maximum; float field_e4; };
    union { unsigned valueWord; float value; float field_e8; };
    union { unsigned stepWord; float step; float field_ec; };
    union { unsigned char enabled; unsigned char field_f0; };
    unsigned char pad_f1[3];
    union { unsigned settingWord; unsigned field_f4; };

    void Initialize(unsigned setting, unsigned caption, unsigned unkDc,
                    unsigned char enabledByte);
    void Destroy();
    TuningSlider* __attribute__((noipa)) Delete(const volatile unsigned char* flags);
    void Act(unsigned ignoredWord, unsigned action)
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")));
    static void NFS_STDCALL CheckMouse(unsigned first, unsigned second, unsigned third);
    void Position();
    void Refresh();
    void Focus(unsigned contextWord);
    void UnsetFocus();
    void* ResolveGroup(const char* package, const void* rawKey);
    void InitializeArrows(void* package, const char* stem);
    void SetRange(unsigned lowWord, unsigned highWord, unsigned incrementWord,
                  unsigned currentWord)
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")));
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        ActStorage(TuningSlider* slider, unsigned ignoredWord, unsigned action);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        SetRangeStorage(TuningSlider* slider, unsigned lowWord, unsigned highWord,
                        unsigned incrementWord, unsigned currentWord);
    static TuningSlider* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        InitializeStorage(TuningSlider* slider, unsigned setting, unsigned caption,
                          unsigned unkDc, unsigned char enabledByte);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        DestroyStorage(TuningSlider* slider);
    static TuningSlider* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        DeleteStorage(TuningSlider* slider, unsigned flags);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        RefreshStorage(TuningSlider* slider);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        PositionStorage(TuningSlider* slider);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        FocusStorage(TuningSlider* slider, unsigned contextWord);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        UnsetFocusStorage(TuningSlider* slider);
    static void* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        ResolveGroupStorage(TuningSlider* slider, const char* package, const void* rawKey);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        InitializeArrowsStorage(TuningSlider* slider, void* package, const char* stem);

private:
    void __attribute__((noipa)) ActBorrowed(volatile unsigned* action);
    void __attribute__((noipa)) SetRangeBorrowed(
        const volatile unsigned* lowWord, volatile unsigned* highWord,
        const volatile unsigned* incrementWord,
        const volatile unsigned* currentWord);
    void __attribute__((noipa)) InitializeBorrowed(
        const volatile unsigned* setting, const volatile unsigned* caption,
        const volatile unsigned* unkDc, const volatile unsigned char* enabledByte);
    void __attribute__((noipa)) InitializeArrowsBorrowed(
        void* const volatile* package, const char* stem);
};

static_assert(sizeof(TuningSlider::Control) == 0x3c);
static_assert(offsetof(TuningSlider::Control, upperWord) == 0x1c);
static_assert(offsetof(TuningSlider::Control, lowerWord) == 0x20);
static_assert(offsetof(TuningSlider::Control, previousWord) == 0x24);
static_assert(offsetof(TuningSlider::Control, valueWord) == 0x28);
static_assert(sizeof(TuningSlider) == 0xf8);
static_assert(offsetof(TuningSlider, table) == 0);
static_assert(offsetof(TuningSlider, accepted) == 0x2a);
static_assert(offsetof(TuningSlider, label) == 0x2c);
static_assert(offsetof(TuningSlider, valueText) == 0x30);
static_assert(offsetof(TuningSlider, group) == 0x5c);
static_assert(offsetof(TuningSlider, left) == 0x60);
static_assert(offsetof(TuningSlider, right) == 0x9c);
static_assert(offsetof(TuningSlider, captionKey) == 0xd8);
static_assert(offsetof(TuningSlider, unkDcWord) == 0xdc);
static_assert(offsetof(TuningSlider, minimumWord) == 0xe0);
static_assert(offsetof(TuningSlider, maximumWord) == 0xe4);
static_assert(offsetof(TuningSlider, valueWord) == 0xe8);
static_assert(offsetof(TuningSlider, stepWord) == 0xec);
static_assert(offsetof(TuningSlider, enabled) == 0xf0);
static_assert(offsetof(TuningSlider, settingWord) == 0xf4);

}  // namespace nfs::frontend

#endif
