#pragma once

namespace nfs::video {

struct MadEntropyReader {
    virtual unsigned PeekBits() const = 0;
    virtual void Consume(unsigned count) = 0;
    virtual int Symbol() = 0;
    // A flat block publishes its fill word in the DC slot.
    virtual bool Decode(unsigned (&columns)[8][8]) = 0;
};

struct MadPicturePlanes {
    unsigned char* luma;
    unsigned char* blue;
    unsigned char* red;
};

void ReconstructMacroblock(MadEntropyReader& stream, bool predicted,
                           const unsigned char* luma, const unsigned char* blue,
                           const unsigned char* red, MadPicturePlanes output,
                           int stride, const unsigned char (&saturation)[512]);
}
