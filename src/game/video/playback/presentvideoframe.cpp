#include "game/egami/shape_elements.h"
#include "game/video/playback/movie_player.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::video {
int BlendPlanesToSurface_7f95c3(const unsigned char*,const unsigned char*,const unsigned char*,int,int,int,unsigned char*,int,unsigned);
void NFS_THISCALL PresentVideoFrame_5176d0(void* self,void* frame,void* surface,unsigned mode) {
    static_cast<MoviePlayer*>(self)->PresentFrame(frame,surface,mode);
}
}  // namespace nfs::video



// PresentVideoFrame, zFe.obj.

namespace nfs::video {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}


// Keep each original chunk lookup in place.
inline void* BoundOf(void* node) {
    return ::nfs::egami::FindShapeElement(node, ::nfs::egami::ShapeElementKind::Image);
}

}  // namespace


// 0x005176D0 -- thiscall, `ret 0xc`: three stack arguments, a source frame, a
// destination surface and a mode. Called only from 0x006CAEC0, which throws our
// eax away on the next instruction, so this is void even though 0x007F95C3
// answers a status.
//
// Hands a planar YUV frame to the converter at 0x007F95C3. All the work here is
// working out where the three planes begin, and the answer depends on one flag:
// +0x0C of the object. Zero means the frame carries a 48 pixel border on every
// side, non-zero means it does not.
//
// Both a frame and a surface locate their payload the same way: the dword at
// +0x08 is an offset from the object itself, and a zero there means no payload
// rather than the object's own address. The dimensions come from a chunk of
// kind 2 hanging off the frame -- +0x18 its width, +0x1C its height.
//
// With the border the planes are laid out on padded dimensions:
//
//   luma stride    = width + 0x60
//   luma plane     = (height + 0x60) * (width + 0x60)
//   chroma plane   = ((height + 0x60) / 2) * ((width + 0x60) / 2)
//
// and each plane pointer is then walked in to the first real pixel: 48 rows and
// 48 columns for luma, half that for chroma. The original writes those two as
// `(width + 0x61) * 48` and `(width / 2 + 0x31) * 24`, which are 48 * stride +
// 48 and 24 * chroma stride + 24 -- the same skip, folded.
//
// Without the border every one of those becomes the unpadded form and the two
// skips are not applied at all.
//
// `cdq; sub eax,edx; sar eax,1` is a signed divide by two, not a shift: the
// `cdq` biases a negative value by one before the shift, which is what C's `/`
// does and what a bare `sar` would not. The dimensions should never be
// negative, but the arithmetic is transcribed as written.
//
// The frame's chunk is looked up nine separate times and the surface's once.
// 0x007E9320 is a pure walk down a chain, so the answers cannot differ -- but
// the calls are left where the original put them rather than hoisted, because
// nothing here proves the chain is stable and the cost of being wrong about
// that is a plane pointer into the wrong buffer.
void MoviePlayer::PresentFrame(void* frame, void* surface,
                                            unsigned mode) {

    const int payload = At<int>(frame, 0x08);
    unsigned luma = (payload != 0)
                        ? (reinterpret_cast<unsigned>(frame) + static_cast<unsigned>(payload))
                        : 0u;
    unsigned chroma_u = 0;
    unsigned chroma_v = 0;
    int stride = 0;
    int width = 0;
    int height = 0;
    unsigned target = 0;
    int target_stride = 0;

    if (field_c == nullptr) {
        const int first_width = At<int>(BoundOf(frame), 0x18);
        const int first_height = At<int>(BoundOf(frame), 0x1c);
        chroma_u = static_cast<unsigned>((first_height + 0x60) * (first_width + 0x60)) +
                   luma;

        const int kept_width = At<int>(BoundOf(frame), 0x18);
        const int half_height = (At<int>(BoundOf(frame), 0x1c) + 0x60) / 2;
        const int half_width = (kept_width + 0x60) / 2;
        chroma_v = static_cast<unsigned>(half_height * half_width) + chroma_u;

        luma += static_cast<unsigned>((At<int>(BoundOf(frame), 0x18) + 0x61) * 48);

        const int chroma_skip = (At<int>(BoundOf(frame), 0x18) / 2 + 0x31) * 24;
        chroma_u += static_cast<unsigned>(chroma_skip);
        chroma_v += static_cast<unsigned>(chroma_skip);

        target_stride = At<int>(BoundOf(surface), 0x18) * 4;
        const int surface_payload = At<int>(surface, 0x08);
        target = (surface_payload != 0) ? (reinterpret_cast<unsigned>(surface) +
                                           static_cast<unsigned>(surface_payload))
                                        : 0u;

        height = At<int>(BoundOf(frame), 0x1c);
        width = At<int>(BoundOf(frame), 0x18);
        stride = At<int>(BoundOf(frame), 0x18) + 0x60;
    } else {
        const int first_width = At<int>(BoundOf(frame), 0x18);
        const int first_height = At<int>(BoundOf(frame), 0x1c);
        chroma_u = static_cast<unsigned>(first_height * first_width) + luma;

        const int kept_width = At<int>(BoundOf(frame), 0x18);
        const int half_height = At<int>(BoundOf(frame), 0x1c) / 2;
        const int half_width = kept_width / 2;
        chroma_v = static_cast<unsigned>(half_height * half_width) + chroma_u;

        target_stride = At<int>(BoundOf(surface), 0x18) * 4;
        const int surface_payload = At<int>(surface, 0x08);
        target = (surface_payload != 0) ? (reinterpret_cast<unsigned>(surface) +
                                           static_cast<unsigned>(surface_payload))
                                        : 0u;

        height = At<int>(BoundOf(frame), 0x1c);
        width = At<int>(BoundOf(frame), 0x18);
        stride = At<int>(BoundOf(frame), 0x18);
    }

    BlendPlanesToSurface_7f95c3(reinterpret_cast<const unsigned char*>(luma),
        reinterpret_cast<const unsigned char*>(chroma_u),reinterpret_cast<const unsigned char*>(chroma_v),
        stride,width,height,reinterpret_cast<unsigned char*>(target),target_stride,mode);
}

}  // namespace nfs::video

NFS_BIND_CODE(0x005176D0, nfs::video::PresentVideoFrame_5176d0);
NFS_DIAGNOSTIC_CODE(0x005176D0, nfs::video::PresentVideoFrame_5176d0);
