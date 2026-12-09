#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::frontend {

// feDialogScreen, as its methods read it. Offsets are from the bodies at
// 0x0057EE60, 0x0058F720; factory598330 allocates the full 0x27c bytes.
// The words at +0x234 and +0x260 are read as int and as unsigned and stay
// At<> in the bodies.
// The fields +0x0, +0x258 are read by the body at 0x0057F0D0 (this-flow
// attribution).
struct __attribute__((may_alias)) feDialogScreen {
    unsigned field_0;
    unsigned char pad_4[0xc];
    void* field_10;
    unsigned char pad_14[0x18];
    void* field_2c;
    int field_30;
    char field_34;
    unsigned char pad_35[0x203];
    unsigned field_238;
    void* field_23c;
    unsigned field_240;
    void* field_244;
    unsigned field_248;
    void* field_24c;
    void* field_250;
    int field_254;
    unsigned field_258;
    unsigned char pad_25c[0xa];
    unsigned char field_266;
    unsigned char pad_267[0x5];
    void* field_26c;
    float field_270;
    unsigned field_274;
    int field_278;

    static feDialogScreen* __attribute__((naked, noipa)) Create(void* setup);
    static feDialogScreen* NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
        Construct(feDialogScreen* self, void* setup);
    static void NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
        Destroy(feDialogScreen* self);
    static feDialogScreen* NFS_THISCALL __attribute__((naked, noipa))
        Delete(feDialogScreen* self, unsigned flags);
    static void NFS_THISCALL PublishConfiguration(feDialogScreen* screen)
        __attribute__((force_align_arg_pointer));
    static void NFS_THISCALL HandleNotification(feDialogScreen* self, unsigned message,
                                               void* second, unsigned third, unsigned fourth)
        __attribute__((force_align_arg_pointer));
private:
    void RestoreChoice();
    void CommitChoice(void* second);
    void NavigateChoice(unsigned message, void* second);
    void UpdateTimedCaption();
    struct Presentation;
    void PublishCaption(const Presentation& view);
    void PublishRows(const Presentation& view);
    void PublishTextFitting(const Presentation& view);
    void PublishPanelShape(const Presentation& view);
    struct Lifetime;
    static feDialogScreen* __attribute__((noipa, force_align_arg_pointer))
        CreateBorrowed(void* const volatile& setup);
    static feDialogScreen* __attribute__((noipa, force_align_arg_pointer))
        DeleteFromFlags(feDialogScreen* self, const volatile unsigned char& flags);
    void InitializeConfig();
    void CopyConfig(void* setup);
    void PublishConstructionTime();
    void QueueResult(unsigned message);
};
static_assert(sizeof(feDialogScreen) == 0x27c);

static_assert(offsetof(feDialogScreen, field_0) == 0x0);
static_assert(offsetof(feDialogScreen, field_10) == 0x10);
static_assert(offsetof(feDialogScreen, field_2c) == 0x2c);
static_assert(offsetof(feDialogScreen, field_30) == 0x30);
static_assert(offsetof(feDialogScreen, field_34) == 0x34);
static_assert(offsetof(feDialogScreen, field_238) == 0x238);
static_assert(offsetof(feDialogScreen, field_23c) == 0x23c);
static_assert(offsetof(feDialogScreen, field_240) == 0x240);
static_assert(offsetof(feDialogScreen, field_244) == 0x244);
static_assert(offsetof(feDialogScreen, field_248) == 0x248);
static_assert(offsetof(feDialogScreen, field_24c) == 0x24c);
static_assert(offsetof(feDialogScreen, field_250) == 0x250);
static_assert(offsetof(feDialogScreen, field_254) == 0x254);
static_assert(offsetof(feDialogScreen, field_258) == 0x258);
static_assert(offsetof(feDialogScreen, field_266) == 0x266);
static_assert(offsetof(feDialogScreen, field_26c) == 0x26c);
static_assert(offsetof(feDialogScreen, field_270) == 0x270);
static_assert(offsetof(feDialogScreen, field_274) == 0x274);
static_assert(offsetof(feDialogScreen, field_278) == 0x278);

}  // namespace nfs::frontend
