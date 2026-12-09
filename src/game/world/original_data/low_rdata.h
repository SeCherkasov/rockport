#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {

extern NFS_COPY_READONLY NfsCodePtr roadNavWithCookiesTable[1] __asm__("roadNavWithCookiesTable");

namespace raw {
extern unsigned char roadNavWithCookiesTable[] __asm__("roadNavWithCookiesTable");
}  // namespace raw

namespace at {
inline constexpr unsigned roadNavWithCookiesTable = 0x00890BF4u;
}  // namespace at

}  // namespace nfs::copy
