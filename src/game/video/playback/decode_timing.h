#pragma once

namespace nfs::video {
// The decoder decides against the unrounded frame position, but the subtitle
// reader consumes the stored binary32 position.
bool UpdateDecodePosition(unsigned ticks, float frameRate, const volatile unsigned& threshold,
                          float& storedPosition);
}
