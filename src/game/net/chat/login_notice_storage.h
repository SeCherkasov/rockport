#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {

struct LoginNoticeRecord {
    unsigned unk_00;
    const char* title;
    const char* message;
    const char* instructions;
};
static_assert(sizeof(LoginNoticeRecord) == 0x10);
static_assert(offsetof(LoginNoticeRecord, title) == 0x04);
static_assert(offsetof(LoginNoticeRecord, message) == 0x08);
static_assert(offsetof(LoginNoticeRecord, instructions) == 0x0c);
using LoginNoticeRecords = LoginNoticeRecord[14];
static_assert(sizeof(LoginNoticeRecords) == 0xe0);
extern NFS_COPY_READONLY LoginNoticeRecords loginNoticeRecords __asm__("loginNoticeRecords");

namespace raw {
extern unsigned char loginNoticeRecords[] __asm__("loginNoticeRecords");
}
namespace at {
inline constexpr unsigned loginNoticeRecords = 0x008b5e98u;
}

}  // namespace nfs::copy
