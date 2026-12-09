#pragma once
#if defined(__x86_64__)
#include "game/frontend/widgets/widget_numeric.h"
#else

#include "game/frontend/widgets/slider_control.h"

#include <cstddef>

namespace nfs::frontend {

// The observed state ends at +0x44; the outer allocation is not owned here.
struct __attribute__((may_alias)) TwoStageSlider {
    struct Table {
        SliderControl::Table control;
        unsigned (NFS_THISCALL* bindAndConfigure)(
            TwoStageSlider*, unsigned, unsigned, unsigned, unsigned, unsigned, unsigned,
            unsigned, unsigned);
        unsigned (NFS_THISCALL* configure)(
            TwoStageSlider*, unsigned, unsigned, unsigned, unsigned, unsigned, unsigned);
    };

    union {
        SliderControl control;
        // The old header exposed these field names to unconverted callers.
        struct {
            unsigned char pad_0[4];
            void* field_4;
            void* field_8;
            void* field_c;
            unsigned char pad_10[8];
            void* field_18;
            float field_1c;
            float field_20;
            unsigned char pad_24[4];
            float field_28;
            float field_2c;
            float field_30;
            float field_34;
            unsigned char pad_38[4];
        };
    };
    union { void* secondBar; void* field_3c; };
    union { unsigned secondaryWord; float secondaryValue; float field_40; };

    void Initialize() __attribute__((force_align_arg_pointer,
                                    optimize("no-optimize-sibling-calls")));
    void Destroy() __attribute__((force_align_arg_pointer,
                                 optimize("no-optimize-sibling-calls")));
    TwoStageSlider* Delete(unsigned flags)
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")));
    void SetSecondaryValue(unsigned valueWord)
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")));
    void Bind(void* page, const char* name)
        __attribute__((force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")));
    void SetHidden(char hidden)
        __attribute__((force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")));
    void Configure(unsigned lowerWord, unsigned upperWord, unsigned stepWord,
                   unsigned valueWord, unsigned secondaryWord,
                   unsigned scaleWord)
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")));
    void BindAndConfigure(unsigned pageWord, unsigned nameWord,
                          unsigned lowerWord, unsigned upperWord,
                          unsigned stepWord, unsigned valueWord,
                          unsigned secondaryWord, unsigned scaleWord)
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")));
    void UpdateGeometry() __attribute__((force_align_arg_pointer,
                                        optimize("no-optimize-sibling-calls")));

    static TwoStageSlider* NFS_THISCALL InitializeStorage(TwoStageSlider* self)
        __attribute__((force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")));
    static void NFS_THISCALL DestroyStorage(TwoStageSlider* self)
        __attribute__((force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")));
    static TwoStageSlider* NFS_THISCALL DeleteStorage(TwoStageSlider* self,
                                                    unsigned flags)
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")));
    static void NFS_THISCALL SetSecondaryValueStorage(TwoStageSlider* self,
                                                     unsigned valueWord)
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")));
    static void NFS_THISCALL BindStorage(TwoStageSlider* self, void* page,
                                        const char* name)
        __attribute__((force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")));
    static void NFS_THISCALL SetHiddenStorage(TwoStageSlider* self, char hidden)
        __attribute__((force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")));
    // These native replies transport the observed full physical EAX word.
    static unsigned NFS_THISCALL ConfigureStorage(
        TwoStageSlider* self, unsigned lowerWord, unsigned upperWord,
        unsigned stepWord, unsigned valueWord, unsigned secondaryWord,
        unsigned scaleWord)
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")));
    static unsigned NFS_THISCALL BindAndConfigureStorage(
        TwoStageSlider* self, unsigned pageWord, unsigned nameWord,
        unsigned lowerWord, unsigned upperWord, unsigned stepWord,
        unsigned valueWord, unsigned secondaryWord, unsigned scaleWord)
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")));
    static void NFS_THISCALL UpdateGeometryStorage(TwoStageSlider* self)
        __attribute__((force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")));

    const volatile Table& Dispatch() const volatile {
        return *reinterpret_cast<const volatile Table*>(control.table);
    }

private:
    TwoStageSlider* DeleteBorrowed(const volatile unsigned char* flags)
        __attribute__((noipa));
    void SetSecondaryValueBorrowed(volatile unsigned* valueWord)
        __attribute__((noipa));
    unsigned ConfigureBorrowed(volatile unsigned* words)
        __attribute__((noipa));
    unsigned BindAndConfigureBorrowed(volatile unsigned* words)
        __attribute__((noipa));
};

static_assert(sizeof(TwoStageSlider) == 0x44);
static_assert(sizeof(TwoStageSlider::Table) == 0x30);
static_assert(offsetof(TwoStageSlider, control) == 0);
static_assert(offsetof(TwoStageSlider, secondBar) == 0x3c);
static_assert(offsetof(TwoStageSlider, secondaryWord) == 0x40);
static_assert(offsetof(TwoStageSlider, field_4) == 4);
static_assert(offsetof(TwoStageSlider, field_8) == 8);
static_assert(offsetof(TwoStageSlider, field_c) == 0xc);
static_assert(offsetof(TwoStageSlider, field_18) == 0x18);
static_assert(offsetof(TwoStageSlider, field_1c) == 0x1c);
static_assert(offsetof(TwoStageSlider, field_20) == 0x20);
static_assert(offsetof(TwoStageSlider, field_28) == 0x28);
static_assert(offsetof(TwoStageSlider, field_2c) == 0x2c);
static_assert(offsetof(TwoStageSlider, field_30) == 0x30);
static_assert(offsetof(TwoStageSlider, field_34) == 0x34);
static_assert(offsetof(TwoStageSlider, field_3c) == 0x3c);
static_assert(offsetof(TwoStageSlider, field_40) == 0x40);

}  // namespace nfs::frontend

#endif
