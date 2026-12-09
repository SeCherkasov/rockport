#include "game/render/lighting/sun_resources.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/memory/allocation/heap.h"
#include "game/string/string.h"
#include "core/original_data/dead/objects.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// sh_Setup, zWorld.obj.

namespace nfs::math {void SineAndCosineFromWord(void* sine, void* cosine, unsigned short turn);
int TableAngle(float a, float b);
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

template <class T>
T& GlobalRef(unsigned address) {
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

namespace {

// `fabs` clears the sign bit and nothing else. Written as an inline `if (x <
// 0) x = -x;` it would leave a negative zero alone, and the sum of two of
// those decides a division by zero further down.
long double Magnitude(long double value) {
    long double result;
    __asm__("fabs" : "=t"(result) : "0"(value));
    return result;
}

}  // namespace

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using TableAngleFn = decltype(::nfs::math::TableAngle);

// 0x007437B0, cdecl, one argument, aligned frame. The offset from a reference
// point to the argument is written to 0x009B27D0, and 0x009AE498 gets the
// reciprocal of its third component.
//
// The reference is the object at 0x00916054 -- its +0x2C, +0x30 and +0x34 --
// and when there is none the three literals the original spells out stand in.
// The third of those is a bit pattern, 0x45DAC000, and is moved as a word.
//
// The pitch of the offset is taken with the table angle; below 0x0FA0 of a
// turn the offset is bent back up to that angle. The bend keeps the length,
// turns the third component into the sine of the fixed angle and rescales the
// first two by the cosine over their own sum of magnitudes.
//
// Three of the differences are stored as floats but only the first is read
// back for the length: the original keeps the second and third on the x87
// stack, and squaring the wider value is not the same as squaring the stored
// one. That is why the first is a `float` here and the other two are not.
//
// The last compare is `fucompp` against 0x00890968: equal writes a zero word,
// and anything else -- a NaN included -- takes the division.
void sh_Setup(const float* point) {
    const void* const reference = Global<const void*>(NFS_ADDR(::nfs::render::SunResources::CurrentRecordSlot()));

    float alongFirst;
    float alongSecond;
    unsigned alongThird;
    if (reference == nullptr) {
        alongFirst = Constant(NFS_AT_INT(rdata_008B4BA8));
        alongThird = 0x45dac000u;
        alongSecond = Constant(NFS_AT_INT(sharedFloatZero));
    } else {
        alongFirst = At<float>(reference, 0x2c);
        alongSecond = At<float>(reference, 0x30);
        alongThird = At<unsigned>(reference, 0x34);
    }

    const float first = static_cast<float>(Wide(point[0]) - alongFirst);
    const long double second = Wide(point[1]) - alongSecond;
    const long double third =
        Wide(point[2]) - __builtin_bit_cast(float, alongThird);

    GlobalRef<float>(NFS_AT_INT(bss_009B27D0)) = first;
    GlobalRef<float>(NFS_AT_INT(bss_009B27D4)) = static_cast<float>(second);
    GlobalRef<float>(NFS_AT_INT(bss_009B27D8)) = static_cast<float>(third);

    const float planar = static_cast<float>(Wide(first) * first + second * second);
    const float lifted = static_cast<float>(-third);
    const int turn = ::nfs::Named<TableAngleFn>(&::nfs::math::TableAngle)(
        static_cast<float>(SquareRoot(Wide(planar))), lifted);

    if (static_cast<unsigned short>(turn) < 0xfa0u) {
        float sine;
        float cosine;
        ::nfs::math::SineAndCosineFromWord(&sine, &cosine, 0xfa0);

        const long double length = SquareRoot(
            Wide(Global<float>(NFS_AT(bss_009B27D8))) * Global<float>(NFS_AT(bss_009B27D8)) +
            Wide(Global<float>(NFS_AT(bss_009B27D4))) * Global<float>(NFS_AT(bss_009B27D4)) +
            Wide(Global<float>(NFS_AT(bss_009B27D0))) * Global<float>(NFS_AT(bss_009B27D0)));

        GlobalRef<float>(NFS_AT_INT(bss_009B27D8)) = static_cast<float>(-(Wide(sine) * length));

        const long double share =
            Constant(NFS_AT_INT(sharedUnitAndBaseInterface)) / (Magnitude(Global<float>(NFS_AT(bss_009B27D4))) +
                                    Magnitude(Global<float>(NFS_AT(bss_009B27D0))));
        GlobalRef<float>(NFS_AT_INT(bss_009B27D0)) = static_cast<float>(
            Wide(Global<float>(NFS_AT(bss_009B27D0))) * share * length * cosine);
        GlobalRef<float>(NFS_AT_INT(bss_009B27D4)) = static_cast<float>(
            share * Global<float>(NFS_AT(bss_009B27D4)) * length * cosine);
    }

    if (Global<float>(NFS_AT(bss_009B27D8)) == Constant(NFS_AT_INT(sharedFloatZero))) {
        ::nfs::StoreWordAt<unsigned>(NFS_AT_INT(bss_009AE498), 0);
    } else {
        GlobalRef<float>(NFS_AT_INT(bss_009AE498)) = static_cast<float>(
            Constant(NFS_AT_INT(sharedUnitAndBaseInterface)) / Global<float>(NFS_AT(bss_009B27D8)));
    }
}

}  // namespace nfs::sweep41

NFS_BIND_CODE(0x007437b0, nfs::sweep41::sh_Setup);
NFS_DIAGNOSTIC_CODE(0x007437b0, nfs::sweep41::sh_Setup);
