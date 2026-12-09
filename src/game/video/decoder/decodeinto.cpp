#include "game/egami/shape_elements.h"
#include "game/video/vp6/vp6_frame_decoder.h"
#include "game/runtime/floating_point_environment.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::egami {
void NFS_THISCALL StorePair_7e99f0(void* self, void* target, unsigned length);
}  // namespace nfs::egami



// DecodeInto, EA library unit 14.

namespace nfs::video {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x007F9FC2, 186 bytes. Decodes one packet into a fresh frame and answers
// the frame. Under the coprocessor control word 0x10000/0x30000 (0x007CBB80,
// the old word restored with mask 0xFFFFF at the end) takes a frame
// (0x007F9E82, thiscall), feeds the packet body -- +0x04 plus 8, length
// +0x08 minus 8 -- to the decoder at +0x04 with the size at +0x08/+0x0C
// (0x007FC55D, cdecl, five words), decodes into the 0x28-byte plane
// record at [ebp-0x2C] (0x007FBF9E, which writes +0x00..+0x24), leaves
// MMX (`emms` at 0x007FA025) and copies (w + 0x60) * (h + 0x60) * 3 / 2
// bytes from the record's +0x24 into the frame's image (0x007E9320 then
// 0x007E99F0, `ret 0x8`: the two pushes at 0x007FA03E belong to the
// second call), then stamps the image's width and height (0x007F9BF3,
// 0x007F9C08). Thiscall, one stack word, `ret 0x4`.
using TakeFn7f9fc2 = void* NFS_THISCALL(void* self);
using StoreFn7f9fc2 = void NFS_THISCALL(void* self, void* source,
                                        unsigned length);
using SetFn7f9fc2 = void NFS_THISCALL(void* self, unsigned value);

void* NFS_THISCALL DecodeInto_7f9fc2(void* self, void* packet) {
    Vp6DecodedFrameDescriptor plane;
    const unsigned saved =
        ::nfs::runtime::FloatingPointEnvironment::Control(0, 0);
    ::nfs::runtime::FloatingPointEnvironment::Control(0x10000u, 0x30000u);
    void* const frame = ::nfs::CodeAt<TakeFn7f9fc2>(0x007f9e82u)(self);
    void* const image = At<void*>(frame, 0x4);
    ::nfs::video::Vp6FrameDecoder::Feed(
        At<void*>(self, 0x4), At<unsigned char*>(packet, 0x4) + 8,
        At<int>(packet, 0x8) - 8, At<unsigned>(self, 0x8),
        At<unsigned>(self, 0xc));
    Vp6FrameDecoder::DeliverFrame(At<void*>(self, 0x4), &plane);
    __asm__ __volatile__("emms" ::: "memory");
    const int length = (At<int>(self, 0xc) + 0x60) *
                       (At<int>(self, 0x8) + 0x60) * 3 / 2;
    void* const target =
        ::nfs::egami::FindShapeElement(image, ::nfs::egami::ShapeElementKind::Image);
    ::nfs::Named<StoreFn7f9fc2>(&::nfs::egami::StorePair_7e99f0)(
        target, reinterpret_cast<void*>(plane.allocation), static_cast<unsigned>(length));
    ::nfs::CodeAt<SetFn7f9fc2>(0x007f9bf3u)(image, At<unsigned>(self, 0x8));
    ::nfs::CodeAt<SetFn7f9fc2>(0x007f9c08u)(image, At<unsigned>(self, 0xc));
    ::nfs::runtime::FloatingPointEnvironment::Control(saved, 0xfffffu);
    return frame;
}

}  // namespace nfs::video

NFS_BIND_CODE(0x007f9fc2, nfs::video::DecodeInto_7f9fc2);
NFS_DIAGNOSTIC_CODE(0x007f9fc2, nfs::video::DecodeInto_7f9fc2);
