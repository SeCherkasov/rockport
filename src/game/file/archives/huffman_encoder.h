#pragma once
#include <cstddef>

namespace nfs::file {
// The byte map, frequency planes and canonical codes share one native block.
// Child planes are indexed by symbol/internal node; unused entries stay untouched.
struct __attribute__((may_alias)) HuffmanEncoderState {
    unsigned char symbolMap[256];
    unsigned counts[256];
    unsigned differences[256];
    unsigned runs[256];
    unsigned widthCounts[17];
    unsigned classBits[252];
    unsigned classBase[252];
    unsigned leftChildren[520];
    unsigned rightChildren[520];
    unsigned widths[256];
    unsigned codes[256];
    unsigned masks[17];
    unsigned bufferedBits;
    unsigned bitWindow;
    const unsigned char* sourceBegin;
    const unsigned char* sourceEnd;
    unsigned sourceLength;
    unsigned byteSum;
    unsigned widestCode;
    unsigned symbolCount;
    unsigned appliedWidthLimit;
    unsigned escapeStart;
    unsigned deltaStart;
    unsigned escapeLength;
    unsigned deltaLength;
    int deltaLow;
    int deltaHigh;
    unsigned emittedBytes;
    unsigned remainingBytes;
    unsigned symbolsByWidth[256];
};
#define NFS_HUFFMAN_OFFSET(field, value) static_assert(offsetof(HuffmanEncoderState, field) == value)
NFS_HUFFMAN_OFFSET(counts, 0x100);
NFS_HUFFMAN_OFFSET(differences, 0x500);
NFS_HUFFMAN_OFFSET(runs, 0x900);
NFS_HUFFMAN_OFFSET(widthCounts, 0xd00);
NFS_HUFFMAN_OFFSET(classBits, 0xd44);
NFS_HUFFMAN_OFFSET(classBase, 0x1134);
NFS_HUFFMAN_OFFSET(leftChildren, 0x1524);
NFS_HUFFMAN_OFFSET(rightChildren, 0x1d44);
NFS_HUFFMAN_OFFSET(widths, 0x2564);
NFS_HUFFMAN_OFFSET(codes, 0x2964);
NFS_HUFFMAN_OFFSET(masks, 0x2d64);
NFS_HUFFMAN_OFFSET(bufferedBits, 0x2da8);
NFS_HUFFMAN_OFFSET(bitWindow, 0x2dac);
NFS_HUFFMAN_OFFSET(sourceBegin, 0x2db0);
NFS_HUFFMAN_OFFSET(sourceEnd, 0x2db4);
NFS_HUFFMAN_OFFSET(sourceLength, 0x2db8);
NFS_HUFFMAN_OFFSET(byteSum, 0x2dbc);
NFS_HUFFMAN_OFFSET(widestCode, 0x2dc0);
NFS_HUFFMAN_OFFSET(symbolCount, 0x2dc4);
NFS_HUFFMAN_OFFSET(appliedWidthLimit, 0x2dc8);
NFS_HUFFMAN_OFFSET(escapeStart, 0x2dcc);
NFS_HUFFMAN_OFFSET(deltaStart, 0x2dd0);
NFS_HUFFMAN_OFFSET(escapeLength, 0x2dd4);
NFS_HUFFMAN_OFFSET(deltaLength, 0x2dd8);
NFS_HUFFMAN_OFFSET(deltaLow, 0x2ddc);
NFS_HUFFMAN_OFFSET(deltaHigh, 0x2de0);
NFS_HUFFMAN_OFFSET(emittedBytes, 0x2de4);
NFS_HUFFMAN_OFFSET(remainingBytes, 0x2de8);
NFS_HUFFMAN_OFFSET(symbolsByWidth, 0x2dec);
#undef NFS_HUFFMAN_OFFSET
static_assert(sizeof(HuffmanEncoderState) == 0x31ec);

struct __attribute__((may_alias)) HuffmanOutput {
    unsigned address;
    unsigned bytes;
};
static_assert(sizeof(HuffmanOutput) == 8 && offsetof(HuffmanOutput, bytes) == 4);

class HuffmanEncoder {
public:
    static void InitializeClasses(void* context);
    static void Analyze(void* context, unsigned options, unsigned widthLimit);
    // Options/limit are read at their native phases, including after tree calls.
    static void AnalyzeIncoming(void* context, const volatile unsigned* incoming);
    static void WriteBits(void* context, void* output, unsigned value, unsigned width);
    // The native fourth word doubles as the byte-loop comparison scratch.
    static void WriteBitsIncoming(void* context, void* output, unsigned value,
        volatile unsigned* widthCell);
    static void EncodeBody(void* context, void* output);
};
}
