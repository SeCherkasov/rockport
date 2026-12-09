#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::render {

// TextureInfoPlatInterface, as its methods read it. Offsets and types are
// from 0x006DDD90 and the initializer 0x004FD070. This prefix ends at
// +0x7C; it does not establish the size of every allocated texture object.
// The +0x68 pointee is only read at +0x10 in 0x006DDED7. This
// describes that prefix without identifying its full object or size.
struct TextureInfoField68Prefix {
    unsigned char unk_00[0x10];
    unsigned field_10;
};
static_assert(offsetof(TextureInfoField68Prefix, field_10) == 0x10);

struct TextureRecordArguments;

struct TextureInfoPlatInterface {
    // Ten DWORD arguments; returns the late owner word in full EAX.
    static void* NFS_THISCALL __attribute__((naked, noipa)) InitializeRecord(
        TextureInfoPlatInterface* self, const void* name, void* owner,
        unsigned width, unsigned height, unsigned format, const unsigned* extra,
        unsigned tag, unsigned first, unsigned second, unsigned unused);

private:
    static void* __attribute__((noipa, force_align_arg_pointer)) InitializeRecordBorrowed(
        TextureInfoPlatInterface* self, TextureRecordArguments& arguments);

public:
    void* field_00;
    unsigned char pad_04[0x8];
    char field_0c[0x18];
    unsigned field_24;
    unsigned char pad_28[0x8];
    unsigned field_30;
    unsigned field_34;
    unsigned field_38;
    unsigned field_3c;
    int field_40;
    short field_44;
    short field_46;
    unsigned char field_48;
    unsigned char field_49;
    unsigned char field_4a;
    unsigned char field_4b;
    unsigned short field_4c;
    signed char field_4e;
    unsigned char field_4f;
    unsigned char pad_50[0x1];
    unsigned char field_51;
    unsigned char field_52;
    unsigned char pad_53[0x1];
    unsigned char field_54;
    unsigned char field_55;
    unsigned char field_56;
    unsigned char field_57;
    unsigned char pad_58[0x6];
    unsigned short field_5e;
    unsigned short field_60;
    unsigned short field_62;
    unsigned short field_64;
    unsigned char pad_66[0x2];
    TextureInfoField68Prefix* field_68;
    TextureInfoPlatInterface* field_6c;
    const unsigned char* field_70;
    const unsigned* field_74;
    unsigned field_78;
};

static_assert(offsetof(TextureInfoPlatInterface, field_00) == 0x0);
static_assert(offsetof(TextureInfoPlatInterface, field_0c) == 0xc);
static_assert(offsetof(TextureInfoPlatInterface, field_24) == 0x24);
static_assert(offsetof(TextureInfoPlatInterface, field_30) == 0x30);
static_assert(offsetof(TextureInfoPlatInterface, field_34) == 0x34);
static_assert(offsetof(TextureInfoPlatInterface, field_3c) == 0x3c);
static_assert(offsetof(TextureInfoPlatInterface, field_48) == 0x48);
static_assert(offsetof(TextureInfoPlatInterface, field_49) == 0x49);
static_assert(offsetof(TextureInfoPlatInterface, field_4b) == 0x4b);
static_assert(offsetof(TextureInfoPlatInterface, field_4c) == 0x4c);
static_assert(offsetof(TextureInfoPlatInterface, field_4f) == 0x4f);
static_assert(offsetof(TextureInfoPlatInterface, field_51) == 0x51);
static_assert(offsetof(TextureInfoPlatInterface, field_52) == 0x52);
static_assert(offsetof(TextureInfoPlatInterface, field_55) == 0x55);
static_assert(offsetof(TextureInfoPlatInterface, field_56) == 0x56);
static_assert(offsetof(TextureInfoPlatInterface, field_57) == 0x57);
static_assert(offsetof(TextureInfoPlatInterface, field_5e) == 0x5e);
static_assert(offsetof(TextureInfoPlatInterface, field_60) == 0x60);
static_assert(offsetof(TextureInfoPlatInterface, field_62) == 0x62);
static_assert(offsetof(TextureInfoPlatInterface, field_64) == 0x64);
static_assert(offsetof(TextureInfoPlatInterface, field_6c) == 0x6c);
static_assert(offsetof(TextureInfoPlatInterface, field_74) == 0x74);
static_assert(offsetof(TextureInfoPlatInterface, field_78) == 0x78);

static_assert(offsetof(TextureInfoPlatInterface, field_38) == 0x38);
static_assert(offsetof(TextureInfoPlatInterface, field_40) == 0x40);
static_assert(offsetof(TextureInfoPlatInterface, field_44) == 0x44);
static_assert(offsetof(TextureInfoPlatInterface, field_46) == 0x46);
static_assert(offsetof(TextureInfoPlatInterface, field_4a) == 0x4a);
static_assert(offsetof(TextureInfoPlatInterface, field_4e) == 0x4e);
static_assert(offsetof(TextureInfoPlatInterface, field_54) == 0x54);
static_assert(offsetof(TextureInfoPlatInterface, field_68) == 0x68);
static_assert(offsetof(TextureInfoPlatInterface, field_70) == 0x70);

}  // namespace nfs::render
