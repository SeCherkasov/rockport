#pragma once

namespace nfs::copy {

struct OnlineSessionTransferTime {
    unsigned stamp;
    unsigned char unk_04[32];
};
static_assert(sizeof(OnlineSessionTransferTime) == 36);

extern OnlineSessionTransferTime onlineSessionTransferTime __asm__("onlineSessionTransferTime");

namespace raw {
extern unsigned char onlineSessionTransferTime[] __asm__("onlineSessionTransferTime");
}

namespace at {
inline constexpr unsigned onlineSessionTransferTime = 0x009b4584u;
}

}  // namespace nfs::copy
