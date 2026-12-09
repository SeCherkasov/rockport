#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
}  // namespace nfs::math



// Two bodies of the front end: one spins the four corners of a box about its
// own middle, and one walks two lists of children side by side.

namespace nfs::frontend {
namespace {
template <class T>
inline T ReadAt(unsigned address) {
    unsigned where = address;
    __asm__("" : "+r"(where));
    T value;
    __builtin_memcpy(&value, reinterpret_cast<const void*>(where), sizeof value);
    return value;
}

}  // namespace

// The body of 0x0056FAE0. The object arrives in esi and the three floats on the
// stack, so the replacement below is a naked thunk that pushes esi in front of
// the copied arguments; `NFS_TAKES_ESI_CDECL` says so in the head, which is the
// only place `make livein` can read it.
//
// The eight floats are the four corners of a box. Half its width and half its
// height are taken first, and every corner is moved by them and by the two
// offsets, which puts the box's middle at the origin. Then every corner is
// turned by the angle -- the first argument scaled by the constant at
// 0x008941F0 and truncated to a packed sixteen-bit angle, whose sine comes from
// 0x0045DB30 and whose cosine comes from 0x0045DBF0, that being the same table
// read a quarter turn along -- and moved back.
//
// The four turned second components are all worked out before the first
// component of any corner is written, because each of them reads a pair the
// writes below would have changed.
//
// The caller at 0x0059A3FA reads no answer: it reloads the stack pointer and
// divides a constant by one of its own slots. So this is void.
void RotateCornersBody_56fae0(void* self, float turn, float shift_first,
                              float shift_second) {
    float* const corner = static_cast<float*>(self);
    const float half = ReadAt<float>(NFS_AT(sharedGeneralHalf));

    const float middle_first = (corner[4] - corner[0]) * half;
    const float middle_second = (corner[5] - corner[1]) * half;

    corner[0] = corner[0] - middle_first - shift_first;
    corner[1] = corner[1] - middle_second - shift_second;
    corner[2] = corner[2] - middle_first - shift_first;
    corner[3] = corner[3] - middle_second - shift_second;
    corner[4] = corner[4] - middle_first - shift_first;
    corner[5] = corner[5] - middle_second - shift_second;
    corner[6] = corner[6] - middle_first - shift_first;
    corner[7] = corner[7] - middle_second - shift_second;

    const int truncated = static_cast<int>(turn * ReadAt<float>(NFS_AT(sharedAngleUnitsPerRadian)));
    const unsigned angle = static_cast<unsigned short>(truncated);

    const float sine = ::nfs::CodeAt<float(unsigned)>(0x0045db30u)(angle);
    const float cosine = ::nfs::CodeAt<float(unsigned)>(0x0045dbf0u)(angle);

    const float turned_1 = cosine * corner[1] - sine * corner[0];
    const float turned_3 = cosine * corner[3] - sine * corner[2];
    const float turned_5 = cosine * corner[5] - sine * corner[4];
    const float turned_7 = cosine * corner[7] - sine * corner[6];

    const float turned_0 = sine * corner[1] + cosine * corner[0];
    const float turned_2 = cosine * corner[2] + sine * corner[3];
    const float turned_4 = cosine * corner[4] + sine * corner[5];
    const float turned_6 = cosine * corner[6] + sine * corner[7];

    corner[0] = turned_0 + middle_first + shift_first;
    corner[1] = turned_1 + middle_second + shift_second;
    corner[2] = turned_2 + middle_first + shift_first;
    corner[3] = turned_3 + middle_second + shift_second;
    corner[4] = turned_4 + middle_first + shift_first;
    corner[5] = turned_5 + middle_second + shift_second;
    corner[6] = turned_6 + middle_first + shift_first;
    corner[7] = turned_7 + middle_second + shift_second;
}

// 0x0056FAE0 itself: the three copies go down first, in the order cdecl wants
// them, then esi. Four words come off together, and the caller cleans its own.
NFS_TAKES_ESI_CDECL __attribute__((naked))
void RotateCorners_56fae0(float, float, float) {
    __asm__ volatile("push 0xc(%%esp)\n\t"
                     "push 0xc(%%esp)\n\t"
                     "push 0xc(%%esp)\n\t"
                     "push %%esi\n\t"
                     "mov %0, %%eax\n\t"
                     "call *%%eax\n\t"
                     "lea 0x10(%%esp), %%esp\n\t"
                     "ret"
                     :: "i"(&RotateCornersBody_56fae0));
    __builtin_unreachable();
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0056fae0, nfs::frontend::RotateCorners_56fae0);
NFS_DIAGNOSTIC_CODE(0x0056fae0, nfs::frontend::RotateCorners_56fae0);
