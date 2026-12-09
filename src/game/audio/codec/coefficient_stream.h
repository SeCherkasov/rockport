#pragma once

#include "core/original.h"

namespace nfs::audio {

// The low-bit-first window and coefficient/header operations shared by the
// codec's frame decoder. Storage remains part of CodecDecoder.
class CodecCoefficientStream {
public:
    static unsigned Read(void* reader, unsigned count);
    static void* Drop(void* reader, unsigned count);
    static void Decode(void* reader, int mode, float* output, int stride);
    static void NFS_STDCALL Prime(const unsigned char* data, void* reader,
                                  int detailed);

    // Native Read receives count in ECX, reader in EDX and preserves EDX.
    static unsigned NFS_FASTCALL ReadEntry(unsigned count, void* reader);

private:
    static void DecodeIncoming(volatile unsigned* incoming);
    static void PrimeIncoming(volatile unsigned* incoming);
};

} // namespace nfs::audio
