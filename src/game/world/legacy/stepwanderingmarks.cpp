#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/render/scene/scene_view_layout.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/memory/allocation/heap.h"
#include "game/string/string.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

// StepWanderingMarks, zWorld.obj.

namespace nfs::math {
void NormaliseThree(float* result, const float* source);
long double RandomScaled(float scale);
}  // namespace nfs::math

namespace nfs::sweep41 {

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(self) + offset);
}

template <class T>
T Global(unsigned address) {
    return *::nfs::OpaqueAt<T>(address);
}

// A .rdata word the original names as a float operand.
float Constant(unsigned address) { return *::nfs::OpaqueAt<float>(address); }

// The x87 width the original works at between a store and its next use.
long double Wide(float value) { return value; }

// The original reaches the sine through the x87 instruction, not through a
// library call; geom4.cpp does the same and this is copied from it.
// The answer stays at the x87 width the instruction leaves it at: the
// original multiplies the result of `fsin` without storing it first.
// `fsqrt` for the same reason: the builtin would grow an errno path and a
// call into a library that is not there.
long double SquareRoot(long double value) {
    long double result;
    __asm__("fsqrt" : "=t"(result) : "0"(value));
    return result;
}

}  // namespace

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using RandomScaledFn = decltype(::nfs::math::RandomScaled);

// 0x0073CDB0, thiscall, `ret 0x4`. The per-frame step of a small set of
// wandering marks -- how many there are, where each one has got to, and when
// each one starts again.
//
// How many depends on two things: a field of the record, which switches them
// off outright, and a mode number, which chooses between ten and twenty. The
// float at +0x28C is compared against zero with `fucompp` and `test ah,0x44`,
// and by parity `jp` there is taken when the two are NOT equal -- so a
// non-zero field is the one that gives a count at all.
//
// The countdown at +0 runs down by the frame time unless the flag at
// 0x009B0A58 says otherwise. When it reaches zero the mark is reseeded: the
// countdown is reloaded from +4 as a word, not as a number, and the two
// leading fields are given fresh random values.
//
// Otherwise the mark advances, and the advance is dropped -- the countdown
// word cleared -- if either coordinate has left its range. The direction is
// the pair of offsets brought to unit length, and only the first component is
// used; the other two are scaled and stored into slots nothing reads, which
// is what the original does and is left as it stands.
void NFS_THISCALL StepWanderingMarks(void* self, void* record) {
    const float frameTime = Global<float>(NFS_AT(bss_00925970));

    const float* const motion =
        reinterpret_cast<const float*>(At<unsigned char*>(record, 0x40) + 0x200);
    const long double length =
        Wide(motion[2]) * motion[2] + Wide(motion[0]) * motion[0];
    const float speed = static_cast<float>(
        SquareRoot(length + Wide(motion[1]) * motion[1]) *
        Constant(NFS_AT_INT(data_00904B30)));

    void* const owner = At<void*>(record, 0x68);
    if (At<int>(owner, 0x234) != 0) {
        At<int>(self, 0) = 0;
    } else {
        int wanted;
        if (static_cast<int>(::nfs::render::SceneViewLayout::RequestedCameraMode()) >= 3) {
            wanted = At<float>(At<void*>(record, 0x68), 0x28c) !=
                             Constant(NFS_AT_INT(sharedFloatZero))
                         ? 0xa
                         : 0;
        } else {
            wanted = At<float>(At<void*>(record, 0x68), 0x28c) !=
                             Constant(NFS_AT_INT(sharedFloatZero))
                         ? 0x14
                         : 0;
        }
        At<int>(self, 0) = wanted;
    }

    int index = 0;
    if (At<int>(self, 0) > 0) {
        // The original walks a cursor that sits eight bytes into each entry
        // and reaches back with negative offsets; here the entry's own start
        // is the base, so the four leading fields are +0, +4, +8 and +0x0C.
        unsigned char* entry = static_cast<unsigned char*>(self) + 0x04;
        do {
            if (Global<int>(NFS_AT(bss_009B0A58)) == 0) {
                ::nfs::StoreWord<float>(entry, 0x08,
                                        At<float>(entry, 0x08) - frameTime);
            }

            if (!(At<float>(entry, 0x08) > Constant(NFS_AT_INT(sharedFloatZero)))) {
                // A word moved as a word, which is what the original does.
                ::nfs::StoreWord<unsigned>(entry, 0x08,
                                           At<unsigned>(entry, 0x0c));
                At<float>(entry,
                          0x00) = ::nfs::Named<RandomScaledFn>(&::nfs::math::RandomScaled)(1.0f);
                At<float>(entry,
                          0x04) = ::nfs::Named<RandomScaledFn>(&::nfs::math::RandomScaled)(1.0f);
            } else {
                const long double advanced =
                    Wide(Constant(NFS_AT_INT(data_00904B2C))) * At<float>(entry, 0x14) *
                        frameTime +
                    At<float>(entry, 0x04);
                const float reached = static_cast<float>(advanced);
                At<float>(entry, 0x04) = reached;

                if (reached > Constant(NFS_AT_INT(sharedUnitAndBaseInterface)) ||
                    At<float>(entry, 0x00) > Constant(NFS_AT_INT(sharedUnitAndBaseInterface)) ||
                    At<float>(entry, 0x00) < Constant(NFS_AT_INT(sharedFloatZero))) {
                    ::nfs::StoreWord<unsigned>(entry, 0x08, 0);
                } else {
                    float heading[3];
                    heading[0] = static_cast<float>(Wide(At<float>(entry, 0)) -
                                                    Constant(NFS_AT_INT(sharedGeneralHalf)));
                    heading[2] = 0.0f;
                    heading[1] = static_cast<float>(Wide(reached) -
                                                    Constant(NFS_AT_INT(earlySharedFloat0p1)));
                    ::nfs::math::NormaliseThree(heading, heading);

                    const long double along = Wide(heading[0]) * speed;
                    heading[1] = static_cast<float>(Wide(heading[1]) * speed);
                    heading[2] = static_cast<float>(Wide(heading[2]) * speed);
                    At<float>(entry, 0x00) =
                        static_cast<float>(along + At<float>(entry, 0x00));
                }

                if (speed > Constant(NFS_AT_INT(data_00904B34))) {
                    int step = At<int>(entry, 0x18) + 1;
                    step &= static_cast<int>(0x80000003u);
                    if (step < 0) {
                        --step;
                        step |= static_cast<int>(0xfffffffcu);
                        ++step;
                    }
                    At<int>(entry, 0x18) = step;
                }
            }

            ++index;
            entry += 0x1c;
        } while (index < At<int>(self, 0));
    }
}

}  // namespace nfs::sweep41

NFS_BIND_CODE(0x0073cdb0, nfs::sweep41::StepWanderingMarks);
NFS_DIAGNOSTIC_CODE(0x0073cdb0, nfs::sweep41::StepWanderingMarks);
