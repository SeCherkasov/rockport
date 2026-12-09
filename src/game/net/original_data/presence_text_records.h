#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {

extern NFS_COPY_READONLY char unknownChatSenderText[16] __asm__("unknownChatSenderText");
extern NFS_COPY_READONLY char presenceVersionKey[4] __asm__("presenceVersionKey");
extern NFS_COPY_READONLY char presenceWKey[4] __asm__("presenceWKey");
extern NFS_COPY_READONLY char presencePKey[4] __asm__("presencePKey");
extern NFS_COPY_READONLY char presenceSKey[4] __asm__("presenceSKey");

namespace raw {
extern unsigned char unknownChatSenderText[] __asm__("unknownChatSenderText");
extern unsigned char presenceVersionKey[] __asm__("presenceVersionKey");
extern unsigned char presenceWKey[] __asm__("presenceWKey");
extern unsigned char presencePKey[] __asm__("presencePKey");
extern unsigned char presenceSKey[] __asm__("presenceSKey");
}  // namespace raw

namespace at {
inline constexpr unsigned unknownChatSenderText = 0x008b68ccu;
inline constexpr unsigned presenceVersionKey = 0x008b68e0u;
inline constexpr unsigned presenceWKey = 0x008b68e4u;
inline constexpr unsigned presencePKey = 0x008b68e8u;
inline constexpr unsigned presenceSKey = 0x008b68ecu;
}  // namespace at

}  // namespace nfs::copy
