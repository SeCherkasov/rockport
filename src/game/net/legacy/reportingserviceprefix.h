#pragma once
#include <cstddef>

namespace nfs::net {
// Fixed accesses witnessed by 0x0085D140, 0x0085D320, 0x0085CD80 and
// 0x0085D110. This describes offsets, not an allocation or table capacity.
struct ReportingServicePrefix {
    void* field_00;
    void* field_04;
    unsigned char field_08[0x20];
    void* field_28;
    unsigned field_2c;
    unsigned field_30;
    void* field_34;
    void* field_38;
    unsigned char field_3c[0x30];
    void* field_6c;
    int field_70;
    unsigned char unknown_74[0x60];
    int field_d4;
    unsigned char unknown_d8[4];
    unsigned field_dc;
    unsigned field_e0;
    unsigned char unknown_e4[0x90];
    unsigned field_174;
    unsigned char unknown_178[8];
    unsigned field_180;
    int field_184;
    int field_188;
    int field_18c;
    int field_190;
    int field_194;
    unsigned char field_198[0xb0];
};
static_assert(offsetof(ReportingServicePrefix, field_00) == 0x00);
static_assert(offsetof(ReportingServicePrefix, field_04) == 0x04);
static_assert(offsetof(ReportingServicePrefix, field_08) == 0x08);
static_assert(offsetof(ReportingServicePrefix, field_28) == 0x28);
static_assert(offsetof(ReportingServicePrefix, field_2c) == 0x2c);
static_assert(offsetof(ReportingServicePrefix, field_30) == 0x30);
static_assert(offsetof(ReportingServicePrefix, field_34) == 0x34);
static_assert(offsetof(ReportingServicePrefix, field_38) == 0x38);
static_assert(offsetof(ReportingServicePrefix, field_3c) == 0x3c);
static_assert(offsetof(ReportingServicePrefix, field_6c) == 0x6c);
static_assert(offsetof(ReportingServicePrefix, field_70) == 0x70);
static_assert(offsetof(ReportingServicePrefix, field_d4) == 0xd4);
static_assert(offsetof(ReportingServicePrefix, field_dc) == 0xdc);
static_assert(offsetof(ReportingServicePrefix, field_e0) == 0xe0);
static_assert(offsetof(ReportingServicePrefix, field_174) == 0x174);
static_assert(offsetof(ReportingServicePrefix, field_180) == 0x180);
static_assert(offsetof(ReportingServicePrefix, field_184) == 0x184);
static_assert(offsetof(ReportingServicePrefix, field_188) == 0x188);
static_assert(offsetof(ReportingServicePrefix, field_18c) == 0x18c);
static_assert(offsetof(ReportingServicePrefix, field_190) == 0x190);
static_assert(offsetof(ReportingServicePrefix, field_194) == 0x194);
static_assert(offsetof(ReportingServicePrefix, field_198) == 0x198);
static_assert(sizeof(ReportingServicePrefix) == 0x248);
}  // namespace nfs::net
