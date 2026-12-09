#pragma once

namespace nfs::copy {

namespace raw {
extern unsigned char copSpeechArchivePattern[] __asm__("copSpeechArchivePattern");
}  // namespace raw

namespace at {
inline constexpr unsigned copSpeechArchivePattern = 0x008A89E8u;
}  // namespace at

}  // namespace nfs::copy
