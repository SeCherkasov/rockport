#pragma once

#include <cstddef>

namespace nfs::video {
struct Vp6FrameStorage;
struct Vp6QuantizerState;
struct Vp6ScalerStorage;

// Borrowed three-plane description published by the decoder. Addresses and
// extents retain the 32-bit image protocol; no plane is owned by this record.
struct __attribute__((may_alias)) Vp6DecodedFrameDescriptor {
    volatile unsigned width;
    volatile unsigned height;
    volatile unsigned stride;
    volatile unsigned chromaWidth;
    volatile unsigned chromaHeight;
    volatile unsigned chromaStride;
    volatile unsigned luma;
    volatile unsigned chromaU;
    volatile unsigned chromaV;
    volatile unsigned allocation;
};
static_assert(sizeof(Vp6DecodedFrameDescriptor) == 0x28);
static_assert(offsetof(Vp6DecodedFrameDescriptor, chromaStride) == 0x14);
static_assert(offsetof(Vp6DecodedFrameDescriptor, allocation) == 0x24);
// Owns the ordered transaction over the decoder's borrowed state: readers,
// decoded-buffer publication, tick callback, statistics, frame diagnostics and
// the decoder's frame geometry and buffer allocation transaction.
class Vp6FrameDecoder final {
public:
    // Cdecl, two words. The caller consumes the geometry, not a register reply.
    static void DeliverFrame(void* decoder, Vp6DecodedFrameDescriptor* output)
        __attribute__((noipa, force_align_arg_pointer));

    static void DecodeFrameBlocks(void* decoder);

    static int Feed(void* decoder, const unsigned char* data, unsigned mark,
                    unsigned width, unsigned height);

    static int AllocateFramePlanes(Vp6FrameStorage*, unsigned baseBytes)
        __attribute__((naked, noipa));
    static int ConfigureFrameStorage(Vp6FrameStorage*)
        __attribute__((naked, noipa));
    static int CreateStorage(Vp6FrameStorage** holder, int width, int height)
        __attribute__((naked, noipa));

    // Cdecl holder operations; DestroyStorage preserves the physical free reply.
    static unsigned DestroyStorage(Vp6FrameStorage** holder)
        __attribute__((naked, noipa));
    static int TeardownStorage(Vp6FrameStorage** holder)
        __attribute__((naked, noipa));

    static unsigned ReleaseFramePlanes(Vp6FrameStorage*)
        __attribute__((naked, noipa));

    static int ReserveFrameScratch(Vp6FrameStorage*)
        __attribute__((naked, noipa));
    static unsigned ReleaseFrameScratch(Vp6FrameStorage*)
        __attribute__((naked, noipa));

    static int ReserveScalerBuffers(Vp6ScalerStorage*)
        __attribute__((naked, noipa));
    static unsigned ReleaseScalerBuffers(Vp6ScalerStorage*)
        __attribute__((naked, noipa));

    static Vp6ScalerStorage* CreateScaler(const unsigned* geometry)
        __attribute__((naked, noipa));
    static unsigned DestroyScaler(Vp6ScalerStorage** holder)
        __attribute__((naked, noipa));

    static Vp6QuantizerState* CreateQuantizer()
        __attribute__((naked, noipa));
    static unsigned DestroyQuantizer(Vp6QuantizerState** holder)
        __attribute__((naked, noipa));

    // Native raw entries: state in EAX / ESI, no stack arguments.
    static int PrepareQuantizerBuffers() __attribute__((naked, noipa));
    static unsigned ReleaseQuantizerBuffers() __attribute__((naked, noipa));

    static unsigned BuildQuantizerIndex(Vp6QuantizerState*)
        __attribute__((naked, noipa));
    static unsigned FillQuantizerScales(Vp6QuantizerState*, unsigned unused)
        __attribute__((naked, noipa));

    // Native entry: decoder in ESI, data and mark on the stack.
    static int Decode(unsigned data, unsigned mark);

private:
    static void ProcessDisplayPlane(void*, unsigned* stopped);
    static void PublishFullGeometry(void*, Vp6DecodedFrameDescriptor*, unsigned width);
    static void PublishPaddedGeometry(void*, Vp6DecodedFrameDescriptor*, unsigned requestedWidth);
    static void RecordDeliveryTime(void*, const volatile unsigned* started,
                                   const volatile unsigned* stopped);
    static unsigned ScalerFrameBytes(Vp6ScalerStorage*)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned long long ReserveRemainingScalerBuffers(Vp6ScalerStorage*, void*)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned CaptureScalerReleaseStage(Vp6ScalerStorage*, unsigned)
        __attribute__((noipa, force_align_arg_pointer));
    static void FinishScalerRelease(Vp6ScalerStorage*)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned CaptureNextFramePlane(Vp6FrameStorage*, unsigned)
        __attribute__((noipa, force_align_arg_pointer));
    static void ClearReleasedFramePlanes(Vp6FrameStorage*)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned CaptureScratchReleaseStage(Vp6FrameStorage*, unsigned)
        __attribute__((noipa, force_align_arg_pointer));
    static void FinishScratchRelease(Vp6FrameStorage*)
        __attribute__((noipa, force_align_arg_pointer));
    static int ReserveRemainingScratch(Vp6FrameStorage*, void* firstAllocation)
        __attribute__((noipa, force_align_arg_pointer));
    static void ClearScalerStorage(Vp6ScalerStorage*)
        __attribute__((noipa, force_align_arg_pointer));
    static int PrepareQuantizerBuffersBody(Vp6QuantizerState*)
        __attribute__((noipa, force_align_arg_pointer));
    static int InitializeQuantizer(Vp6QuantizerState*)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned BuildQuantizerIndexBody(Vp6QuantizerState*)
        __attribute__((noipa, force_align_arg_pointer));
    static void FillQuantizerScalesBody(Vp6QuantizerState*, volatile unsigned* result)
        __attribute__((noipa, force_align_arg_pointer));
    static void DestroyStorageParts(volatile unsigned* holder, Vp6FrameStorage* initial)
        __attribute__((noipa, force_align_arg_pointer));
    static void TeardownStorageParts(volatile unsigned* holder, Vp6FrameStorage* initial)
        __attribute__((noipa, force_align_arg_pointer));
    static int AllocateFramePlanesIncoming(Vp6FrameStorage*, volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static int ConfigureFrameStorageIncoming(Vp6FrameStorage*, unsigned pending,
                                             volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static int CreateStorageIncoming(volatile unsigned*, Vp6FrameStorage*)
        __attribute__((noipa, force_align_arg_pointer));
    static void DeriveFrameGeometry(Vp6FrameStorage*, volatile unsigned*);
    static void BuildNeighborOffsets(Vp6FrameStorage*);
    static void AllocateDisplayPlane(Vp6FrameStorage*);
    static int DecodeIncoming(void* decoder, volatile unsigned* frame,
                              unsigned savedEbx, unsigned savedEdi);
};
} // namespace nfs::video
