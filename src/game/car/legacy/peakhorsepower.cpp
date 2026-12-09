#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/attrib/database/attribute_entries.h"
#include <bit>
#include "game/car/powertrain/engine_drivetrain.h"
#include "game/attrib/instances/attrib.h"

#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.


// One body: 0x0066BFA0. It sweeps the engine's torque curve and answers the
// largest horsepower figure on it.
//
// The name is not a guess. The last factor of the product is the word at
// 0x008A9390 (`fmul DWORD PTR ds:0x8a9390` at 0x0066C10A), and that word is
// 0x3947A718 -- 0.00019040366f, which is 1/5252 to every bit a float holds.
// 5252 is the constant that turns torque and revolutions per minute into
// horsepower, so the product `(1 + boost) * torque * rpm / 5252` is exactly
// that, and the running comparison at 0x0066C110 keeps the largest of them.
//
// Subsystem: `car`. The two attributes it reads are 'engine' (0xF1F5FBC7 at
// 0x0066BFBF) and 'induction' (0xC92A0142 at 0x0066BFE9), and the helper it
// samples with is 0x0066BCC0, restored by EngineTuning::Boost -- the
// forced-induction curve of the engine. The router says `attrib`, and the
// reason is on the face of the body: eight of its fourteen calls are attribute
// machinery. But that is how this function reaches the two curves, not what it
// computes; what it computes is a figure of the car's engine.
//
// Convention: bare `ret` at 0x0066C175 and at 0x0066C060, and nothing arrives
// in ecx -- the first instruction that touches it, at 0x0066BFC4, writes it.
// Cdecl. The two stack arguments were read at `[esp+0x48]` (0x0066BFB9) and
// `[esp+0x54]` (0x0066C0B1), which the frame trace puts at +0x4 and +0x8: the
// SEH frame takes three words, `sub esp,0x34` thirteen more, and each `push`
// on the way one apiece.
//
// The answer is narrow on both paths -- `fld DWORD PTR ds:0x890968` at
// 0x0066C04B is the zero constant, and `fld DWORD PTR [esp+0xC]` at
// 0x0066C161 reads a four-byte slot -- so `float` is what the original hands
// back, not a rounding we introduce.
//
// The SEH frame (0x0066BFA0..0x0066BFB4, the four state words it steps
// through, and the unregistration at 0x0066C16B) exists to release the two
// handles on a throw. The module is built -fno-exceptions, so it has no source
// form; the two releases on the normal paths are reproduced, and they are the
// ones that run.

namespace nfs::car {
namespace {

// 0x00454810, ours (attrib/attrib.cpp, GetValuePtr) -- CodeAt. Thiscall, two
// stack arguments, `ret 0x8`.
using GetValueFn = void* NFS_THISCALL(void* owner, unsigned key, int index);

// 0x006269B0, ours (attrib/defaults.cpp, DefaultValuePtr) -- CodeAt. Cdecl,
// one stack argument, bare `ret`. It ignores the size and answers the shared
// block of zeros; the size is carried because it is what the original passes.
using DefaultValueFn = void*(unsigned size);

// 0x004AB2C0 and 0x0066B970, ours (attrib/bind.cpp, HandleBind<...>) --
// CodeAt. Thiscall, three stack arguments, `ret 0xC`. Two instantiations of
// one template, one per class; the original reaches each at its own address
// and so do we.
using BindFn = ::nfs::attrib::CollectionHandle* NFS_THISCALL(
    ::nfs::attrib::CollectionHandle* self, void* source, unsigned unknown_0c,
    void* unknown_00);

// 0x0045A430, ours (attrib/handle.cpp, HandleRelease) -- CodeAt. Thiscall,
// no stack arguments.
using ReleaseFn = void NFS_THISCALL(::nfs::attrib::CollectionHandle* self);

// 0x00452940, ours (attrib/attrib.cpp, ArrayGetCount) -- CodeAt. Thiscall,
// no stack arguments; `movzx eax,WORD PTR [ecx+2]`, so the count is sixteen
// bits and every comparison against it is unsigned.

// 0x0066BCC0, ours (car/powertrain/engine_induction.cpp, EngineTuning::Boost).
// The native binding is cdecl6, bare RET. Ordinary C++ callers use a separate
// mutable packet and keep the original wide register-stack answer.

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x008A9390, 1/5252. It is not exact in any width, so it is read from the
// cell the original reads it from rather than written out as a literal.
inline float PerHorsepower() {
    return *reinterpret_cast<const float*>(NFS_AT(sharedFloat0p00019040366));
}

// One rounding to float, forced through memory. Naming the type is not enough
// at -O3: a value the compiler is free to keep on the register stack stays
// eighty bits wide, and the original's `fstp DWORD PTR` does not.
inline float Narrow(long double wide) {
    volatile float slot = static_cast<float>(wide);
    return slot;
}

// The array a bound handle points at. The original reads it back out of the
// handle at every use -- `mov ecx,[esp+0x18]` at 0x0066C019, `[esp+0x1C]` at
// 0x0066C099, `[esp+0x24]` at 0x0066C0C0 and 0x0066C127 -- and all four are
// the same slot, the handle's own +0x08.
inline void* ArrayOf(const ::nfs::attrib::CollectionHandle& handle) {
    return reinterpret_cast<void*>(handle.base);
}

}  // namespace

// 0x0066BFA0. `owner` is the object the two collections hang off; `tunings` is
// handed straight through to the boost curve and may be null.
float PeakHorsepower_66bfa0(void* owner, void* tunings) {
    using ::nfs::attrib::CollectionHandle;

    // 0x0066BFBD..0x0066BFE6. The engine collection.
    CollectionHandle engine;
    {
        void* value = ::nfs::Named<GetValueFn>(&::nfs::attrib::GetValuePtr)(owner, 0xf1f5fbc7u, 0);
        if (value == nullptr) {
            value = ::nfs::Named<DefaultValueFn>(&::nfs::attrib::DefaultValuePtr)(0xcu);
        }
        ::nfs::CodeAt<BindFn>(0x004ab2c0u)(&engine, value, 0u, nullptr);
    }

    // 0x0066BFE7..0x0066C018. The induction collection.
    CollectionHandle induction;
    {
        void* value = ::nfs::Named<GetValueFn>(&::nfs::attrib::GetValuePtr)(owner, 0xc92a0142u, 0);
        if (value == nullptr) {
            value = ::nfs::Named<DefaultValueFn>(&::nfs::attrib::DefaultValuePtr)(0xcu);
        }
        ::nfs::CodeAt<BindFn>(0x0066b970u)(&induction, value, 0u, nullptr);
    }

    // 0x0066C019..0x0066C060. A curve of one point has no sweep to take, and
    // the original answers the zero constant at 0x00890968 without touching
    // anything else. The comparison is unsigned -- the count is sixteen bits.
    if (::nfs::attrib::ArrayGetCount(
        reinterpret_cast<const ::nfs::attrib::Array*>(ArrayOf(engine))) <= 1u) {
        ::nfs::Named<ReleaseFn>(&::nfs::attrib::HandleRelease)(&induction);
        ::nfs::Named<ReleaseFn>(&::nfs::attrib::HandleRelease)(&engine);
        return 0.0f;
    }

    // 0x0066C061..0x0066C09F. The sweep runs from the curve's start at +0x5C
    // to its end at +0x54, in as many steps as the curve has points less one.
    //
    // The original guards the `fild` at 0x0066C08B with the unsigned fix-up at
    // 0x00891214, and it cannot fire: the count is at least two on this path,
    // so the divisor is at least one. It is left out for that reason and no
    // other.
    void* const curve = ArrayOf(engine);
    float cursor = At<float>(curve, 0x5cu);
    float best = 0.0f;

    const int divisor =
        static_cast<int>(::nfs::attrib::ArrayGetCount(
            reinterpret_cast<const ::nfs::attrib::Array*>(curve))) - 1;
    const float step = Narrow((static_cast<long double>(
                                   At<float>(curve, 0x54u)) -
                               At<float>(curve, 0x5cu)) /
                              divisor);

    // 0x0066C0A3..0x0066C13E. The count is asked again before the loop and
    // once more at the foot of every pass, exactly as the original does.
    unsigned index = 0;
    if (::nfs::attrib::ArrayGetCount(
        reinterpret_cast<const ::nfs::attrib::Array*>(ArrayOf(engine))) != 0u) {
        unsigned offset = 8;
        for (;;) {
            void* const array = ArrayOf(engine);

            // 0x0066C0C6..0x0066C0DD. A point past the end of the curve reads
            // as the default, which is zero.
            const float* element;
            if (index < ::nfs::attrib::ArrayGetCount(
                reinterpret_cast<const ::nfs::attrib::Array*>(array))) {
                element = reinterpret_cast<const float*>(
                    static_cast<unsigned char*>(array) + offset);
            } else {
                element = static_cast<const float*>(
                    ::nfs::Named<DefaultValueFn>(&::nfs::attrib::DefaultValuePtr)(4u));
            }

            // 0x0066C0DF..0x0066C10E. Torque at this point, lifted by the
            // boost the blower is making there, turned into horsepower. The
            // whole product stays on the register stack: the original narrows
            // it only where it stores it, below.
            const long double value =
                ((::nfs::car::EngineTuning::Boost({
                      reinterpret_cast<unsigned>(&engine), reinterpret_cast<unsigned>(&induction),
                      std::bit_cast<unsigned>(cursor), 0x3f800000u,
                      reinterpret_cast<unsigned>(tunings), 0}) +
                  1.0L) *
                 *element) *
                cursor * PerHorsepower();

            // 0x0066C110..0x0066C122. `fcom` against the running best, then
            // `test ah,0x41` with `jne`: the mask takes C3 and C0, and the
            // test is against zero rather than against parity, so the branch
            // that stores is the one where both bits are clear -- "greater"
            // and nothing else. An unordered answer sets both and is thrown
            // away with the value, which is what `value > best` does in C++
            // as well. The comparison is made at full width and the store
            // rounds, so the two are written apart.
            if (value > best) {
                best = Narrow(value);
            }

            // 0x0066C123..0x0066C136.
            cursor = Narrow(static_cast<long double>(step) + cursor);
            ++index;
            offset += 4;

            if (index >= ::nfs::attrib::ArrayGetCount(
                reinterpret_cast<const ::nfs::attrib::Array*>(ArrayOf(engine)))) {
                break;
            }
        }
    }

    // 0x0066C142..0x0066C161.
    ::nfs::Named<ReleaseFn>(&::nfs::attrib::HandleRelease)(&induction);
    ::nfs::Named<ReleaseFn>(&::nfs::attrib::HandleRelease)(&engine);
    return best;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0066bfa0, nfs::car::PeakHorsepower_66bfa0);
NFS_DIAGNOSTIC_CODE(0x0066bfa0, nfs::car::PeakHorsepower_66bfa0);
