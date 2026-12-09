#pragma once

namespace nfs::audio {
// Audio package integers use signed 8/16/24-bit fields and raw 32-bit words.
// Zero width returns zero; wider fields retain the last four bytes.
int ReadSignedBigEndian(const unsigned char* bytes, unsigned width);
} // namespace nfs::audio
