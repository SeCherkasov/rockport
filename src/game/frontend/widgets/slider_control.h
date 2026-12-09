#pragma once
#if defined(__x86_64__)
#include "game/frontend/widgets/widget_numeric.h"
#else

#include "core/original.h"

#include <cstddef>

namespace nfs::frontend {

struct __attribute__((may_alias)) SliderControl {
    struct Table {
        void* (NFS_THISCALL* deleteControl)(void*, unsigned);
        bool (NFS_THISCALL* step)(void*, unsigned);
        void (NFS_THISCALL* bindAndConfigure)(
            void*, unsigned, unsigned, unsigned, unsigned, unsigned, unsigned,
            unsigned);
        void (NFS_THISCALL* bind)(void*, void*, const char*);
        void (NFS_THISCALL* configure)(
            void*, unsigned, unsigned, unsigned, unsigned, unsigned);
        void (NFS_THISCALL* setHidden)(void*, char);
        void (NFS_THISCALL* highlight)(void*);
        void (NFS_THISCALL* unhighlight)(void*);
        void (NFS_THISCALL* setOrigin)(void*, unsigned, unsigned);
        void (NFS_THISCALL* updateGeometry)(void*);
    };

    union { unsigned table; unsigned char pad_0[4]; };
    union {
        struct {
            union { void* frame; void* node; void* field_4; };
            union { void* bar; void* field_8; };
            union { void* unkC; void* field_c; };
            union { void* firstMarker; void* field_10; };
            union { void* secondMarker; void* field_14; };
            union { void* label; void* field_18; };
            union { unsigned upperWord; float upper; float field_1c; };
            union { unsigned lowerWord; float lower; float field_20; };
            union { unsigned previousWord; float previous; float field_24; };
            union { unsigned valueWord; float value; float field_28; };
            union {
                struct {
                    union {
                        unsigned initialWord;
                        float initial;
                        unsigned char pad_2c[4];
                    };
                    union { unsigned stepWord; float increment; float field_30; };
                    union { unsigned scaleWord; float scale; float field_34; };
                    unsigned unk_38;
                };
                unsigned unk_2c[4];
            };
        };
        unsigned unk_4[6];
        struct { unsigned unkFirstWord; unsigned unk_8[13]; };
    };

    void Initialize();
    void ClearState();
    void Destroy();
    SliderControl* Delete(unsigned flags);
    long double Value() const;
    bool Step(unsigned message);
    void BindAndConfigure(unsigned pageWord, unsigned nameWord,
                          unsigned lowerWord, unsigned upperWord,
                          unsigned incrementWord, unsigned startWord,
                          unsigned scaleWord);
    void Bind(void* page, const char* name);
    void Configure(unsigned lowerWord, unsigned upperWord,
                   unsigned incrementWord, unsigned startWord,
                   unsigned scaleWord);
    void SetValue(unsigned valueWord);
    void SetHidden(char hidden);
    void Highlight();
    void Unhighlight();
    void SetOrigin(unsigned xWord, unsigned yWord);
    void UpdateGeometry();

    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        DestroyStorage(SliderControl* control);
    static long double NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        ValueStorage(const SliderControl* control);
    static SliderControl* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        DeleteStorage(SliderControl* control, unsigned flags);
    static SliderControl* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        InitializeStorage(SliderControl* control);
    static bool NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        StepStorage(SliderControl* control, unsigned message);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        BindAndConfigureStorage(SliderControl* control, unsigned pageWord, unsigned nameWord,
                                unsigned lowerWord, unsigned upperWord,
                                unsigned incrementWord, unsigned startWord,
                                unsigned scaleWord);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        ConfigureStorage(SliderControl* control, unsigned lowerWord, unsigned upperWord,
                         unsigned incrementWord, unsigned startWord, unsigned scaleWord);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        UpdateGeometryStorage(SliderControl* control);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        SetHiddenStorage(SliderControl* control, char hidden);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        SetValueStorage(SliderControl* control, unsigned valueWord);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        HighlightStorage(SliderControl* control);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        UnhighlightStorage(SliderControl* control);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        SetOriginStorage(SliderControl* control, unsigned xWord, unsigned yWord);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        BindStorage(SliderControl* control, void* page, const char* name);

    const volatile Table& Dispatch() const volatile {
        return *reinterpret_cast<const volatile Table*>(table);
    }
private:
    bool __attribute__((noipa)) StepBorrowed(volatile unsigned* message);
    void __attribute__((noipa)) BindAndConfigureBorrowed(
        unsigned pageWord, unsigned nameWord, const volatile unsigned* lowerWord,
        const volatile unsigned* upperWord, const volatile unsigned* incrementWord,
        const volatile unsigned* startWord, const volatile unsigned* scaleWord);
    void __attribute__((noipa)) ConfigureBorrowed(
        const volatile unsigned* lowerWord, const volatile unsigned* upperWord,
        const volatile unsigned* incrementWord, const volatile unsigned* startWord,
        const volatile unsigned* scaleWord);
    void __attribute__((noipa)) SetValueBorrowed(volatile unsigned* valueWord);
};

static_assert(sizeof(SliderControl) == 0x3c);
static_assert(sizeof(SliderControl::Table) == 0x28);
static_assert(offsetof(SliderControl, frame) == 4);
static_assert(offsetof(SliderControl, bar) == 8);
static_assert(offsetof(SliderControl, unkC) == 0xc);
static_assert(offsetof(SliderControl, firstMarker) == 0x10);
static_assert(offsetof(SliderControl, secondMarker) == 0x14);
static_assert(offsetof(SliderControl, label) == 0x18);
static_assert(offsetof(SliderControl, upperWord) == 0x1c);
static_assert(offsetof(SliderControl, lowerWord) == 0x20);
static_assert(offsetof(SliderControl, previousWord) == 0x24);
static_assert(offsetof(SliderControl, valueWord) == 0x28);
static_assert(offsetof(SliderControl, initialWord) == 0x2c);
static_assert(offsetof(SliderControl, stepWord) == 0x30);
static_assert(offsetof(SliderControl, scaleWord) == 0x34);
static_assert(offsetof(SliderControl, unk_38) == 0x38);

}  // namespace nfs::frontend

#endif
