#include "game/video/decoder/vp6_decoder_routines.h"
#include "game/video/vp6/vp6_frame_decoder.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/video/original_data/objects.h"

namespace nfs::video {
unsigned Select_7fbe2f(void* state);
void TimeStamp_7fdd78(unsigned* stamp);
}
namespace nfs::framepass {
void RunFramePass_7fcc70(void*, int, int, int, int, void*, void*, int, int, int);
}
namespace nfs::sweep44 {
void ReportStatistics_7ffe05(void*);
}
namespace nfs::sweep53 {
void Emit_7ffeb9(void*);
}

namespace nfs::video {
namespace {

template<class T>
struct __attribute__((may_alias)) Cell { T value; };

template<class T>
volatile T& Field(void* base, unsigned offset) {
    return reinterpret_cast<volatile Cell<T>*>(
        static_cast<unsigned char*>(base) + offset)->value;
}

template<class T>
volatile T& Global(unsigned address) {
    return reinterpret_cast<volatile Cell<T>*>(address)->value;
}

using Stamp = void(unsigned*);
using SelectFrame = unsigned(void*);
using Allocate = unsigned(unsigned, unsigned);
using Pass = void(void*, int, int, int, int, void*, void*, int, int, int);
using Statistics = void(void*);
using Present = void(void*, void*, Vp6DecodedFrameDescriptor*);
using Tick = void();

// The decoded number is held for the initial decision. Later geometry makes
// a new decision from the state after the callbacks and descriptor stores.
bool UsesOwnPlane(void* state, unsigned number) {
    if (number != 0u) { return false; }
    if (Field<unsigned>(state, 0x1dc) == 0u) { return true; }
    return Field<unsigned>(state, 0x4948) == 0u;
}

unsigned SignedHalf(unsigned bits) {
    return static_cast<unsigned>(static_cast<int>(bits) / 2);
}

} // namespace

void Vp6FrameDecoder::ProcessDisplayPlane(void* state, unsigned* stopped) {
    if (Field<unsigned>(state, 0x25c) == 0u) {
        const unsigned chromaBytes = Field<unsigned>(state, 0x20c);
        const unsigned lumaBytes = Field<unsigned>(state, 0x208);
        unsigned request = lumaBytes + chromaBytes * 2u + 0x20u;
        request += Field<unsigned>(state, 0x1b8);
        const unsigned block = ::nfs::CodeAt<Allocate>(0x007fc5f5u)(request, 0u);
        auto* scaler = Field<Vp6ScalerStorage*>(state, 0x29c);
        // Keep the accepted reservation boundary's capture before publication.
        asm volatile("" : "+r"(scaler) : : "memory");
        Field<unsigned>(state, 0x260) = block;
        Field<unsigned>(state, 0x25c) = (block + 0x1fu) & 0xffffffe0u;
        ReserveScalerBuffers(scaler);
    }

    const unsigned number = Field<unsigned>(state, 0x1a0);
    const int last = Field<int>(state, 0x148);
    void* const target = Field<void*>(state, 0x25c);
    void* const source = Field<void*>(state, 0x254);
    const int flag = Field<int>(state, 0x6a4);
    unsigned mode = number;
    if (number > 200u) { mode -= 200u; }
    else if (number > 100u) { mode -= 100u; }
    const unsigned second = Field<unsigned char>(state, 0x1ac);
    const unsigned version = Field<unsigned char>(state, 0x19c);
    void* const context = Field<void*>(state, 0x29c);
    ::nfs::Named<Pass>(&::nfs::framepass::RunFramePass_7fcc70)(
        context, version, second, static_cast<int>(mode), flag,
        source, target, last, 4, 1);
    ::nfs::Named<Stamp>(&TimeStamp_7fdd78)(stopped);

    if (number > 200u) {
        ::nfs::Named<Statistics>(&::nfs::sweep53::Emit_7ffeb9)(state);
    } else if (number > 100u) {
        ::nfs::Named<Statistics>(&::nfs::sweep44::ReportStatistics_7ffe05)(state);
    }
    void* const sink = Field<void*>(state, 0x4940);
    if (sink != nullptr) {
        void* const plane = Field<void*>(state, 0x25c);
        void* const sinkData = Field<void*>(state, 0x4944);
        void* const sinkContext = Field<void*>(state, 0x29c);
        ::nfs::video::Vp6DecoderRoutines::Current().DeliverFramePlaneWords(
            sinkContext, reinterpret_cast<unsigned>(sink),
            reinterpret_cast<unsigned>(sinkData),
            reinterpret_cast<unsigned>(plane), reinterpret_cast<unsigned>(plane));
    }
}

void Vp6FrameDecoder::PublishFullGeometry(
    void* state, Vp6DecodedFrameDescriptor* out, unsigned width) {
    out->width = width;
    out->height = Field<unsigned>(state, 0x1b4);
    out->stride = Field<unsigned>(state, 0x1b8);
    out->chromaWidth = Field<unsigned>(state, 0x1b0) >> 1;
    out->chromaHeight = Field<unsigned>(state, 0x1b4) >> 1;
    out->chromaStride = Field<unsigned>(state, 0x1bc);

    const unsigned number = Field<unsigned>(state, 0x1a0);
    const bool own = UsesOwnPlane(state, number);
    const unsigned baseField = own ? 0x254u : 0x25cu;
    unsigned luma = (Field<unsigned>(state, 0x1b8) + 1u) * 3u * 16u;
    if (own) {
        luma += Field<unsigned>(state, baseField);
        luma += Field<unsigned>(state, 0x21c);
    } else {
        luma += Field<unsigned>(state, 0x21c);
        luma += Field<unsigned>(state, baseField);
    }
    out->luma = luma;

    unsigned chroma = Field<unsigned>(state, 0x1bc);
    unsigned offset = Field<unsigned>(state, 0x220);
    chroma = offset + (chroma + 1u) * 3u * 8u;
    chroma += Field<unsigned>(state, baseField);
    out->chromaU = chroma;
    chroma = Field<unsigned>(state, 0x1bc);
    offset = Field<unsigned>(state, 0x224);
    chroma = offset + (chroma + 1u) * 3u * 8u;
    chroma += Field<unsigned>(state, baseField);
    out->chromaV = chroma;
    unsigned allocation;
    if (own) {
        allocation = Field<unsigned>(state, baseField);
        allocation += Field<unsigned>(state, 0x21c);
    } else {
        allocation = Field<unsigned>(state, 0x21c);
        allocation += Field<unsigned>(state, baseField);
    }
    out->allocation = allocation;
}

void Vp6FrameDecoder::PublishPaddedGeometry(
    void* state, Vp6DecodedFrameDescriptor* out, unsigned requestedWidth) {
    out->width = requestedWidth + 0x20u;
    const unsigned requestedHeight = Field<unsigned>(state, 0x240);
    const unsigned paddedWidth = out->width;
    out->height = requestedHeight + 0x20u;
    const unsigned halfWidth = SignedHalf(paddedWidth);
    const unsigned halfHeight = SignedHalf(out->height);
    out->chromaHeight = halfHeight;
    out->stride = paddedWidth;
    out->chromaWidth = halfWidth;
    const unsigned chromaBytes = halfHeight * halfWidth;
    out->chromaStride = halfWidth;
    out->luma = Field<unsigned>(state, 0x264);
    const unsigned lumaBytes = out->height * paddedWidth;
    out->chromaU = Field<unsigned>(state, 0x264) + lumaBytes;
    out->chromaV = chromaBytes + lumaBytes + Field<unsigned>(state, 0x264);
    out->allocation = Field<unsigned>(state, 0x264);

    const unsigned number = Field<unsigned>(state, 0x1a0);
    void* const source = Field<void*>(state, number != 0u ? 0x25cu : 0x254u);
    void* const context = Field<void*>(state, 0x29c);
    ::nfs::CodeAt<Present>(0x007ffbf0u)(context, source, out);

    unsigned down = out->height;
    down -= Field<unsigned>(state, 0x240);
    unsigned across = out->width;
    across -= Field<unsigned>(state, 0x23c);
    const unsigned savedHalfWidth = out->chromaWidth;
    down = (down >> 1) * out->stride;
    across >>= 1;
    out->luma += down + across;
    const unsigned width = Field<unsigned>(state, 0x23c);
    const unsigned savedHalfStride = out->chromaStride;
    out->width = width;
    out->height = Field<unsigned>(state, 0x240);
    const unsigned savedHalfHeight = out->chromaHeight;

    // The first store can alias the state. The second correction therefore
    // reads its dimensions and pitch again, as the original does.
    down = Field<unsigned>(state, 0x240) >> 1;
    down = ((savedHalfHeight - down) >> 1) * savedHalfStride;
    across = Field<unsigned>(state, 0x23c) >> 1;
    across = (savedHalfWidth - across) >> 1;
    out->chromaU += down + across;
    down = Field<unsigned>(state, 0x240) >> 1;
    across = Field<unsigned>(state, 0x23c) >> 1;
    down = ((savedHalfHeight - down) >> 1) * out->chromaStride;
    across = (savedHalfWidth - across) >> 1;
    out->chromaV += down + across;
    out->chromaWidth = Field<unsigned>(state, 0x23c) >> 1;
    out->chromaHeight = Field<unsigned>(state, 0x240) >> 1;
}

void Vp6FrameDecoder::RecordDeliveryTime(
    void* state, const volatile unsigned* started, const volatile unsigned* stopped) {
    Global<Tick*>(NFS_AT(bss_009C6810))();
    const unsigned elapsed = (*stopped - *started) / Field<unsigned>(state, 0x1a4);
    const unsigned slot = Field<unsigned>(state, 0x1a0) % 10u;
    volatile unsigned& cell = Field<unsigned>(state, 0x91c + slot * 4u);
    if (cell == 0u) { cell = elapsed; }
    else { cell = (cell * 7u + elapsed) >> 3; }
}

void Vp6FrameDecoder::DeliverFrame(void* state, Vp6DecodedFrameDescriptor* out) {
    unsigned started;
    unsigned stopped;
    ::nfs::Named<Stamp>(&TimeStamp_7fdd78)(&started);
    const unsigned number = ::nfs::Named<SelectFrame>(&Select_7fbe2f)(state);
    Field<unsigned>(state, 0x1a0) = number;
    if (UsesOwnPlane(state, number)) {
        ::nfs::Named<Stamp>(&TimeStamp_7fdd78)(&stopped);
    } else {
        ProcessDisplayPlane(state, &stopped);
    }

    const unsigned width = Field<unsigned>(state, 0x1b0);
    const unsigned requestedWidth = Field<unsigned>(state, 0x23c);
    if (width >= requestedWidth) {
        const unsigned height = Field<unsigned>(state, 0x1b4);
        const unsigned requestedHeight = Field<unsigned>(state, 0x240);
        if (height >= requestedHeight) {
            PublishFullGeometry(state, out, width);
        } else {
            PublishPaddedGeometry(state, out, requestedWidth);
        }
    } else {
        PublishPaddedGeometry(state, out, requestedWidth);
    }
    RecordDeliveryTime(state, &started, &stopped);
}

} // namespace nfs::video

NFS_BIND_CODE(0x007fbf9e, nfs::video::Vp6FrameDecoder::DeliverFrame);
NFS_DIAGNOSTIC_CODE(0x007fbf9e, nfs::video::Vp6FrameDecoder::DeliverFrame);
