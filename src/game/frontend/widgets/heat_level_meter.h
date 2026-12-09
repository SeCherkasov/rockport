#pragma once
#if defined(__x86_64__)
#include "game/frontend/widgets/heat_level_numeric.h"
#else

#include <cstddef>
#include "core/original.h"

namespace nfs::frontend {
// Observed heat-level widget. The selected images retain external ownership policies.
struct __attribute__((may_alias)) HeatLevelMeter {
    union {
        struct {
            unsigned table;
            union { float minimum; unsigned minimumWord; };
            union { float maximum; unsigned maximumWord; };
            union { float value; unsigned valueWord; };
            union { float target; unsigned targetWord; };
            union { float previousTarget; unsigned previousTargetWord; };
            unsigned unk_18;
            union { void* levelImage; unsigned unk_1c; };
            union { void* overlayImage; unsigned unk_20; };
            union {
                void* leds[10];
                struct {
                    unsigned unk_24, unk_28, unk_2c, unk_30, unk_34;
                    unsigned unk_38, unk_3c, unk_40, unk_44, unk_48;
                };
            };
            void* indicatorObject;
        };
        struct {
            unsigned field_0;
            unsigned char pad_4[4];
            unsigned field_8;
            unsigned char pad_c[0xc];
            unsigned field_18;
            unsigned char pad_1c[4];
            void* field_20;
            unsigned char pad_24[0x2c];
        };
    };

    // Native storage boundaries borrow their argument homes for the existing algorithms.
    static __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
    HeatLevelMeter* NFS_THISCALL InitializeStorage(HeatLevelMeter* self);
    static __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
    void NFS_THISCALL DestroyStorage(HeatLevelMeter* self);
    static __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
    HeatLevelMeter* NFS_THISCALL DeleteStorage(HeatLevelMeter* self, unsigned flags);
    static __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
    void NFS_THISCALL SetValueStorage(HeatLevelMeter* self, float value);
    static __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
    void NFS_THISCALL SetTargetStorage(HeatLevelMeter* self, float target);
    static __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
    void NFS_THISCALL BindStorage(HeatLevelMeter* self, const char* package, unsigned,
                                 float minimum, float maximum, float value, float target);
    static __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
    void NFS_THISCALL RefreshStorage(HeatLevelMeter* self);

    HeatLevelMeter* Initialize();
    void Destroy();
    HeatLevelMeter* Delete(const unsigned& flags);
    void SetValue(float value);
    void SetTarget(float target);
    void Bind(const char* package, float minimum, float maximum, float value, float target);
    void Refresh();

private:
    void SetValueArgument(float& value);
    void SetTargetArgument(float& target);
    void BindArguments(const char* const& package, const float& minimum,
                       const float& maximum, const float& value, const float& target);
};
static_assert(sizeof(HeatLevelMeter) == 0x50);
static_assert(offsetof(HeatLevelMeter, minimum) == 4);
static_assert(offsetof(HeatLevelMeter, maximum) == 8);
static_assert(offsetof(HeatLevelMeter, value) == 0xc);
static_assert(offsetof(HeatLevelMeter, target) == 0x10);
static_assert(offsetof(HeatLevelMeter, previousTarget) == 0x14);
static_assert(offsetof(HeatLevelMeter, levelImage) == 0x1c);
static_assert(offsetof(HeatLevelMeter, overlayImage) == 0x20);
static_assert(offsetof(HeatLevelMeter, leds) == 0x24);
static_assert(offsetof(HeatLevelMeter, indicatorObject) == 0x4c);
}  // namespace nfs::frontend

#endif
