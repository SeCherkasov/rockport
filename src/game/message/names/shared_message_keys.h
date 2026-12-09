#pragma once

namespace nfs::copy::raw {
extern unsigned char setTrafficSpeedMessageKey[] __asm__("setTrafficSpeedMessageKey");
extern unsigned char eventMessageKey[] __asm__("eventMessageKey");
}  // namespace nfs::copy::raw

namespace nfs::copy::at {
inline constexpr unsigned setTrafficSpeedMessageKey = 0x00890bfcu;
inline constexpr unsigned eventMessageKey = 0x00890fccu;
}  // namespace nfs::copy::at

namespace nfs::message {

using SetTrafficSpeedMessageKey = char[20];
using EventMessageKey = char[8];

}  // namespace nfs::message
