#include "game/video/decoder/vp6_decoder_routines.h"
#include "game/video/vp6/vp6_frame_filters.h"
// 0x007FCC70 -- the one entry 0x007FBF9E has into the frame stage of the video
// decoder whose housekeeping half is in game/video/vp6/vp6.cpp. Ten words arrive on
// the stack, nine of them are written straight into the decoder context, and
// what happens afterwards is chosen by the fourth of them.
//
// Nothing here decides anything about a picture on its own. Every path is a
// combination of six bodies that belong to this function alone -- 0x007FCA82
// (ours, video/vp6.cpp), 0x00803BFC, 0x00803D03, 0x008057AF, 0x00805BE3 and
// 0x0080647B -- plus 0x007FE49D (ours, video/fillrecord.cpp) and the two
// routines the decoder installs at 0x009C6A88 and 0x009C6A7C during setup.
// The original loads and calls through those two slots in the current
// decoder routine family.
//
// Which combination runs is decided by two words and nothing else: the mode
// at +0x08, which is this function's fourth argument, and the version at
// +0x00, which is its second. The dispatch reads as a `switch` on the mode
// with 0, 1, 4, 5, 6, 7 and 8 named and everything else falling in with 2 and
// 3, and inside four of those arms the version decides again, at a threshold
// of five.
//
// Two things are worth naming because the disassembly hides them.
//
// The original never cleans a call's arguments off the stack at the call: it
// lets them accumulate and takes them off in one `add esp` at the place where
// the arms meet. Every one of those sums balances, which is what says the
// bodies below are cdecl and that the argument counts here are right.
//
// The three-plane copy that four of the arms share is written with `esi` and
// `edi` on two of them and with the context's own +0x10 and +0x14 on the other
// two. They are the same two values -- the fifth and sixth arguments are
// stored into exactly those fields on the way in and nothing writes them again
// -- so the copy is written once here and the difference is not one.

#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::video {
void Scatter_7fca82(void* self);
}  // namespace nfs::video



namespace nfs::sweep44 {
void ExtendBorders_7fe49d(void* context, unsigned char* frame);
}

namespace nfs::framepass {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// The six bodies this function alone reaches, and the border fill it shares
// with the rest of the decoder. All cdecl; the argument counts are the ones
// the original pushes.
using PrepareFn = void(void*);
using PlaneFn = void(void*, void*, void*);
using FrameFilter = void(void*, const unsigned char*, unsigned char*);

// The two chroma planes, copied from one frame to the other at the offsets
// the context carries. The count is the macroblock height times the luma
// pitch, doubled: the original expands both copies as a dword run and a byte
// tail, which is what CopyBlock is.
void CopyChroma(void* context, void* from, void* to) {
    const int span = At<int>(context, 0x94) * At<int>(context, 0x98);
    const unsigned bytes = static_cast<unsigned>(span) * 2u;
    const unsigned first = At<unsigned>(context, 0x7c);
    CopyBlock(static_cast<unsigned char*>(to) + first,
              static_cast<unsigned char*>(from) + first, bytes);
    const unsigned second = At<unsigned>(context, 0x80);
    CopyBlock(static_cast<unsigned char*>(to) + second,
              static_cast<unsigned char*>(from) + second, bytes);
}

// The luma plane of both frames handed to the installed routine.
void CombineLuma(void* context, void* from, void* to) {
    const unsigned luma = At<unsigned>(context, 0x78);
    ::nfs::video::Vp6DecoderRoutines::Current().combineLuma(
        static_cast<unsigned char*>(from) + luma,
        static_cast<unsigned char*>(to) + luma,
        At<int>(context, 0x90) * 8, At<int>(context, 0x94) * 8,
        At<int>(context, 0x98));
}

// The tail three of the arms share: the borders of the target frame, then the
// in-place pass over it.
template <FrameFilter* Pass>
void FinishInPlace(void* context, void* frame) {
    auto* const pixels = static_cast<unsigned char*>(frame);
    sweep44::ExtendBorders_7fe49d(context, pixels);
    Pass(context, pixels, pixels);
}

}  // namespace

void RunFramePass_7fcc70(void* context, int version, int second, int mode,
                         int flag, void* source, void* target, int fifth,
                         int sixth, int seventh) {
    At<int>(context, 0x0c) = flag;
    At<int>(context, 0x18) = fifth;
    At<int>(context, 0x1c) = sixth;
    At<int>(context, 0x20) = seventh;
    At<int>(context, 0x04) = second;
    At<int>(context, 0x00) = version;
    At<int>(context, 0x08) = mode;
    At<void*>(context, 0x10) = source;
    At<void*>(context, 0x14) = target;

    void* const spare = At<void*>(context, 0xbc);

    switch (mode) {
    case 0:
        if (At<int>(context, 0x6c) == 0) { return; }
        if (At<int>(context, 0xc0) == 0) { return; }
        CopyChroma(context, source, target);
        CombineLuma(context, source, target);
        return;

    case 1:
        ::nfs::Named<PrepareFn>(&::nfs::video::Scatter_7fca82)(context);
        return;

    case 4:
        if (version < 5) {
            ::nfs::Named<PrepareFn>(&::nfs::video::Scatter_7fca82)(context);
            ::nfs::CodeAt<PlaneFn>(0x00803bfcu)(context, source, target);
            return;
        }
        if (At<int>(context, 0x6c) == 0) {
            ::nfs::CodeAt<PlaneFn>(0x00803bfcu)(context, source, target);
            return;
        }
        if (At<int>(context, 0xc0) == 0) {
            video::Vp6FrameFilters::PredictFields(context, static_cast<const unsigned char*>(source),
                                                    static_cast<unsigned char*>(target));
            return;
        }
        video::Vp6FrameFilters::PredictFields(context, static_cast<const unsigned char*>(source),
                                                    static_cast<unsigned char*>(spare));
        CopyChroma(context, spare, target);
        CombineLuma(context, spare, target);
        return;

    case 5:
    case 6:
        if (version >= 5 && At<int>(context, 0x6c) != 0) {
            if (At<int>(context, 0xc0) == 0) {
                video::Vp6FrameFilters::PredictFields(context, static_cast<const unsigned char*>(source),
                                                    static_cast<unsigned char*>(target));
                FinishInPlace<&video::Vp6FrameFilters::FilterInterlacedFrame>(context, target);
                return;
            }
            video::Vp6FrameFilters::PredictFields(context, static_cast<const unsigned char*>(source),
                                                    static_cast<unsigned char*>(spare));
            FinishInPlace<&video::Vp6FrameFilters::FilterInterlacedFrame>(context, spare);
            CopyChroma(context, spare, target);
            CombineLuma(context, spare, target);
            return;
        }
        if (version < 5) {
            ::nfs::Named<PrepareFn>(&::nfs::video::Scatter_7fca82)(context);
        }
        ::nfs::CodeAt<PlaneFn>(0x00803bfcu)(context, source, target);
        FinishInPlace<&video::Vp6FrameFilters::FilterProgressiveFrame>(context, target);
        if (At<int>(context, 0xc4) == 0) { return; }
        ::nfs::video::Vp6DecoderRoutines::Current().addLumaNoise(
            static_cast<unsigned char*>(target) + At<unsigned>(context, 0x78),
            At<int>(context, 0x90) * 8,
            static_cast<unsigned>(At<int>(context, 0x94) * 8),
            At<int>(context, 0x98), flag);
        return;

    case 7:
        if (version < 5) {
            ::nfs::Named<PrepareFn>(&::nfs::video::Scatter_7fca82)(context);
            ::nfs::CodeAt<PlaneFn>(0x00803bfcu)(context, source, target);
            FinishInPlace<&video::Vp6FrameFilters::FilterProgressiveFrame>(context, target);
            return;
        }
        if (At<int>(context, 0x6c) == 0) {
            ::nfs::CodeAt<PlaneFn>(0x00803bfcu)(context, source, target);
            FinishInPlace<&video::Vp6FrameFilters::FilterProgressiveFrame>(context, target);
            return;
        }
        if (At<int>(context, 0xc0) == 0) {
            video::Vp6FrameFilters::PredictFields(context, static_cast<const unsigned char*>(source),
                                                    static_cast<unsigned char*>(target));
            return;
        }
        video::Vp6FrameFilters::PredictFields(context, static_cast<const unsigned char*>(source),
                                                    static_cast<unsigned char*>(spare));
        CopyChroma(context, spare, target);
        CombineLuma(context, spare, target);
        return;

    case 8:
        ::nfs::Named<PrepareFn>(&::nfs::video::Scatter_7fca82)(context);
        if (version < 2) {
            ::nfs::CodeAt<PlaneFn>(0x00803bfcu)(context, source, target);
            return;
        }
        if (At<int>(context, 0x6c) == 0 || At<int>(context, 0xc0) == 0) {
            video::Vp6FrameFilters::FilterLoopFrame(context, static_cast<const unsigned char*>(source),
                                                    static_cast<unsigned char*>(target));
            return;
        }
        video::Vp6FrameFilters::FilterLoopFrame(context, static_cast<const unsigned char*>(source),
                                                    static_cast<unsigned char*>(spare));
        CopyChroma(context, spare, target);
        CombineLuma(context, spare, target);
        return;

    default:
        ::nfs::CodeAt<PlaneFn>(0x00803bfcu)(context, source, target);
        FinishInPlace<&video::Vp6FrameFilters::FilterProgressiveFrame>(context, target);
        return;
    }
}

}  // namespace nfs::framepass

NFS_BIND_CODE(0x007fcc70, nfs::framepass::RunFramePass_7fcc70);
NFS_DIAGNOSTIC_CODE(0x007fcc70, nfs::framepass::RunFramePass_7fcc70);
