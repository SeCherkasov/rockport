#pragma once

#include <cstddef>

namespace nfs::ai {

// A road position transported by the walk. Bytes +2..+3 are scratch padding:
// local steps only write the node word; candidate records copy the whole word.
struct Step {
    unsigned short node;
    unsigned short unk_02;
    int side;
    float along;
    int unk_0c;
};
static_assert(sizeof(Step) == 0x10);
static_assert(offsetof(Step, node) == 0x00);
static_assert(offsetof(Step, unk_02) == 0x02);
static_assert(offsetof(Step, side) == 0x04);
static_assert(offsetof(Step, along) == 0x08);
static_assert(offsetof(Step, unk_0c) == 0x0c);

// The observed 0x9c-byte RoadWalker prefix. Its enclosing allocation and
// construction remain outside the navigation methods below.
struct RoadWalker {
    unsigned char requireNodeFlag15;
    unsigned char unk_01[3];
    float bestScore;
    unsigned unk_08;
    unsigned unk_0c;
    unsigned unk_10;
    unsigned unk_14;
    unsigned unk_18;
    int unk_1c;
    unsigned unk_20;
    unsigned unk_24;
    unsigned unk_28;
    int unk_2c;
    unsigned unk_30;
    unsigned unk_34;
    float heading[3];
    float reachTarget[3];
    float spanTarget[3];
    unsigned short knownNodes[2];
    float reachRatio;
    Step reachStep;
    Step candidateStep;
    float candidatePosition[3];
    float candidateScore;
    int walkCount;
    int endCount;

    bool Find(const float* position, const float* direction, float reach,
              float span, unsigned node, int side);
    void Walk(const Step* start, float reach, float span, unsigned mode);
    void EvaluateEnd(const Step* end, unsigned char lifted);
};
static_assert(sizeof(RoadWalker) == 0x9c);
static_assert(offsetof(RoadWalker, requireNodeFlag15) == 0x0);
static_assert(offsetof(RoadWalker, bestScore) == 0x4);
static_assert(offsetof(RoadWalker, unk_08) == 0x8);
static_assert(offsetof(RoadWalker, unk_0c) == 0xc);
static_assert(offsetof(RoadWalker, unk_10) == 0x10);
static_assert(offsetof(RoadWalker, unk_14) == 0x14);
static_assert(offsetof(RoadWalker, unk_18) == 0x18);
static_assert(offsetof(RoadWalker, unk_1c) == 0x1c);
static_assert(offsetof(RoadWalker, unk_20) == 0x20);
static_assert(offsetof(RoadWalker, unk_24) == 0x24);
static_assert(offsetof(RoadWalker, unk_28) == 0x28);
static_assert(offsetof(RoadWalker, unk_2c) == 0x2c);
static_assert(offsetof(RoadWalker, unk_30) == 0x30);
static_assert(offsetof(RoadWalker, unk_34) == 0x34);
static_assert(offsetof(RoadWalker, heading) == 0x38);
static_assert(offsetof(RoadWalker, reachTarget) == 0x44);
static_assert(offsetof(RoadWalker, spanTarget) == 0x50);
static_assert(offsetof(RoadWalker, knownNodes) == 0x5c);
static_assert(offsetof(RoadWalker, reachRatio) == 0x60);
static_assert(offsetof(RoadWalker, reachStep) == 0x64);
static_assert(offsetof(RoadWalker, candidateStep) == 0x74);
static_assert(offsetof(RoadWalker, candidateStep) + offsetof(Step, unk_0c) == 0x80);
static_assert(offsetof(RoadWalker, candidatePosition) == 0x84);
static_assert(offsetof(RoadWalker, candidateScore) == 0x90);
static_assert(offsetof(RoadWalker, walkCount) == 0x94);
static_assert(offsetof(RoadWalker, endCount) == 0x98);

}  // namespace nfs::ai
