#pragma once

namespace nfs::video {
// 0x7fb5b7 receives coefficients grouped by column and a destination stride in words.
void InverseTransformBlock(const unsigned (&columns)[8][8], unsigned* destination, unsigned stride);
}
