#pragma once
#include <cstddef>

namespace nfs::net {
// 0x0079F090/0x0079E100 and the callback dispatch at 0x0079F224.
// Raw callback/context DWORD stores retain their bit aliases at actual users.
struct __attribute__((may_alias)) ReportingRuntimePrefix {
    void* field_00;
    void* field_04;
    void* field_08;
    unsigned field_0c;
    unsigned char field_10;
};
static_assert(offsetof(ReportingRuntimePrefix, field_04) == 4);
static_assert(offsetof(ReportingRuntimePrefix, field_08) == 8);
static_assert(offsetof(ReportingRuntimePrefix, field_0c) == 0xc);
static_assert(offsetof(ReportingRuntimePrefix, field_10) == 0x10);
static_assert(sizeof(ReportingRuntimePrefix) == 0x14);
}  // namespace nfs::net
