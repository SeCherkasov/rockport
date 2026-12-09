// 0x00783020 -- thiscall, three stack arguments, `ret 0xC` at 0x00783174 and
// no answer. Of zWorld2.obj, next door to WGridManagedDynamicElem::AddElem
// (0x00782CB0), which it ends by calling.
//
// It republishes one dynamic grid element: the old four words at +0x30 are
// taken aside, the element's extents are recomputed from a basis and a size,
// the new place is written over +0x30..+0x38, and the element is handed to
// the grid together with its former box.
//
// The extents are five square roots, and which of their arguments is rounded
// is not a matter of taste -- the original writes six of the nine products to
// four-byte slots and keeps three of them on the coprocessor stack:
//
//   `fstp DWORD PTR [esp+0x34]`   0x00783069   size.x * basis[1]
//   `fstp DWORD PTR [esp+0x18]`   0x0078307A   size.y * basis[4]
//   `fstp DWORD PTR [esp+0x1C]`   0x00783083   size.y * basis[5]
//   `fstp DWORD PTR [esp+0x20]`   0x0078308A   size.y * basis[6]
//   `fstp DWORD PTR [esp+0x0C]`   0x00783096   size.z * basis[8]
//   `fstp DWORD PTR [esp+0x10]`   0x0078309F   size.z * basis[9]
//   `fstp DWORD PTR [esp+0x14]`   0x007830A6   size.z * basis[10]
//
// while `size.x * basis[0]` and `size.x * basis[2]` are squared straight off
// the stack at 0x007830AC and 0x007830B0 and never rounded at all. The answer
// of the third root is likewise kept wide (0x007830FC squares it in place),
// and the other four are put into four-byte slots. Rounding written down with
// a type does not happen at -O3, so each of the seven goes through a
// `volatile float` and the three wide ones do not.
//
// The root itself is 0x005C5E80, `fld [esp+4]; fsqrt; ret` -- our replacement
// (src/game/math/legacy/rawmath.cpp, SquareRootRaw) is those same three bytes, so the
// answer comes back at full width and the alias here says `long double`.
//
// `add esp,0x14` at 0x0078316C takes five words back where AddElem has four,
// and the fifth is not an argument at all: `push ecx` at 0x0078305F is the
// four-byte slot the five square roots are handed through -- every one of them
// does `fstp DWORD PTR [esp]` and then calls -- opened once and never closed.
// The frame reads of AddElem itself stop at its fourth word, and four of its
// six call sites clean 0x10, so four is the number.

#include "game/world/spatial/managed_grid_updates.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"





namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x005C5E80 -- one `fsqrt`; the answer stays in st(0) at full width.
using SqrtFn = long double(float value);

// The `fstp DWORD PTR` of the original: a four-byte slot written and read
// back. `const float x = <float expression>` is not that at -O3.
inline float Narrow(long double wide) {
    volatile float slot = static_cast<float>(wide);
    return slot;
}

// `fstp DWORD PTR [esp]` and then the call: the argument is four bytes wide,
// the answer is not.
inline long double Root(long double sum) {
    volatile float slot = static_cast<float>(sum);
    return ::nfs::Named<::nfs::math::SquareRootRawFn>(&::nfs::math::SquareRootRaw)(slot);
}

}  // namespace

void NFS_THISCALL PublishElemBounds_783020(void* self, const float* place,
                                           const float* basis,
                                           const float* size) {
    At<unsigned>(self, 0x10u) =
        (At<unsigned>(self, 0x10u) & 0xffffff3fu) | 0x30u;

    float* const box = &At<float>(self, 0x30u);
    float former[4];
    former[0] = box[0];
    former[1] = box[1];
    former[2] = box[2];
    former[3] = box[3];

    const long double x = size[0];
    const long double y = size[1];
    const long double z = size[2];

    const long double xRight = x * basis[0];
    const float xUp = Narrow(x * basis[1]);
    const long double xAhead = x * basis[2];
    const float yRight = Narrow(y * basis[4]);
    const float yUp = Narrow(y * basis[5]);
    const float yAhead = Narrow(y * basis[6]);
    const float zRight = Narrow(z * basis[8]);
    const float zUp = Narrow(z * basis[9]);
    const float zAhead = Narrow(z * basis[10]);

    const float first = Narrow(Root(xRight * xRight + xAhead * xAhead));
    const float second = Narrow(Root(
        static_cast<long double>(yAhead) * yAhead +
        static_cast<long double>(yRight) * yRight));
    const long double third = Root(
        static_cast<long double>(zAhead) * zAhead +
        static_cast<long double>(zRight) * zRight);

    At<float>(self, 0x3cu) = static_cast<float>(Root(
        (third * third + static_cast<long double>(second) * second) +
        static_cast<long double>(first) * first));

    // 0x00783121: zUp squared, yUp added to it, xUp added last -- the order
    // is the order of the three `faddp`, and wide addition is not associative.
    const long double span = Root(
        (static_cast<long double>(zUp) * zUp +
         static_cast<long double>(yUp) * yUp) +
        static_cast<long double>(xUp) * xUp);
    At<float>(self, 0x14u) = static_cast<float>(span + span);

    box[0] = place[0];
    box[1] = place[1];
    box[2] = place[2];
    ManagedGridUpdates::RelocateElement(former, box, 1, self);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00783020, nfs::world::PublishElemBounds_783020);
NFS_DIAGNOSTIC_CODE(0x00783020, nfs::world::PublishElemBounds_783020);
