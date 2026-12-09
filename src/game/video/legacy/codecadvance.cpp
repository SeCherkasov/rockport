#include "game/video/decoder/frame_parameters.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/video/streams/video_chunk_channel.h"
#include "game/video/vp6/vp6_frame_decoder.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/video/legacy/class_008c2850.h"
#include "core/original_data/shared/objects.h"
#include "game/video/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::video {
bool Accepts_7faad1(unsigned tag);
void Configure_7fbca3(void* self, unsigned selector, unsigned value);
void NFS_THISCALL AddNode_7fa374(void* self, unsigned first, unsigned second);
void* NFS_THISCALL DecodeInto_7f9fc2(void* self, void* packet);
}  // namespace nfs::video



// The per-frame step of the VP6 codec object of video/codecs.cpp (the class
// whose table at 0x008C2850 holds 0x007FA3B4, 0x007F9D6A, this body,
// 0x007F9D7E, 0x007F9D82, 0x007F9E48). VideoChunkChannel owns fetch/return:
// 0x007F9D86 fetches from the stream at +0x34 and counts at +0x20;
// 0x007F9DA1 hands one back. In codecs.cpp, 0x007F9D53 reads a chunk's
// tag (answering 'MV0K' for no chunk), 0x007FAAD1 accepts 'MV0F' and
// 'MV0K'; 0x007F9FC2 (video/decodeinto.cpp) decodes a chunk into a frame.

namespace nfs::video {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x007FA092, 373 bytes. Slot 2 of the table at 0x008C2850: brings the
// decoder up to frame `target` and answers the decoded frame, or 0 when no
// chunk is left. A chunk is fetched first (0x007F9D86).
//
// With the header flag +0x1C standing (0x007FA0AD..0x007FA14C) the chunk
// is the header: its body (+0x04) gives the width (half word +0x0C, to
// +0x08), the height (+0x0E, to +0x0C), and the rate and scale (+0x18
// word, +0x1C half word) whose quotient goes to +0x18 -- both loaded with
// `fild` and pushed past 2^32 by the float at 0x00891214 when negative,
// divided wide, rounded once by `fstp DWORD`. +0x10 gets width * height,
// +0x14 that product `sar 2`. Then one more frame than the word +0x14 of
// the stream at +0x34 is made (0x007FA374, thiscall, two words: width and
// height re-read each turn; signed count, none when not positive), the
// flag is cleared, the decoder at +0x04 is sized (0x007FBBE7, cdecl: the
// address +0x04, width, height) and reset (0x007FBCA3, cdecl: the decoder
// re-read, 0, 0), the header chunk handed back and the next one fetched.
//
// Otherwise the distance from the chunk counter +0x20 to `target` decides
// (signed). Over 16 (0x007FA15C..0x007FA18E): the skip is counted at
// 0x009BFE1C, the counter it started from kept at 0x009BFE20, and chunks
// are handed back and fetched until one tagged 'MV0K' (0x007F9D53 takes
// the chunk in eax). From 1 to 16 (0x007FA194..0x007FA1DA): with no chunk
// the answer is 0 at once; a chunk the codec accepts (0x007FAAD1, answer
// in al) is fed to the decoder without a frame (0x007FC55D, cdecl, five
// words: decoder, body + 8, length - 8, width, height), handed back, and
// the next one fetched. Nought or less: nothing.
//
// Last (0x007FA1DF): a chunk in hand is decoded into a frame (0x007F9FC2)
// and handed back, and the frame is the answer. Thiscall, one stack word,
// `ret 0x4`.
using Tag7fa092Fn = unsigned NFS_REGPARM3(void* chunk);
using Accepts7fa092Fn = bool(unsigned tag);
using MakeFrame7fa092Fn = void NFS_THISCALL(void* self, unsigned width,
                                            unsigned height);
using Reset7fa092Fn = void(void* decoder, unsigned a, unsigned b);
using Decode7fa092Fn = void* NFS_THISCALL(void* self, void* chunk);

void* NFS_THISCALL Advance_7fa092(void* self, int target) {
    auto* const obj = static_cast<nfs::video::Class_008C2850*>(self);
    void* chunk;
    VideoChunkChannel::FetchVp6(self, &chunk);
    if (obj->field_1c != 0u) {
        void* const header = chunk;
        unsigned char* const body = At<unsigned char*>(header, 0x4);
        const unsigned width = At<unsigned short>(body, 0xc);
        At<unsigned>(self, 0x8) = width;
        const unsigned height = At<unsigned short>(body, 0xe);
        At<unsigned>(self, 0xc) = height;
        const unsigned rate = At<unsigned>(body, 0x18);
        const unsigned short scale = At<unsigned short>(body, 0x1c);
        const int area = static_cast<int>(height * width);
        At<int>(self, 0x10) = area;
        At<int>(self, 0x14) = area >> 2;
        obj->field_18 = Vp6FrameRate(rate, scale);
        const int frames = static_cast<int>(
            At<unsigned>(obj->field_34, 0x14) + 1u);
        for (int i = 0; i < frames; ++i) {
            ::nfs::Named<MakeFrame7fa092Fn>(&::nfs::video::AddNode_7fa374)(
                self, At<unsigned>(self, 0x8), At<unsigned>(self, 0xc));
        }
        const unsigned decoderHeight = At<volatile unsigned>(self, 0xc);
        const unsigned previousHeader = At<volatile unsigned>(self, 0x1c);
        At<volatile unsigned>(self, 0x1c) = previousHeader & 0u;
        const unsigned decoderWidth = At<volatile unsigned>(self, 0x8);
        Vp6FrameDecoder::CreateStorage(
            reinterpret_cast<Vp6FrameStorage**>(static_cast<unsigned char*>(self) + 4),
            static_cast<int>(decoderWidth), static_cast<int>(decoderHeight));
        ::nfs::Named<Reset7fa092Fn>(&::nfs::video::Configure_7fbca3)(At<void*>(self, 0x4), 0u,
                                                  0u);
        VideoChunkChannel::ReturnVp6(self, header);
        VideoChunkChannel::FetchVp6(self, &chunk);
    } else {
        const int ahead = target - At<int>(self, 0x20);
        if (ahead > 16) {
            ++Global<int>(NFS_AT(bss_009BFE1C));
            Global<int>(NFS_AT(bss_009BFE20)) = At<int>(self, 0x20);
            do {
                VideoChunkChannel::ReturnVp6(self, chunk);
                VideoChunkChannel::FetchVp6(self, &chunk);
            } while (::nfs::CodeAt<Tag7fa092Fn>(0x007f9d53u)(chunk) !=
                     0x4d56304bu);
        } else if (ahead > 0) {
            void* const skipped = chunk;
            if (skipped == nullptr) {
                return nullptr;
            }
            if (::nfs::Named<Accepts7fa092Fn>(&::nfs::video::Accepts_7faad1)(
                    ::nfs::CodeAt<Tag7fa092Fn>(0x007f9d53u)(skipped))) {
                ::nfs::video::Vp6FrameDecoder::Feed(
                    At<void*>(self, 0x4),
                    At<unsigned char*>(skipped, 0x4) + 0x8,
                    At<int>(skipped, 0x8) - 0x8, At<unsigned>(self, 0x8),
                    At<unsigned>(self, 0xc));
                VideoChunkChannel::ReturnVp6(self, skipped);
                VideoChunkChannel::FetchVp6(self, &chunk);
            }
        }
    }
    if (chunk == nullptr) {
        return nullptr;
    }
    void* const frame =
        ::nfs::Named<Decode7fa092Fn>(&::nfs::video::DecodeInto_7f9fc2)(self, chunk);
    VideoChunkChannel::ReturnVp6(self, chunk);
    return frame;
}

}  // namespace nfs::video

NFS_BIND_CODE(0x007fa092, nfs::video::Advance_7fa092);
NFS_DIAGNOSTIC_CODE(0x007fa092, nfs::video::Advance_7fa092);
