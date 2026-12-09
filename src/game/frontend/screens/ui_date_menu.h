#pragma once
#include "core/original.h"
#include <cstddef>

namespace nfs::frontend {

// Existing table8A137C owner. Allocation589050 proves70 bytes; all offsets
// below are the existing observed fields plus the six constructor arrow seats.
struct __attribute__((may_alias)) UIDateMenu {
    union { unsigned table; unsigned field_0; };
    unsigned char unk_04[0xc];
    union { void* package; void* field_10; };
    unsigned char unk_14[0x18];
    union { void* dataWidgets[3]; struct { void* field_2c; void* field_30; void* field_34; }; };
    union { void* dayWidget; void* field_38; };
    union { void* monthWidget; void* field_3c; };
    union { void* yearWidget; void* field_40; };
    union { void* dateSource; void* field_44; };
    unsigned selectedField;
    unsigned day;
    unsigned month;
    unsigned short year;
    union { unsigned short yearCeiling; unsigned short field_56; };
    void* arrows[6];

    static UIDateMenu* __attribute__((naked, noipa)) Create(void* setup);
    static UIDateMenu* NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
        Construct(UIDateMenu* screen, void* setup);
    static void NFS_THISCALL __attribute__((noipa, force_align_arg_pointer)) Destroy(UIDateMenu* screen);
    static UIDateMenu* NFS_THISCALL __attribute__((naked, noipa)) Delete(UIDateMenu* screen, unsigned flags);

private:
    struct Construction;
    struct Creation;
    static UIDateMenu* __attribute__((noipa, force_align_arg_pointer))
        CreateBorrowed(void* const volatile& setup);
    static UIDateMenu* __attribute__((noipa, force_align_arg_pointer))
        DeleteFromFlags(UIDateMenu* screen, const volatile unsigned char& flags);
    void InitializeDefaults();
    void ResolveDataWidgets(void* firstPackage);
    void ImportDate(void* setup);
    void ResolveArrows();
    void ClampAndPublish();
};
static_assert(sizeof(UIDateMenu) == 0x70);
static_assert(offsetof(UIDateMenu, table) == 0);
static_assert(offsetof(UIDateMenu, package) == 0x10);
static_assert(offsetof(UIDateMenu, dataWidgets) == 0x2c);
static_assert(offsetof(UIDateMenu, dayWidget) == 0x38);
static_assert(offsetof(UIDateMenu, monthWidget) == 0x3c);
static_assert(offsetof(UIDateMenu, yearWidget) == 0x40);
static_assert(offsetof(UIDateMenu, dateSource) == 0x44);
static_assert(offsetof(UIDateMenu, selectedField) == 0x48);
static_assert(offsetof(UIDateMenu, day) == 0x4c);
static_assert(offsetof(UIDateMenu, month) == 0x50);
static_assert(offsetof(UIDateMenu, year) == 0x54);
static_assert(offsetof(UIDateMenu, yearCeiling) == 0x56);
static_assert(offsetof(UIDateMenu, arrows) == 0x58);
}  // namespace nfs::frontend
