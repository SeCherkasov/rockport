#include "game/math/geometry/geometry_kernels.h"
#include "game/math/vectors/vector_transform.h"
#include "game/frontend/widescreen.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void NormaliseThree(float* result, const float* source);
void OrderTwoPairs(float* record);
}  // namespace nfs::math
namespace nfs::sweep06 {
}  // namespace nfs::sweep06



namespace nfs::math {

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// |a - b| <= epsilon, with the original's answer for a NaN on either side.
bool WithinEpsilon(float a, float b, float epsilon) {
    return (a + epsilon >= b) && (a - epsilon <= b);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x00584E60 -- rebuild the four edge planes of a screen-space quad.
//
// One argument on the stack and `ret 4`, so the callee takes it off: stdcall.
// ecx is written before it is read (`lea ecx,[esp+0x100]`), so there is no
// hidden this. Nothing calls it by address in the image and nothing reads eax
// after it, so it is void.
//
// The object it is handed keeps at +0xA4 the widget whose rectangle is being
// measured. From that widget it takes a sixteen-bit kind at +0x20 and a
// pointer at +0x2C, and hands both to 0x005848B0, which fills in a 4x4 matrix
// and four words of colour. 0x005848B0 ends on `ret 0x14` -- five arguments,
// callee-cleaned -- so it is declared stdcall here; getting that wrong leaves
// twenty bytes of rubbish on the stack of every call.
//
// The matrix that comes back is then multiplied by a fixed one that only
// translates by (320, 240, 0) -- the centre of the game's 640x480 design
// resolution. The multiply at 0x0045ECF0 is called with the destination equal
// to its second source, and so is the point transform at 0x0045ED20 in the
// loop below: `f(x, m, x)`. Both are the game's own, called by address, so
// the aliasing is the original's business and not ours. It is worth knowing
// about all the same, because the moment either is restored the new body has
// to read its source out before it writes its answer.
//
// Only two kinds of widget are measured -- the value at widget+0x18 is 1 or 9
// -- and everything else returns with the low bit of +0x90 already cleared.
//
// The quad starts as the unit square centred on the origin, in the winding
// (-.5,-.5) (+.5,-.5) (+.5,+.5) (-.5,+.5), and each corner is run through the
// matrix and then flattened to z = 0.
//
// What follows is an axis-alignment test written eight comparisons at a time.
// Each pair
//
//     fld a; fadd eps; fcom  b ; test ah,0x01 ; jne  away
//     fld a; fsub eps; fcomp b ; test ah,0x41 ; jp   away
//
// asks |a - b| <= 1e-3 (the epsilon at 0x0089F704), and it asks it in a way
// that sends a NaN away in both halves: `jne` on C0 fires on less-or-unordered
// and `jp` on C0|C3 parity fires on greater-or-unordered. Written as
// `(a + eps >= b) && (a - eps <= b)` the C++ answers the same for NaN, which
// `a + eps < b` negated would not.
//
// The first four pairs ask whether the quad is a rectangle with corner 0 above
// corner 3 and corner 1 above corner 2. If not, the second four ask the same
// question one corner over, and on success the quad is rotated by one so that
// the rest of the function sees the first arrangement. The original does that
// rotation with corner 0 already loaded onto the x87 stack, precisely because
// corner 3 is about to be overwritten by it; we save the three words first,
// which is the same trick spelled out.
//
// Either way the object's +0x90 gets its low bit set and 0x0056FCC0 sorts the
// quad's x and y extents into order.
//
// The plane loop is the point of the function. For each edge i the difference
// to the next corner gives the plane normal turned a quarter turn in the
// screen plane -- (-dy, dx, 0) -- which is normalized in place by 0x0045F490
// and written at +0x40 + i*16. The distance is minus the dot of that normal
// with the edge's own first corner and goes at +0x80 + i*4, which is exactly
// where the four normals stop: 0x40 + 4*16 = 0x80.
//
// The last block is why the distances and the rectangle share those sixteen
// bytes. When the quad turned out to be axis-aligned the four planes are
// redundant, and +0x80..+0x8C is overwritten with the rectangle itself, taken
// from the corners the alignment test proved equal.
// ---------------------------------------------------------------------------

// 0x005848B0 -- `ret 0x14`, five arguments on the stack and a sixth in ecx:
// it saves ecx at 0x005848CD and uses it as a base at 0x00584DB1,
// `movzx edx,BYTE PTR [eax+ecx*1+0xB9]`, on every path where the `kind`
// argument is not nought. The original here writes nothing into ecx before the
// call, so what reaches it is what its own caller left -- which makes ecx an
// argument of this function too, and the reason it is declared thiscall below.
using BuildQuadMatrixFn = void NFS_THISCALL(void* owner, void* source,
                                            float* matrix, unsigned* colours,
                                            unsigned kind, float scale);
using MultiplyFn = void(float* destination, const float* left,
                        const float* right);
using OrderExtentsFn = void(float* quad);
using NormalizeFn = void(float* destination, const float* source);

// The `owner` argument is the one the original never names: it arrives in ecx,
// is never written here, and goes straight on into 0x005848B0. Declaring the
// body stdcall left in ecx whatever GCC had put there, and the table walk in
// the callee read off it. Found by `make livein`; `ret 0x4` is unchanged --
// thiscall pops the one stack argument and nothing else.
void NFS_THISCALL BuildQuadPlanes_584e60(void* owner, void* self) {
    unsigned char* p = static_cast<unsigned char*>(self);

    float screen[16];
    float quad[16];
    unsigned colours[4];
    float matrix[16];

    // Identity with the screen centre in the translation row. Spelled out
    // rather than looped: at -O3 a loop over sixteen words becomes a memset,
    // and the original makes no call there.
    screen[0] = 1.0f;   screen[1] = 0.0f;   screen[2] = 0.0f;   screen[3] = 0.0f;
    screen[4] = 0.0f;   screen[5] = 1.0f;   screen[6] = 0.0f;   screen[7] = 0.0f;
    screen[8] = 0.0f;   screen[9] = 0.0f;   screen[10] = 1.0f;  screen[11] = 0.0f;
    screen[12] = ::nfs::frontend::widescreen::HudHalfWidth(); screen[13] = 240.0f; screen[14] = 0.0f; screen[15] = 1.0f;

    void* widget = At<void*>(p, 0xa4);
    const unsigned kind = At<unsigned short>(widget, 0x20);
    void* source = At<void*>(widget, 0x2c);
    ::nfs::CodeAt<BuildQuadMatrixFn>(0x005848b0u)(owner, source, matrix, colours,
                                                  kind, 1.0f);
    ::nfs::CodeAt<MultiplyFn>(0x0045ecf0u)(matrix, screen, matrix);

    const unsigned shape = At<unsigned>(At<void*>(p, 0xa4), 0x18);
    if (shape != 1u && shape != 9u) {
        return;
    }

    quad[0] = -0.5f;  quad[1] = -0.5f;  quad[2] = 0.0f;
    quad[4] = 0.5f;   quad[5] = -0.5f;  quad[6] = 0.0f;
    quad[8] = 0.5f;   quad[9] = 0.5f;   quad[10] = 0.0f;
    quad[12] = -0.5f; quad[13] = 0.5f;  quad[14] = 0.0f;

    for (unsigned corner = 0; corner < 4; ++corner) {
        float* point = quad + corner * 4;
        ::nfs::math::eMulVector3(point, matrix, point);
        point[2] = 0.0f;
    }

    const float epsilon = NFS_OBJ(rdata_0089F704, .field_00);

    unsigned flags = At<unsigned>(p, 0x90) & 0xfffffffeu;
    At<unsigned>(p, 0x90) = flags;

    if(geometry::BuildQuadPlanes(quad,reinterpret_cast<float*>(p+0x40),
                                reinterpret_cast<float*>(p+0x80),epsilon)) {
        At<unsigned>(p,0x90)=flags|1u;
    }
}

}  // namespace nfs::math

NFS_BIND_CODE(0x00584e60, nfs::math::BuildQuadPlanes_584e60);
NFS_DIAGNOSTIC_CODE(0x00584e60, nfs::math::BuildQuadPlanes_584e60);
