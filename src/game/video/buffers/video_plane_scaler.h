#pragma once

namespace nfs::video {
class VideoPlaneScaler {
public:
    // Nine physical words, cdecl/full EAX. Decoder setup owns the providers.
    static unsigned Scale(void* context, const unsigned char* source,
        unsigned sourceStride, unsigned sourceWidth, unsigned sourceHeight,
        unsigned char* target, unsigned targetStride, unsigned targetWidth,
        unsigned targetHeight);
    static unsigned SelectModes(volatile unsigned* frame, unsigned savedEbx,
        unsigned savedEsi, unsigned savedEdi);
    static unsigned long long PrepareGroups(volatile unsigned* frame);
    static unsigned BeginGroup(volatile unsigned* frame, unsigned source,
        unsigned target, unsigned stride);
    static unsigned AdvanceGroupRow(volatile unsigned* frame, unsigned stride);
    static unsigned long long NextGroup(volatile unsigned* frame,
        unsigned source, unsigned target);
    static unsigned FinishGroup(volatile unsigned* frame);
    static unsigned long long BeginLastGroup(volatile unsigned* frame, unsigned source,
        unsigned target, unsigned stride);
    static unsigned AdvanceLastRow(volatile unsigned* frame);
};
} // namespace nfs::video
