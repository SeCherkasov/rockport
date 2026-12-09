#if defined(__x86_64__)
#include "game/render/scene/scene_view.h"
#include "game/render/scene/view_projection.h"
#include "game/math/calculation.h"
#include <cmath>
#include <cstring>
namespace nfs::math { void TransformBoundsInPlace(const void*,void*,void*); }
namespace nfs::render {
int SceneView::ClassifyBounds(const void* lowest,const void* highest,const void* frame) {
 return math::WithPrecision([&]<class Real>() -> int {
  float low[3],high[3],center[3],extent[3];
  std::memcpy(low,lowest,12); std::memcpy(high,highest,12);
  if(frame)math::TransformBoundsInPlace(frame,low,high);
  auto narrow=[](Real value) {volatile float result=value;return result;};
  for(unsigned i=0;i<3;++i) center[i]=narrow((Real(high[i])+low[i])*Real(.5f));
  for(unsigned i=0;i<3;++i) extent[i]=narrow(Real(high[i])-center[i]);
  const auto& planes=static_cast<const ViewProjectionPrefix*>(platform)->planes;
  bool touched=false;
  for(const auto& plane:planes) {
   const auto& p=plane.coefficients;
   const Real radius=(Real(std::fabs(p[1]))*extent[1]+Real(std::fabs(p[2]))*extent[2])+Real(std::fabs(p[0]))*extent[0];
   const Real distance=((Real(center[1])*p[1]+Real(center[2])*p[2])+Real(center[0])*p[0])+p[3];
   if(distance+radius<Real(0))return 0;
   if(distance-radius<Real(0))touched=true;
  }
  return touched?1:2;
 });
}
}

#else
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/scene/scene_view.h"
#include "core/original_data/shared/objects.h"

// 0x006CF2B0 -- where an axis-aligned box stands with respect to six planes.
//
// Thiscall with three stack arguments (`ret 0xC`): the low corner, the high
// corner, and a frame that may be null. The answer is 0 when the box is
// wholly outside, 1 when it straddles at least one plane and 2 when it is
// wholly inside -- the original builds it as `xor eax,eax; test esi,esi;
// sete al; inc eax`, so the two-way flag becomes a three-way answer only
// because the outside case has already returned.
//
// The six planes are not the object's own: `mov eax,DWORD PTR [esi]` takes the
// word at the front of the object and the planes start 0x140 into whatever
// that points at, four floats each -- normal, then the constant. The loop runs
// its counter from one to six.
//
// The corners are copied into the frame with plain `mov`, and only then, and
// only if the frame argument is not null, handed to 0x006BE800 to be moved --
// that one rewrites both corners in place, so what the rest of the body reads
// is the transformed box. It is ours already (math/geom25.cpp), so it goes by
// name.
//
// The box is turned into a centre and a half-extent, and both are rounded:
// `fstp DWORD PTR` at 0x006CF321, 0x006CF333 and 0x006CF345 for the centre and
// at 0x006CF351, 0x006CF35D and 0x006CF369 for the extent. Everything after
// that stays on the register stack -- the projected radius and the signed
// distance are never stored, and the two comparisons are made against them at
// full width.
//
// The nonpop FST at 0x006CF38C leaves ST0 wide but still affects FP
// status and exception delivery. Keep it and both FXCH instructions at
// 0x006CF37D/0x006CF37F in their original positions.
//
// Both guards are `test ah,0x5`, and they are the two ends of that mask:
// 0x006CF3C0 is `jnp` and 0x006CF3D1 is `jp`. The mask groups greater, equal
// and unordered onto parity, so `jnp` leaves only "less" and `jp` leaves
// everything but it. Written out, that is `distance + radius < 0` for the
// early exit and `distance - radius < 0` for the straddle flag, both of them
// plain -- a not-a-number distance neither leaves early nor sets the flag, and
// the answer for such a box is 2.

namespace nfs::math {
void TransformBoundsInPlace(const void* frame, void* lowest, void* highest);
}  // namespace nfs::math

namespace nfs::render {

int SceneView::ClassifyBounds(const void* lowest, const void* highest,
                              const void* frame) {
    void* const self = this;
    // Relative offsets match the original private frame: high at +0x10,
    // centre at +0x20, low/extent at +0x30, and the nonpop FST at +0x0C.
    alignas(16) unsigned words[16];
    // Retain frame's memory constraint for the C++ test below; dropping it
    // makes GCC keep frame live and spill self across this block.
    asm volatile(
        "movl %[low], %%eax\n\t"
        "movl 4(%%eax), %%edx\n\t"
        "movl 0(%%eax), %%ecx\n\t"
        "movl 8(%%eax), %%eax\n\t"
        "movl %%eax, 0x38(%[words])\n\t"
        "movl %[high], %%eax\n\t"
        "movl %%ecx, 0x30(%[words])\n\t"
        "movl 0(%%eax), %%ecx\n\t"
        "movl %%edx, 0x34(%[words])\n\t"
        "movl 4(%%eax), %%edx\n\t"
        "movl 8(%%eax), %%eax\n\t"
        "movl %%eax, 0x18(%[words])\n\t"
        "movl %%ecx, 0x10(%[words])\n\t"
        "movl %%edx, 0x14(%[words])"
        :
        : [low] "m"(lowest), [high] "m"(highest), [matrix] "m"(frame),
          [words] "r"(words)
        : "eax", "ecx", "edx", "cc", "memory");
    if (frame != nullptr) {
        ::nfs::math::TransformBoundsInPlace(frame, words + 12, words + 4);
    }

    int answer;
    unsigned straddles;
    // All 54 physical FP instructions stay ordered inside this one block.
    // The scratch FST and the two FXCH operations also affect x87 state.
    asm volatile(
        "flds 0x10(%[words])\n\t"
        "movl 0(%[self]), %%eax\n\t"
        "fadds 0x30(%[words])\n\t"
        "xorl %%esi, %%esi\n\t"
        "movl $1, %%edx\n\t"
        "leal 0x144(%%eax), %%ecx\n\t"
        "fmuls %[half]\n\t"
        "fstps 0x20(%[words])\n\t"
        "flds 0x14(%[words])\n\t"
        "fadds 0x34(%[words])\n\t"
        "fmuls %[half]\n\t"
        "fstps 0x24(%[words])\n\t"
        "flds 0x18(%[words])\n\t"
        "fadds 0x38(%[words])\n\t"
        "fmuls %[half]\n\t"
        "fstps 0x28(%[words])\n\t"
        "flds 0x10(%[words])\n\t"
        "fsubs 0x20(%[words])\n\t"
        "fstps 0x30(%[words])\n\t"
        "flds 0x14(%[words])\n\t"
        "fsubs 0x24(%[words])\n\t"
        "fstps 0x34(%[words])\n\t"
        "flds 0x18(%[words])\n\t"
        "fsubs 0x28(%[words])\n\t"
        "fstps 0x38(%[words])\n\t"
        "1: flds 0(%%ecx)\n\t"
        "fabs\n\t"
        "fmuls 0x34(%[words])\n\t"
        "flds 4(%%ecx)\n\t"
        "fabs\n\t"
        "fxch %%st(1)\n\t"
        "fxch %%st(1)\n\t"
        "fmuls 0x38(%[words])\n\t"
        "faddp %%st, %%st(1)\n\t"
        "flds -4(%%ecx)\n\t"
        "fabs\n\t"
        "fsts 0x0c(%[words])\n\t"
        "fmuls 0x30(%[words])\n\t"
        "faddp %%st, %%st(1)\n\t"
        "flds 0x24(%[words])\n\t"
        "fmuls 0(%%ecx)\n\t"
        "flds 0x28(%[words])\n\t"
        "fmuls 4(%%ecx)\n\t"
        "faddp %%st, %%st(1)\n\t"
        "flds 0x20(%[words])\n\t"
        "fmuls -4(%%ecx)\n\t"
        "faddp %%st, %%st(1)\n\t"
        "fadds 8(%%ecx)\n\t"
        "fld %%st(0)\n\t"
        "fadd %%st(2), %%st\n\t"
        "fcomps %[zero]\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x5, %%ah\n\t"
        "jnp 3f\n\t"
        "fsub %%st(1), %%st\n\t"
        "fcomps %[zero]\n\t"
        "fnstsw %%ax\n\t"
        "fstp %%st(0)\n\t"
        "testb $0x5, %%ah\n\t"
        "jp 2f\n\t"
        "movl $1, %%esi\n\t"
        "2: incl %%edx\n\t"
        "addl $16, %%ecx\n\t"
        "cmpl $6, %%edx\n\t"
        "jle 1b\n\t"
        "xorl %%eax, %%eax\n\t"
        "testl %%esi, %%esi\n\t"
        "sete %%al\n\t"
        "incl %%eax\n\t"
        "jmp 4f\n\t"
        "3: fstp %%st(0)\n\t"
        "xorl %%eax, %%eax\n\t"
        "fstp %%st(0)\n\t"
        "4:"
        : "=&a"(answer), "=&S"(straddles)
        : [self] "r"(self), [words] "r"(words),
          [half] "m"(*reinterpret_cast<const float*>(NFS_AT(sharedGeneralHalf))),
          [zero] "m"(*reinterpret_cast<const float*>(NFS_AT(sharedFloatZero)))
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)");
    return answer;
}

int NFS_THISCALL ClassifyBoxAgainstPlanes_6cf2b0(void* self, const void* lowest,
                                               const void* highest, const void* frame) {
    return static_cast<SceneView*>(self)->ClassifyBounds(lowest, highest, frame);
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006cf2b0, nfs::render::ClassifyBoxAgainstPlanes_6cf2b0);
NFS_DIAGNOSTIC_CODE(0x006cf2b0, nfs::render::ClassifyBoxAgainstPlanes_6cf2b0);

#endif
