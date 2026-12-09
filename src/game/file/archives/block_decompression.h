#pragma once

namespace nfs::file {

class CompDecoder {
public:
    static unsigned Decode(const void* block, void* destination);
    static unsigned DecodeBounded(const void* block, unsigned sourceBytes,
                                  void* destination, unsigned destinationBytes);
};

class HuffmanDecoder {
public:
    static int Decode(const unsigned char* source, unsigned char* destination);
    // Failure is -1; an incomplete output prefix must not be published.
    static int DecodeBounded(const unsigned char* source, unsigned sourceBytes,
                             unsigned char* destination, unsigned destinationBytes);
    // External build-host resources have no game global skip-bit owner.
    static int DecodeBoundedWithSkip(const unsigned char* source, unsigned sourceBytes,
                                    unsigned char* destination, unsigned destinationBytes,
                                    unsigned skip);
};

class JdlzDecoder {
public:
    static int Decode(const void* source, void* destination);
};

class BlockDecompressor {
public:
    static int Decode(const void* source, void* destination);
    static unsigned DecodeRaw(const void* block, void* destination);
    static int DecodeHuffman(const void* block, void* destination);
    // Deliberately copies one byte even when count <= 0, as entry64da00 does.
    static unsigned char* CopyForward(unsigned char* destination,
                                      const unsigned char* source, int count);
};

}  // namespace nfs::file
