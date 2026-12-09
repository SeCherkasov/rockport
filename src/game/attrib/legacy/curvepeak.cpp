#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/car/powertrain/engine_drivetrain.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
unsigned NFS_THISCALL ArrayGetCount(const Array* array);
}  // namespace nfs::attrib
namespace nfs::car {
}  // namespace nfs::car



// 0x0066C180 is the sibling of 0x0066C3A0 in `peaksample.cpp`: the same walk
// over the same curve, but weighted by a second source and by an element of
// the array, and with the cursor clamped on the way out.  It is kept in its
// own file because the two share no code -- MSVC wrote both out in full.
//
// 0x0066C180 -- walk a curve's sample points, evaluate 0x0066BCC0 at each one,
// and answer with the largest product; the cursor of the winner goes out
// through the third argument, clamped into the curve's own span.
//
// cdecl, four stack arguments, plain `ret`.  The signature is the one
// `src/game/attrib/legacy/weightedsamples.cpp` already calls this address with, and it
// is confirmed here by the frame: [esp+0x10] at entry is argument zero,
// [esp+0x18] is argument two and [esp+0x28] inside the loop is argument three.
//
// The answer is NARROW and the declaration says so.  The original's last two
// instructions before the epilogue are `fld DWORD PTR [esp+0xC]` at 0x0066C2C1
// -- a four-byte cell -- and the early path answers with `fld DWORD PTR
// ds:0x890968`, the image's own zero.  Nothing is computed into st(0) at the
// return, so `long double` here would promise a width the original never had.
//
// Three of the frame slots hold a float that the original keeps rounding
// through memory, and each of them has to be written as `volatile float` or
// GCC keeps it 80 bits wide on the register stack and the arithmetic drifts:
//
//   the step      `fstp DWORD PTR [esp+0x14]` at 0x0066C1EF
//   the best      `fstp DWORD PTR [esp+0x10]` at 0x0066C259
//   the cursor    `fstp DWORD PTR [esp+0x1C]` at 0x0066C276, every turn
//
// The cursor slot is the incoming argument-zero slot, reused: MSVC keeps the
// source in esi and hands the word back to the frame.  Nothing is read from it
// as an argument afterwards, so there is nothing to preserve.
//
// The out-pointer is written twice as a raw word (`mov [ebp+0x0],ecx` at
// 0x0066C1B2 and `mov [ecx],eax` at 0x0066C261) and read back as a float at
// 0x0066C290.  That is two types at one address, so the word stores go through
// StoreWord; written the obvious way, GCC is free at -O3 to let the float read
// keep what the field held before them.
//
// Both comparisons in the tail are read off the mask and the jump rather than
// off the mnemonic, because the unordered case is not where a plain `<` and `>`
// would put it:
//
//   `test ah,0x5` with `jp` at 0x0066C2A2 falls through only on a strict,
//   ordered less-than -- equal, greater and unordered all take the jump.  That
//   is `value < limit` exactly as C++ writes it.
//   `test ah,0x41` with `jne` at 0x0066C2B5 falls through only on a strict,
//   ordered greater-than.  That is `floor > x`.
//
// The comparison inside the loop is the same 0x41-with-`jne` shape: the sample
// replaces the best only when it is strictly greater and the two are ordered,
// which is what `candidate > best` means in C++ and what a not-a-number must
// not be allowed past.

namespace nfs::attrib {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline T Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}


// The original moves the cursor word with `mov` and never through the
// coprocessor, so the bits travel untouched; a load and a store would quiet a
// signalling not-a-number on the way.
inline float WordAsFloat(unsigned bits) {
    float value;
    __builtin_memcpy(&value, &bits, sizeof value);
    return value;
}

inline unsigned FloatAsWord(float value) {
    unsigned bits;
    __builtin_memcpy(&bits, &value, sizeof bits);
    return bits;
}

}  // namespace

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using ArrayGetCountFn = decltype(::nfs::attrib::ArrayGetCount);

float PeakSample_66c180(void* source, void* subject, float* end,
                        void* context) {
    // The count is taken first, and the array pointer and its first cursor
    // word are read again after it -- the order the original uses at
    // 0x0066C18B..0x0066C196. Both paths out of the test below store the same
    // word, which is why it is read once.
    const unsigned length =
        ::nfs::Named<ArrayGetCountFn>(&::nfs::attrib::ArrayGetCount)(static_cast<Array*>(At<void*>(
            source, 0x08)));
    const unsigned firstCursor =
        At<unsigned>(At<void*>(source, 0x08), 0x5c);
    ::nfs::StoreWord(end, 0, firstCursor);
    if (length <= 1) {
        // The answer on this path is the image's own zero cell.
        return Global<float>(NFS_AT(sharedFloatZero));
    }

    void* array = At<void*>(source, 0x08);
    unsigned cursorBits = At<unsigned>(array, 0x5c);
    volatile float bestSlot = 0.0f;

    // (last - first) / (count - 1), with MSVC's unsigned fixup: a negative
    // count-1 is corrected by the 2^32 cell at 0x00891214 after `fild`.
    const int spans = static_cast<int>(
                          ::nfs::Named<ArrayGetCountFn>(&::nfs::attrib::ArrayGetCount)(
                              static_cast<Array*>(array))) - 1;
    long double divisor = static_cast<long double>(spans);
    if (spans < 0) {
        divisor += Global<float>(NFS_AT(sharedUnsigned32WrapFloat));
    }
    volatile float stepSlot =
        static_cast<long double>(At<float>(array, 0x54) -
                                 At<float>(array, 0x5c)) /
        divisor;
    const float step = stepSlot;

    unsigned count = ::nfs::Named<ArrayGetCountFn>(&::nfs::attrib::ArrayGetCount)(static_cast<Array*>(
        At<void*>(source, 0x08)));
    if (count != 0) {
        unsigned index = 0;
        unsigned offset = 8;
        do {
            // The same element fetch the rest of the attribute code uses: the
            // record when the index is inside, the four-byte default when the
            // array has grown shorter underneath. The count is asked for again
            // on every turn because the original asks for it again.
            void* const walk = At<void*>(source, 0x08);
            void* element;
            if (index < ::nfs::Named<ArrayGetCountFn>(&::nfs::attrib::ArrayGetCount)(
                static_cast<Array*>(walk))) {
                element = static_cast<unsigned char*>(walk) + offset;
            } else {
                element = DefaultValuePtr(4);
            }

            long double candidate = ::nfs::car::EngineTuning::Boost({
                reinterpret_cast<unsigned>(source), reinterpret_cast<unsigned>(subject),
                cursorBits, 0x3f800000u, reinterpret_cast<unsigned>(context), 0});
            candidate += Global<float>(NFS_AT(sharedUnitAndBaseInterface));
            candidate *= At<float>(element, 0x00);

            if (candidate > bestSlot) {
                bestSlot = candidate;
                ::nfs::StoreWord(end, 0, cursorBits);
            }

            volatile float advanced = step + WordAsFloat(cursorBits);
            cursorBits = FloatAsWord(advanced);

            ++index;
            offset += 4;
            count = ::nfs::Named<ArrayGetCountFn>(&::nfs::attrib::ArrayGetCount)(
                static_cast<Array*>(At<void*>(source, 0x08)));
        } while (index < count);
    }

    array = At<void*>(source, 0x08);
    const float limit = At<float>(array, 0x58);
    const float floorValue = WordAsFloat(At<unsigned>(array, 0x5c));

    const float value = At<float>(end, 0);
    const float clamped = (value < limit) ? value : limit;
    At<float>(end, 0) = (floorValue > clamped) ? floorValue : clamped;

    return bestSlot;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x0066c180, nfs::attrib::PeakSample_66c180);
NFS_DIAGNOSTIC_CODE(0x0066c180, nfs::attrib::PeakSample_66c180);
