#pragma once

#include "game/video/vp6/vp6_frame_filters.h"
#include <cstddef>

namespace nfs::video {

// The decoder publishes one complete processor-specific family at a time.
struct Vp6DecoderRoutines final {
    using LumaNoise = void(unsigned char*, int, unsigned, int, int);
    using ResponseTable = int*(void*, int);
    using LumaCombine = void(void*, void*, int, int, int);
    using FillRows = void(unsigned char*, int, unsigned);
    using Edge8 = void(int, unsigned char*, int);
    using DoubleRow = void(const unsigned char*, unsigned, unsigned char*, int);
    using LoopEdge = void(void*, unsigned char*, int, int);
    using BandFilter = decltype(Vp6FrameFilters::FilterBandLow);
    using PredictionEdge = void(unsigned, unsigned char*, int);
    using VerticalTableEdge = void(unsigned, unsigned char*, int, const int*);
    using HorizontalTableEdge = void(void*, unsigned char*, int, const int*);
    using BlockFilter = decltype(Vp6FrameFilters::SmoothWeightedBlock);

    // The two 3:5 and 4:5 row callbacks have different scalar and SIMD
    // declarations. The scaler carries their existing cdecl call packets.
    unsigned scaleRow4To5;
    LumaNoise* addLumaNoise;
    // Both implementations return a pointer in EAX; the existing callers
    // forward that word unchanged to the decoder state and loop filters.
    unsigned filterLimitAddress;
    ResponseTable* responseTable;
    LumaCombine* combineLuma;
    FillRows* fillMiddleRow1To2;
    Edge8* filterHorizontalEdge8;
    FillRows* fillLastRow4To5;
    FillRows* fillInnerRows4To5;
    DoubleRow* scaleRow1To2;
    LoopEdge* filterVerticalLoopEdge;
    BandFilter* filterBandLow;
    PredictionEdge* filterHorizontalPrediction;
    FillRows* fillLastRow3To5;
    BandFilter* filterBandHigh;
    PredictionEdge* filterVerticalPrediction;
    VerticalTableEdge* filterVerticalTableEdge;
    BlockFilter* copyFilteredBlock;
    // Scalar returns its advanced source cursor; SIMD has no result. The
    // naked scaler calls through this word and replaces EAX afterwards.
    unsigned copyLastRow1To2;
    FillRows* fillInnerRows3To5;
    // Scalar takes integer thresholds and buffer pointers; SIMD takes
    // byte thresholds and integer offsets in the same five stack words.
    unsigned deliverFramePlaneAddress;
    unsigned scaleRow3To5;
    BandFilter* filterPredictionBand;
    Edge8* filterVerticalEdge8;
    HorizontalTableEdge* filterHorizontalTableEdge;
    BlockFilter* smoothWeightedBlock;
    LoopEdge* filterHorizontalLoopEdge;

    int BuildLoopFilterLimitWord(void* context, int step) const {
        using LegacyCall = int(void*, int);
        return reinterpret_cast<LegacyCall*>(filterLimitAddress)(context, step);
    }

    void DeliverFramePlaneWords(void* context, unsigned low, unsigned high,
                                unsigned target, unsigned source) const {
        using LegacyCall = void(void*, unsigned, unsigned, unsigned, unsigned);
        reinterpret_cast<LegacyCall*>(deliverFramePlaneAddress)(
            context, low, high, target, source);
    }

    static Vp6DecoderRoutines& Current();
};

static_assert(alignof(Vp6DecoderRoutines) == 4);
static_assert(sizeof(Vp6DecoderRoutines) == 0x6c);
static_assert(offsetof(Vp6DecoderRoutines, scaleRow4To5) == 0x0);
static_assert(offsetof(Vp6DecoderRoutines, addLumaNoise) == 0x4);
static_assert(offsetof(Vp6DecoderRoutines, filterLimitAddress) == 0x8);
static_assert(offsetof(Vp6DecoderRoutines, responseTable) == 0xc);
static_assert(offsetof(Vp6DecoderRoutines, combineLuma) == 0x10);
static_assert(offsetof(Vp6DecoderRoutines, fillMiddleRow1To2) == 0x14);
static_assert(offsetof(Vp6DecoderRoutines, filterHorizontalEdge8) == 0x18);
static_assert(offsetof(Vp6DecoderRoutines, fillLastRow4To5) == 0x1c);
static_assert(offsetof(Vp6DecoderRoutines, fillInnerRows4To5) == 0x20);
static_assert(offsetof(Vp6DecoderRoutines, scaleRow1To2) == 0x24);
static_assert(offsetof(Vp6DecoderRoutines, filterVerticalLoopEdge) == 0x28);
static_assert(offsetof(Vp6DecoderRoutines, filterBandLow) == 0x2c);
static_assert(offsetof(Vp6DecoderRoutines, filterHorizontalPrediction) == 0x30);
static_assert(offsetof(Vp6DecoderRoutines, fillLastRow3To5) == 0x34);
static_assert(offsetof(Vp6DecoderRoutines, filterBandHigh) == 0x38);
static_assert(offsetof(Vp6DecoderRoutines, filterVerticalPrediction) == 0x3c);
static_assert(offsetof(Vp6DecoderRoutines, filterVerticalTableEdge) == 0x40);
static_assert(offsetof(Vp6DecoderRoutines, copyFilteredBlock) == 0x44);
static_assert(offsetof(Vp6DecoderRoutines, copyLastRow1To2) == 0x48);
static_assert(offsetof(Vp6DecoderRoutines, fillInnerRows3To5) == 0x4c);
static_assert(offsetof(Vp6DecoderRoutines, deliverFramePlaneAddress) == 0x50);
static_assert(offsetof(Vp6DecoderRoutines, scaleRow3To5) == 0x54);
static_assert(offsetof(Vp6DecoderRoutines, filterPredictionBand) == 0x58);
static_assert(offsetof(Vp6DecoderRoutines, filterVerticalEdge8) == 0x5c);
static_assert(offsetof(Vp6DecoderRoutines, filterHorizontalTableEdge) == 0x60);
static_assert(offsetof(Vp6DecoderRoutines, smoothWeightedBlock) == 0x64);
static_assert(offsetof(Vp6DecoderRoutines, filterHorizontalLoopEdge) == 0x68);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern Vp6DecoderRoutines g_vp6DecoderRoutines;
#endif

inline Vp6DecoderRoutines& Vp6DecoderRoutines::Current() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return g_vp6DecoderRoutines;
#else
    return *reinterpret_cast<Vp6DecoderRoutines*>(0x009c6a78u);
#endif
}

}  // namespace nfs::video
