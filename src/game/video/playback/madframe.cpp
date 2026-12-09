#include "game/video/decoder/frame_parameters.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/egami/shape_elements.h"
#include "game/runtime/floating_point_environment.h"
#include "game/video/playback/mad_frame_pool.h"
#include "game/video/streams/video_chunk_channel.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/video/legacy/class_008c2930.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::video {
}  // namespace nfs::video



// The frame step of the MAD decoder whose small pieces live in codecs.cpp:
// one chunk in, one decoded frame out, macroblock by macroblock.

namespace nfs::video {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

// A float the game keeps in its own image, read where the original reads it.

}  // namespace

// 0x007FA6D1, 549 bytes. Decodes one MAD chunk into a frame and answers it.
// thiscall, one stack word (the chunk), `ret 0x4`. Only caller 0x007FA8F6.
//
// 0x007FA6D7..0x007FA72B: the planes of the frame held at +0x18 (the
// reference): the shape element 0x007E9320 gives, its offset at +8 (zero
// offset -> no base), then the chroma planes at w*h and 5*w*h/4 past it.
// 0x007FA72B..0x007FA77C: a pending header (+0xC set) takes the rate, the
// size and one spare frame more than the owner at +0x30 asks for (+0x14)
// through 0x007FAA62.
// 0x007FA77C..0x007FA7F6: _controlfp to 53-bit precision (0x007CBB80); by
// the chunk's tag ('MADk' 0x4D41446B, 'MADm' 0x4D41446D, else) the old
// reference is released through slot +0x14 and a frame is taken
// (0x007FA552 or 0x007FA5A3), then the bitstream is opened (0x007FB060).
// 0x007FA7FB..0x007FA8A8: the planes of the new frame, then every 16x16
// macroblock through 0x007FB0F9 (cdecl, seven words).
// 0x007FA8A8..0x007FA8F3: precision restored; a key or 'MADm' frame
// becomes the reference.
using ReleaseFn7fa6d1 = void NFS_THISCALL(void* self, void* frame);
using BeginFn7fa6d1 = void(void* stream, unsigned state, int scale);
using BlockFn7fa6d1 = void(unsigned referenceLuma, unsigned referenceBlue,
                           unsigned referenceRed, unsigned luma, unsigned blue,
                           unsigned red, int width);

namespace {

// The luma plane of a frame: its shape element's data offset at +8 from
// the element, or no plane when that offset is zero. Addresses stay plain
// numbers: the original adds offsets to a zero plane as well.
unsigned PlaneOf7fa6d1(void* frame) {
    unsigned char* const element = static_cast<unsigned char*>(
        ::nfs::egami::FindShapeElement(At<void*>(frame, 0x4), ::nfs::egami::ShapeElementKind::Image));
    const int offset = At<int>(element, 0x8);
    if (offset == 0) {
        return 0;
    }
    return reinterpret_cast<unsigned>(element) + offset;
}

}  // namespace

void* NFS_THISCALL Decode_7fa6d1(void* self, void* chunk) {
    auto* const object = static_cast<::nfs::video::Class_008C2930*>(self);
    unsigned char* const header = At<unsigned char*>(chunk, 0x4);

    // 0x007FA6E9..0x007FA72B: the reference planes, zero without one.
    unsigned oldLuma = 0;
    unsigned oldBlue = 0;
    unsigned oldRed = 0;
    void* const reference = At<void*>(self, 0x18);
    if (reference != nullptr) {
        oldLuma = PlaneOf7fa6d1(reference);
        const int area = object->field_14 * object->field_10;
        oldBlue = oldLuma + area;
        oldRed = oldLuma + area * 5 / 4;
    }

    // 0x007FA72B..0x007FA77C: a new header was announced.
    if (object->field_c != 0) {
        const int rate = At<int>(header, 0xc);
        object->field_8 = rate;
        object->field_4 = MadFrameRate(rate);
        object->field_10 = At<unsigned short>(header, 0x10);
        object->field_14 = At<unsigned short>(header, 0x12);
        int spare = At<int>(At<unsigned char*>(self, 0x30), 0x14) + 1;
        if (spare > 0) {
            do {
                MadFramePool::AddAvailable(
                    self, object->field_10, object->field_14);
            } while (--spare != 0);
        }
        object->field_c = 0;
    }

    // 0x007FA77C..0x007FA795: 53-bit precision for the block work.
    const unsigned saved = ::nfs::runtime::FloatingPointEnvironment::Control(0, 0);
    ::nfs::runtime::FloatingPointEnvironment::Control(0x10000u, 0x30000u);

    // 0x007FA795..0x007FA7F6: take a frame by the chunk's tag.
    void* frame;
    unsigned state;
    if (VideoChunkChannel::ReadMadTag(chunk) == 0x4d41446bu) {
        void* const previous = At<void*>(self, 0x18);
        if (previous != nullptr) {
            Slot<ReleaseFn7fa6d1>(self, 0x14)(self, previous);
        }
        At<void*>(self, 0x18) = nullptr;
        frame = MadFramePool::TakeReference(self);
        state = 0;
    } else {
        if (VideoChunkChannel::ReadMadTag(chunk) == 0x4d41446du) {
            frame = MadFramePool::TakeReference(self);
        } else {
            frame = MadFramePool::TakeBidirectional(self);
        }
        state = 1;
    }
    ::nfs::CodeAt<BeginFn7fa6d1>(0x007fb060u)(
        header + 0x18, state, static_cast<signed char>(header[0x15]));

    // 0x007FA7FB..0x007FA8A8: every 16x16 macroblock of the new frame.
    const unsigned luma = PlaneOf7fa6d1(frame);
    {
        const int area = object->field_10 * object->field_14;
        const unsigned blue = luma + area;
        const unsigned red = luma + area * 5 / 4;
        int row = 0;
        if (object->field_14 > 0) {
            do {
                int column = 0;
                if (object->field_10 > 0) {
                    do {
                        const int width = object->field_10;
                        const int line = width * row;
                        const int at = line + column;
                        const int chroma = line / 4 + column / 2;
                        ::nfs::CodeAt<BlockFn7fa6d1>(0x007fb0f9u)(
                            oldLuma + at, oldBlue + chroma, oldRed + chroma,
                            luma + at, blue + chroma, red + chroma, width);
                        column += 0x10;
                    } while (column < object->field_10);
                }
                row += 0x10;
            } while (row < object->field_14);
        }
    }

    // 0x007FA8A8..0x007FA8EC: precision back; the new reference.
    ::nfs::runtime::FloatingPointEnvironment::Control(saved, 0xfffffu);
    if (VideoChunkChannel::ReadMadTag(chunk) == 0x4d41446du) {
        void* const previous = At<void*>(self, 0x18);
        if (previous != nullptr) {
            Slot<ReleaseFn7fa6d1>(self, 0x14)(self, previous);
        }
        At<void*>(self, 0x18) = frame;
    } else if (VideoChunkChannel::ReadMadTag(chunk) ==
               0x4d41446bu) {
        At<void*>(self, 0x18) = frame;
    }
    return frame;
}

}  // namespace nfs::video

NFS_BIND_CODE(0x007fa6d1, nfs::video::Decode_7fa6d1);
NFS_DIAGNOSTIC_CODE(0x007fa6d1, nfs::video::Decode_7fa6d1);
