#include "game/expr/builtin_vectors.h"
#include "game/math/scalar/power.h"
#include "game/containers/sorted_pair_lookup.h"
// 0x005D7FE0 -- run one compiled expression and answer its result word.
// cdecl with a bare `ret` at 0x005D8379, four stack arguments, and the one
// caller in the image is 0x006341F0.
//
// The compiled form is one object: the number of operations at +0x00, the
// number of operand words at +0x04, the operand words themselves from +0x08,
// and the operation bytes packed one apiece straight after them. The two
// streams are walked by separate cursors, which is why only the five
// operations that name an operand advance the word cursor.
//
// Values live in a stack of 128 words held in this frame. They are words, not
// numbers: the operations that copy a value -- the push at 0x005D8039 and the
// choice at 0x005D82CC -- copy it with `mov`, so a signalling NaN comes
// through them as it went in, while everything that computes with a value
// takes it through the coprocessor. That difference is kept here.
//
// Every operation byte is read as `byte - 1` and anything above 0x15 does
// nothing at all, which is the `ja` at 0x005D802C; byte 0 wraps into that same
// refusal. The twenty-two that mean something are:
//
//   0x01  push the next operand word
//   0x02  push what the resolver hands back for the next operand word
//   0x03  add          0x04  subtract     0x05  multiply     0x06  divide
//   0x07  raise to a power, through the runtime's own `_CIpow`
//   0x08  negate       0x09  logical not
//   0x0A  0x005CD020 of the two words   0x0B  0x005CD070 of the two words
//   0x0C  equal        0x0D  equal again -- 0x005D81D3 lays the same two
//         slots down in the same order and jumps into 0x005D81B1
//   0x0E  less         0x0F  less or equal   0x10  greater
//   0x11  greater or equal
//   0x12  choose: the value under the two is the condition
//   0x13  a one-value builtin    0x14  a two-value builtin
//   0x15  a three-value builtin  0x16  a four-value builtin, looked up here
//         rather than through a dispatcher of its own
//
// The polarity of each comparison is read off its own mask and nothing else,
// and the four that appear here do not agree with one another:
//
//   0x005D8148  `test ah,0x44` with `jnp` over `fucompp` against zero. Only
//               "equal" leaves one bit of the mask standing, so only a value
//               that really is zero takes the far branch; a NaN goes with the
//               ordered inequalities. That is a plain `== 0.0f`.
//   0x005D81BD  `test ah,0x44` with `jp` to the zero answer -- a plain `==`,
//               false on a NaN.
//   0x005D8207  `test ah,0x5` with the same `jp`. "less" alone leaves one bit,
//               so "less" answers one and everything else, unordered
//               included, answers zero: a plain `<`.
//   0x005D822A  `test ah,0x41` with that `jp`. "less" and "equal" each leave
//               one bit and "unordered" leaves two, so this is `<=`.
//   0x005D824D  the same mask with `jne`: only "greater" clears it entirely,
//               which is `>`.
//   0x005D827D  `test ah,0x1` with `je` to the one answer. C0 is set by
//               "less" and by "unordered" alike, so this is `>=`.
//   0x005D82BF  the choice. `test ah,0x44` with `jp`, and the branch that
//               takes the pointer it already had is the unordered one: a NaN
//               condition picks the same value a non-zero condition picks.
//               Written as `condition == 0.0f ? second : first`, which is
//               false on a NaN in C++ for the same reason.
//
// Two things are written the way the original has them rather than the way
// they read:
//
//   The answer is taken from the slot ABOVE the top, `mov eax,[esi]` at
//   0x005D836F, and the stack pointer is one past the last value written at
//   every exit -- `8b 06`, not `8b 46 fc`. So what comes back is whatever the
//   stack held one slot up, which for any expression that ever carried two
//   values is the second value of the last pair. It is reproduced as it
//   stands: the array here sees the same sequence of writes, so it holds the
//   same word.
//
//   Operation 0x16 pops four values and hands the deepest of them, and only
//   that one, to the function it finds. The dispatcher 0x005D5C70 over the
//   same vector at 0x0091DE28 pushes one value too, so the shape is the
//   image's and not a misreading of this body.
//
// The lookup itself is the lower_bound at 0x005D4A90 over the fifth of the
// five sorted vectors seeded by 0x005D7B70 -- eight bytes an entry, the hash
// at +0x00 and the function at +0x04 -- and the extra zero word pushed under
// its four arguments is the comparator MSVC passes by value.
//
// The call at 0x005D7FE8 takes no arguments: it is the once-only seeding of
// those vectors, guarded by its own flag at 0x0091DD98.

#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/expr/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::expr {
namespace {

template <class T>
inline const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

template <class T>
inline T Global(unsigned address) {
    return *reinterpret_cast<const T*>(address);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

inline unsigned Bits(float value) {
    unsigned word;
    __builtin_memcpy(&word, &value, sizeof word);
    return word;
}

inline float Value(unsigned word) {
    float value;
    __builtin_memcpy(&value, &word, sizeof value);
    return value;
}

// Every `fstp DWORD PTR [esi]` in the body is a rounding, and a float-typed
// name does not round a value GCC is holding in the register stack.
inline unsigned Narrow(long double value) {
    volatile float slot = static_cast<float>(value);
    const float rounded = slot;
    return Bits(rounded);
}

// The two constants the body loads for its own answers.
constexpr auto kZero = NFS_DATA_LOCATION(sharedFloatZero);
constexpr auto kOne = NFS_DATA_LOCATION(sharedUnitAndBaseInterface);

// The resolver the caller hands over. Nothing is ever put in the second slot.
using ResolveFn = unsigned(unsigned, unsigned, void*, void*);

// The leaves this body reaches, all cdecl with a bare `ret`.
using PairFn = unsigned(unsigned, unsigned);
using CallOneFn = unsigned(unsigned, unsigned);
using CallTwoFn = unsigned(unsigned, unsigned, unsigned);
using CallThreeFn = unsigned(unsigned, unsigned, unsigned, unsigned);
using HandlerFn = unsigned(unsigned);

// 0x005D4A90: lower_bound over eight-byte entries by the word at +0x00. The
// answer is written through the first argument and the last one is the
// comparator MSVC passes by value.


constexpr unsigned kSeedBuiltins = 0x005d7b70;
constexpr unsigned kPairA = 0x005cd020;
constexpr unsigned kPairB = 0x005cd070;
constexpr unsigned kCallOne = 0x005d5bb0;
constexpr unsigned kCallTwo = 0x005d5bf0;
constexpr unsigned kCallThree = 0x005d5c30;

}  // namespace

unsigned Evaluate_5d7fe0(const void* program, ResolveFn* resolve, void* owner,
                         void* context) {
    CodeAt<void()>(kSeedBuiltins)();

    const unsigned operations = At<unsigned>(program, 0x0);
    const unsigned operands = At<unsigned>(program, 0x4);
    const unsigned* stream =
        reinterpret_cast<const unsigned*>(
            static_cast<const unsigned char*>(program) + 8);
    const unsigned char* cursor =
        reinterpret_cast<const unsigned char*>(stream + operands);

    // The region the original keeps at [esp+0x28] is 128 words. It carries one
    // more here only so that the read one past the top stays defined. The
    // barrier is what makes the read of a slot nothing has written yet -- the
    // very thing the original does on an empty program -- opaque to the
    // optimiser, which otherwise both warns about it and is free to fold it.
    unsigned storage[129];
    unsigned* const values = ::nfs::Opaque(&storage[0]);
    int top = 0;

    if (operations == 0) {
        return values[top];
    }

    unsigned left = operations;
    do {
        const unsigned opcode = *cursor;
        ++cursor;
        switch (opcode) {
            case 0x01: {
                values[top] = *stream;
                ++top;
                ++stream;
                break;
            }
            case 0x02: {
                const unsigned word = *stream;
                ++stream;
                values[top] = resolve(word, 0, owner, context);
                ++top;
                break;
            }
            case 0x03: {
                const float second = Value(values[top - 1]);
                const float first = Value(values[top - 2]);
                top -= 2;
                values[top] = Narrow(static_cast<long double>(second) + first);
                ++top;
                break;
            }
            case 0x04: {
                const float second = Value(values[top - 1]);
                const float first = Value(values[top - 2]);
                top -= 2;
                values[top] = Narrow(static_cast<long double>(first) - second);
                ++top;
                break;
            }
            case 0x05: {
                const float second = Value(values[top - 1]);
                const float first = Value(values[top - 2]);
                top -= 2;
                values[top] = Narrow(static_cast<long double>(second) * first);
                ++top;
                break;
            }
            case 0x06: {
                const float second = Value(values[top - 1]);
                const float first = Value(values[top - 2]);
                top -= 2;
                values[top] = Narrow(static_cast<long double>(first) / second);
                ++top;
                break;
            }
            case 0x07: {
                const float second = Value(values[top - 1]);
                const float first = Value(values[top - 2]);
                top -= 2;
                values[top] = Narrow(math::PowerOfFloats(first, second));
                ++top;
                break;
            }
            case 0x08: {
                const float only = Value(values[top - 1]);
                top -= 1;
                values[top] = Narrow(-static_cast<long double>(only));
                ++top;
                break;
            }
            case 0x09: {
                const float only = Value(values[top - 1]);
                top -= 1;
                values[top] =
                    Bits(only == Constant(NFS_LOCATION_ADDRESS(kZero)) ? Constant(NFS_LOCATION_ADDRESS(kOne))
                                                 : Constant(NFS_LOCATION_ADDRESS(kZero)));
                ++top;
                break;
            }
            case 0x0a: {
                const unsigned second = values[top - 1];
                const unsigned first = values[top - 2];
                top -= 2;
                values[top] = CodeAt<PairFn>(kPairA)(first, second);
                ++top;
                break;
            }
            case 0x0b: {
                const unsigned second = values[top - 1];
                const unsigned first = values[top - 2];
                top -= 2;
                values[top] = CodeAt<PairFn>(kPairB)(first, second);
                ++top;
                break;
            }
            case 0x0c:
            case 0x0d: {
                const float second = Value(values[top - 1]);
                const float first = Value(values[top - 2]);
                top -= 2;
                values[top] =
                    Bits(first == second ? Constant(NFS_LOCATION_ADDRESS(kOne)) : Constant(NFS_LOCATION_ADDRESS(kZero)));
                ++top;
                break;
            }
            case 0x0e: {
                const float second = Value(values[top - 1]);
                const float first = Value(values[top - 2]);
                top -= 2;
                values[top] =
                    Bits(first < second ? Constant(NFS_LOCATION_ADDRESS(kOne)) : Constant(NFS_LOCATION_ADDRESS(kZero)));
                ++top;
                break;
            }
            case 0x0f: {
                const float second = Value(values[top - 1]);
                const float first = Value(values[top - 2]);
                top -= 2;
                values[top] =
                    Bits(first <= second ? Constant(NFS_LOCATION_ADDRESS(kOne)) : Constant(NFS_LOCATION_ADDRESS(kZero)));
                ++top;
                break;
            }
            case 0x10: {
                const float second = Value(values[top - 1]);
                const float first = Value(values[top - 2]);
                top -= 2;
                values[top] =
                    Bits(first > second ? Constant(NFS_LOCATION_ADDRESS(kOne)) : Constant(NFS_LOCATION_ADDRESS(kZero)));
                ++top;
                break;
            }
            case 0x11: {
                const float second = Value(values[top - 1]);
                const float first = Value(values[top - 2]);
                top -= 2;
                values[top] =
                    Bits(first >= second ? Constant(NFS_LOCATION_ADDRESS(kOne)) : Constant(NFS_LOCATION_ADDRESS(kZero)));
                ++top;
                break;
            }
            case 0x12: {
                const unsigned second = values[top - 1];
                const unsigned first = values[top - 2];
                const float condition = Value(values[top - 3]);
                top -= 3;
                values[top] = condition == Constant(NFS_LOCATION_ADDRESS(kZero)) ? second : first;
                ++top;
                break;
            }
            case 0x13: {
                const unsigned only = values[top - 1];
                top -= 1;
                const unsigned name = *stream;
                ++stream;
                values[top] = CodeAt<CallOneFn>(kCallOne)(name, only);
                ++top;
                break;
            }
            case 0x14: {
                const unsigned second = values[top - 1];
                const unsigned first = values[top - 2];
                top -= 2;
                const unsigned name = *stream;
                ++stream;
                values[top] = CodeAt<CallTwoFn>(kCallTwo)(name, first, second);
                ++top;
                break;
            }
            case 0x15: {
                const unsigned third = values[top - 1];
                const unsigned second = values[top - 2];
                const unsigned first = values[top - 3];
                top -= 3;
                const unsigned name = *stream;
                ++stream;
                values[top] =
                    CodeAt<CallThreeFn>(kCallThree)(name, first, second, third);
                ++top;
                break;
            }
            case 0x16: {
                const unsigned first = values[top - 4];
                top -= 4;
                unsigned name = *stream;
                ++stream;
                const void* found = nullptr;
                const auto& table = BuiltinVectors::ForArity(4);
                ::nfs::containers::SortedPairLookup::LowerBoundTo(&found, table.begin, table.end, &name);
                values[top] = At<HandlerFn*>(found, 0x4)(first);
                ++top;
                break;
            }
            default:
                break;
        }
        --left;
    } while (left != 0);

    return values[top];
}

}  // namespace nfs::expr

NFS_BIND_CODE(0x005d7fe0, nfs::expr::Evaluate_5d7fe0);
NFS_DIAGNOSTIC_CODE(0x005d7fe0, nfs::expr::Evaluate_5d7fe0);
