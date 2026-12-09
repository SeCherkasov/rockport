#pragma once

namespace nfs::video {

// Native VP6 picture filters. The published CPU-selected callbacks keep
// their cdecl signatures; direct consumers call the named filter operations.
class Vp6FrameFilters final {
public:
    static void FilterLegacyPlane(void* context, unsigned char* source,
        unsigned char* target, unsigned plane);
    static void FilterBlockEdgesLow(void* context, const unsigned char* source,
        unsigned char* target, int stride,
        unsigned count, unsigned first,
        const int* thresholds);
    static void FilterBlockEdgesHigh(void* context, const unsigned char* source,
        unsigned char* target, int stride,
        unsigned count, unsigned first,
        const int* thresholds);
    static void FilterBandLow(void* context, const unsigned char* source,
        unsigned char* target, int stride, unsigned count,
        unsigned first, const int* thresholds);
    static void FilterBandHigh(void* context, const unsigned char* source,
        unsigned char* target, int stride, unsigned count,
        unsigned first, const int* thresholds);
    static void FilterPredictionBand(void* context, const unsigned char* source,
        unsigned char* target, int stride, unsigned count,
        unsigned first, const int* thresholds);
    static void FilterPredictionBandEdges(void* context, const unsigned char* source,
        unsigned char* target, int stride,
        unsigned count, unsigned first,
        const int* thresholds);
    static void SmoothWeightedBlock(void* unused, const unsigned char* source,
        unsigned char* out, int stride,
        int quantiser, const int* strengths);
    static void FilterProgressiveFrame(void* context, const unsigned char* source,
        unsigned char* target);
    static void FilterInterlacedFrame(void* context, const unsigned char* source,
        unsigned char* target);
    static void FilterLoopFrame(void* context, const unsigned char* source,
        unsigned char* target);
    static void PredictMotionBlock(void* decoder, unsigned char* target, int block);
    static void PredictFields(void* decoder, const unsigned char* source,
        unsigned char* target);
};

}  // namespace nfs::video
