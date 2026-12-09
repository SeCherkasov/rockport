#include "game/world/scenery/scenery_view_record.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/matrices/matrix.h"

namespace nfs::render {
void* NFS_STDCALL MatrixMultiply_7e7d5e(void* out, const void* first, const void* second);;
using MatrixMultiply_7e7d5eFn = void* NFS_STDCALL(void* out, const void* first, const void* second);;
}  // namespace nfs::render

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::render {
}  // namespace nfs::render



// BindTransformSource, zPlatform.obj.

namespace nfs::world {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

// 0x0045DED0: cdecl, two raw float words, with the pair pointer entering
// in eax. Its quadrant-zero reply retains that word's upper half; use the
// explicit call boundary below to forward the complete original reply.
// 0x006BDB50: cdecl (destination, whole packed-angle DWORD), pointer EAX.
using BuildMatrixFn = ::nfs::math::CreateRotationZFn;
// 0x007E7D5E -- `jmp ds:0x008904B0`, which is D3DXMatrixMultiply out of
// d3dx9_26.dll. It is __stdcall like the rest of D3DX and writes all sixty-four
// bytes of the destination, so the destination here is a whole matrix and not
// a shorter buffer.
using MatrixMultiplyFn = void* NFS_STDCALL(float* out, const float* left,
                                           const float* right);

}  // namespace

// ---------------------------------------------------------------------------
// 0x006BFD00 -- build the transform of one source and hang the source off the
// consumer.
//
// cdecl, two arguments, `ret`.
//
// The source's first word points at float words at +0x00 and +0x08.
// 0x0045DED0 receives those bits, in reverse order, and returns the angle
// word forwarded to 0x006BDB50 alongside its matrix destination.
//
// Both matrices are locals; the multiply still runs before publication of
// the source. The original builds the identity with DWORD stores, without
// loading zero or one onto the x87 stack.
//
// The two matrices are sixteen DWORD cells each and the original aligns its frame
// to sixteen bytes for them, which is why they are declared aligned here: D3DX
// is free to read them wide.
//
// The one thing the function leaves behind is the source itself, written to
// +0x80 of the second argument.
// ---------------------------------------------------------------------------
void* SceneryViewRecord::BindView(void* source, SceneryViewRecord* consumer) {
    void* const pair = At<void*>(source, 0);
    unsigned firstWord, secondWord;
    // Original 0x006BFD12/14 reads these words before any floating operation.
    asm volatile("movl 0(%[pair]), %[first]\n\t"
                 "movl 8(%[pair]), %[second]"
                 : [first] "=&r"(firstWord), [second] "=&r"(secondWord)
                 : [pair] "r"(pair)
                 : "memory");
    // Preserve the original implicit eax input and the two argument words.
    // A normal indirect C++ call may use eax for the target address instead.
    unsigned angleWord = reinterpret_cast<unsigned>(pair);
    asm volatile("pushl %[first]\n\t"
                 "pushl %[second]\n\t"
                 "movl %[first], %%ecx\n\t"
                 "movl %[second], %%edx\n\t"
                 "call " NFS_ASM_CODE(4579024) "\n\t"  // 0x0045DED0
                 "leal 8(%%esp), %%esp"
                 : "+&a"(angleWord)
                 : [first] "r"(firstWord), [second] "r"(secondWord)
                 : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
                   "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");

    alignas(16) unsigned transform[16];
    // Preserve the original raw identity-store order without x87 traffic.
    asm volatile(
        "movl $0x3f800000, 0(%[matrix])\n\t"
        "movl $0, 4(%[matrix])\n\t"
        "movl $0, 8(%[matrix])\n\t"
        "movl $0, 12(%[matrix])\n\t"
        "movl $0, 16(%[matrix])\n\t"
        "movl $0x3f800000, 20(%[matrix])\n\t"
        "movl $0, 24(%[matrix])\n\t"
        "movl $0, 28(%[matrix])\n\t"
        "movl $0, 32(%[matrix])\n\t"
        "movl $0, 36(%[matrix])\n\t"
        "movl $0x3f800000, 40(%[matrix])\n\t"
        "movl $0, 44(%[matrix])\n\t"
        "movl $0, 48(%[matrix])\n\t"
        "movl $0, 52(%[matrix])\n\t"
        "movl $0, 56(%[matrix])\n\t"
        "movl $0x3f800000, 60(%[matrix])"
        : : [matrix] "r"(transform) : "memory");

    alignas(16) float built[16];
    ::nfs::Named<BuildMatrixFn>(&::nfs::math::eCreateRotationZ)(built,
                                                            angleWord);
    void* matrixReply =
        ::nfs::Named<::nfs::render::MatrixMultiply_7e7d5eFn>(
            &::nfs::render::MatrixMultiply_7e7d5e)(transform, transform, built);
    // Original 0x006BFDBE..C1 publishes through ECX and retains the
    // import's EAX through RET. Keep that register word live explicitly.
    asm volatile("movl %[consumer], %%ecx\n\t"
                 "movl %[source], 0x80(%%ecx)"
                 : "+a"(matrixReply)
                 : [consumer] "m"(consumer), [source] "r"(source)
                 : "ecx", "memory");
    return matrixReply;
}

}  // namespace nfs::world

namespace nfs::render {
void* BindTransformSource_6bfd00(void* source, void* consumer) {
    return world::SceneryViewRecord::BindView(
        source, static_cast<world::SceneryViewRecord*>(consumer));
}
}

NFS_BIND_CODE(0x006bfd00, nfs::render::BindTransformSource_6bfd00);
NFS_DIAGNOSTIC_CODE(0x006bfd00, nfs::render::BindTransformSource_6bfd00);
