#include "game/protect/value.h"
#include "core/original_data/location.h"
#include "game/protect/original_data/objects.h"
#include "game/protect/original_data/operator_storage.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/protect/mixblock.h"
#include "game/frontend/original_data/objects.h"
#include "game/runtime/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::protect {
unsigned Check_5ac310([[maybe_unused]] unsigned kind, unsigned code, unsigned left, unsigned right, unsigned value);
}  // namespace nfs::protect



// Arithmetic on protected integers, and the hook that can stand in for it.
//
// A protected integer is never held in the clear (protect/value.h). Every
// operation on a pair of them therefore has the same five steps: fetch the key
// block, decode both operands, do the arithmetic on the clear values, hand the
// answer to a shared checker, and encode the answer again. The thirty
// functions here are that sequence, written out once per module and per
// operator by a compiler that inlined nothing.
//
// The arithmetic itself is not here. Each of the thirty calls a leaf of seven
// to eighteen bytes that does one thing — multiply, add, exclusive or,
// compare, or simply return one of its two arguments — and those leaves are
// still the original's. The call to them sets ecx to a byte on the stack that
// none of them reads: they are stdcall leaves that touch only their two stack
// arguments. The byte is written here anyway, because the original writes it.
//
// Three branches separate the four shapes. Each is spelled out in every one of
// the thirty and then made unreachable by the two instructions in front of the
// test — `xor reg,reg` before a `je` can only go one way — except in the one
// shape that turns it on with `mov reg,1` instead. That is what a compiler
// emits for a template body whose conditions are constants, and the four
// shapes are the four instantiations. They are named for what the live branch
// does, below.
//
// Seven of the thirty work on sixteen-bit values. They differ only in that the
// leaf is handed the low half of each operand and its answer is sign-extended
// before anything else looks at it; the checker still gets the full dwords.
//
// The dead stores to eax at both ends of every one of them are the same
// watermark protect/value.h describes, and are not reproduced.

namespace nfs::protect {
namespace {

// The checker every one of the thirty calls with the same five arguments:
// a number that names the operator's module, a number that names the
// operator, both clear operands, and the answer. It gives the answer straight
// back and is a no-op unless the second number is 0x16 — the shape that clears
// a key below — in which case it dispatches on the first operand. It is one
// function for all thirty and it is not ours.
using CheckFn = unsigned(unsigned kind, unsigned code, unsigned left,
                         unsigned right, unsigned value);

}  // namespace

// The two widths. The traits below inherit one of them for the type of the
// arithmetic leaf and for what the second operand becomes when it is taken as
// the answer whole.
struct Word32 {
    using OpFn = int NFS_THISCALL(void* sink, unsigned left, unsigned right);
    static unsigned Widen(unsigned value) { return value; }
};

struct Word16 {
    using OpFn = short NFS_THISCALL(void* sink, unsigned short left,
                                    unsigned short right);
    static unsigned Widen(unsigned value) {
        return static_cast<unsigned>(
            static_cast<int>(static_cast<short>(value)));
    }
};

// The four shapes, named for the branch each one leaves live.
struct Plain {
    static constexpr bool kClearsKey = false;
    static constexpr bool kSecondWins = false;
    static constexpr bool kFirstWins = false;
};

// The answer is thrown away and the second operand is encoded in its place,
// still mangled as it arrived. This is assignment.
struct SecondWins {
    static constexpr bool kClearsKey = false;
    static constexpr bool kSecondWins = true;
    static constexpr bool kFirstWins = false;
};

// The answer is thrown away and the first operand is returned already
// mangled, which is what it was. Nothing is encoded.
struct FirstWins {
    static constexpr bool kClearsKey = false;
    static constexpr bool kSecondWins = false;
    static constexpr bool kFirstWins = true;
};

// A first operand of one zeroes the first multiplier of the key block, which
// makes every later encode collapse. The four that do this are also the four
// the checker dispatches on.
struct ClearsKey {
    static constexpr bool kClearsKey = true;
    static constexpr bool kSecondWins = false;
    static constexpr bool kFirstWins = false;
};

// Each protected operator family borrows its own block of codec keys. The
// suffix identifies the original provider; the data offsets are distinct
// even for operators that share the same width and algorithm.
struct Mod5783e0 {
    __attribute__((noipa, no_icf))
    static Keys* KeyBlock() {
        return reinterpret_cast<Keys*>(NFS_AT(data_008FBA14, 0xc0));
    }
};
struct Mod5dff70 {
    __attribute__((noipa, no_icf))
    static Keys* KeyBlock() {
        return reinterpret_cast<Keys*>(NFS_AT(data_008FBEA0, 0xc0));
    }
};
struct Mod655bb0 {
    __attribute__((noipa, no_icf))
    static Keys* KeyBlock() {
        return &regionOperatorStorage.regionKeys;
    }
};
struct Mod655bd0 {
    __attribute__((noipa, no_icf))
    static Keys* KeyBlock() {
        return reinterpret_cast<Keys*>(NFS_AT(data_008FB890, 0xc0));
    }
};
struct Mod6cc790 {
    __attribute__((noipa, no_icf))
    static Keys* KeyBlock() {
        return reinterpret_cast<Keys*>(NFS_AT(data_008FB644, 0x188));
    }
};
struct Mod6cc7b0 {
    __attribute__((noipa, no_icf))
    static Keys* KeyBlock() {
        return &regionOperatorStorage.gameplayKeys;
    }
};
struct Mod6cce70 {
    __attribute__((noipa, no_icf))
    static Keys* KeyBlock() {
        return reinterpret_cast<Keys*>(NFS_AT(data_008FC024, 0x244));
    }
};

// The pair of transforms, where they are ours. Fifty-six of the fifty-eight
// copies are; the two that are not are named in the traits that need them.
// The codec every shape below reaches through. Four of these structs used to
// override one half of it and go to the original by address instead, because
// the copy that half named was not ours yet; protect/value.cpp has since
// registered all sixty copies, and an OriginalAt on any of them would come
// straight back here. They go through the name now, like the rest.
using DecodeFn = decltype(::nfs::protect::Decode);
using EncodeFn = decltype(::nfs::protect::Encode);

// Through the address rather than by name: the original makes a plain `call`
// here, and every one of the thirty shapes reaches its own pair. The two
// addresses stand in the traits because they are what tells the shapes apart.
template <unsigned Decoder, unsigned Encoder>
struct Codec {
    static unsigned Decode(const Keys* keys, unsigned value) {
        return CodeAt<DecodeFn>(Decoder)(keys, value);
    }
    static unsigned Encode(const Keys* keys, unsigned value) {
        return CodeAt<EncodeFn>(Encoder)(keys, value);
    }
};

// Thirty-two bits. The plain shape: decode, operate, encode.
// 0x005AC420
struct P_5ac420 : Word32, Mod5783e0, Codec<0x00578650u, 0x005784d0u>, Plain {
    static constexpr unsigned kOp = 0x005784c0u;
    static constexpr unsigned kKind = 5u;
    static constexpr unsigned kCode = 0x4u;
};
// 0x005F85A0
struct P_5f85a0 : Word32, Mod5dff70, Codec<0x005e0690u, 0x005e0510u>, Plain {
    static constexpr unsigned kOp = 0x005e0500u;
    static constexpr unsigned kKind = 6u;
    static constexpr unsigned kCode = 0x4u;
};
// 0x005F8690
struct P_5f8690 : Word32, Mod5dff70, Codec<0x005e0a60u, 0x005e08e0u>, Plain {
    static constexpr unsigned kOp = 0x005e08c0u;
    static constexpr unsigned kKind = 6u;
    static constexpr unsigned kCode = 0x10u;
};
// 0x005F89A0
struct P_5f89a0 : Word32, Mod5dff70, Codec<0x005e13c0u, 0x005e1240u>, Plain {
    static constexpr unsigned kOp = 0x005e1230u;
    static constexpr unsigned kKind = 6u;
    static constexpr unsigned kCode = 0x2u;
};
// 0x00665840
struct P_665840 : Word32, Mod655bb0, Codec<0x00655f30u, 0x00655db0u>, Plain {
    static constexpr unsigned kOp = 0x00655d90u;
    static constexpr unsigned kKind = 5u;
    static constexpr unsigned kCode = 0x10u;
};
// 0x00665930
struct P_665930 : Word32, Mod655bd0, Codec<0x00656250u, 0x006560d0u>, Plain {
    static constexpr unsigned kOp = 0x006560b0u;
    static constexpr unsigned kKind = 5u;
    static constexpr unsigned kCode = 0x10u;
};
// 0x00665C00
struct P_665c00 : Word32, Mod655bb0, Codec<0x00656c10u, 0x00656a90u>, Plain {
    static constexpr unsigned kOp = 0x00656a80u;
    static constexpr unsigned kKind = 5u;
    static constexpr unsigned kCode = 0x2u;
};
// 0x00665DE0
struct P_665de0 : Word32, Mod655bd0, Codec<0x00657230u, 0x006570b0u>, Plain {
    static constexpr unsigned kOp = 0x006570a0u;
    static constexpr unsigned kKind = 5u;
    static constexpr unsigned kCode = 0x2u;
};
// 0x006E57E0
struct P_6e57e0 : Word32, Mod6cc7b0, Codec<0x006ccce0u, 0x006ccb60u>, Plain {
    static constexpr unsigned kOp = 0x006ccb50u;
    static constexpr unsigned kKind = 6u;
    static constexpr unsigned kCode = 0x4u;
};
// 0x006E5E90
struct P_6e5e90 : Word32, Mod6cce70, Codec<0x006ce350u, 0x006ce1d0u>, Plain {
    static constexpr unsigned kOp = 0x006ce1c0u;
    static constexpr unsigned kKind = 6u;
    static constexpr unsigned kCode = 0x2u;
};
// 0x007C2F20
struct P_7c2f20 : Word32, Mod655bb0, Codec<0x007a8130u, 0x007a7fb0u>, Plain {
    static constexpr unsigned kOp = 0x007a7fa0u;
    static constexpr unsigned kKind = 5u;
    static constexpr unsigned kCode = 0x4u;
};
// 0x007C3010
struct P_7c3010 : Word32, Mod655bb0, Codec<0x007a8450u, 0x007a82d0u>, Plain {
    static constexpr unsigned kOp = 0x007a82b0u;
    static constexpr unsigned kKind = 5u;
    static constexpr unsigned kCode = 0xeu;
};

// Thirty-two bits. Assignment: the answer is discarded for the second operand.
// 0x005AC510
struct P_5ac510 : Word32, Mod5783e0, Codec<0x005789a0u, 0x00578820u>,
                  SecondWins {
    static constexpr unsigned kOp = 0x00578810u;
    static constexpr unsigned kKind = 5u;
    static constexpr unsigned kCode = 0x1u;
};
// 0x005F8870
struct P_5f8870 : Word32, Mod5dff70, Codec<0x005e1080u, 0x005e0f00u>,
                  SecondWins {
    static constexpr unsigned kOp = 0x005e0ef0u;
    static constexpr unsigned kKind = 6u;
    static constexpr unsigned kCode = 0x1u;
};
// 0x00665A20
struct P_665a20 : Word32, Mod655bb0, Codec<0x006565b0u, 0x00656430u>,
                  SecondWins {
    static constexpr unsigned kOp = 0x00656420u;
    static constexpr unsigned kKind = 5u;
    static constexpr unsigned kCode = 0x1u;
};
// 0x00665B10
struct P_665b10 : Word32, Mod655bd0, Codec<0x006568c0u, 0x00656740u>,
                  SecondWins {
    static constexpr unsigned kOp = 0x00656730u;
    static constexpr unsigned kKind = 5u;
    static constexpr unsigned kCode = 0x1u;
};
// 0x006E5AC0
struct P_6e5ac0 : Word32, Mod6cce70, Codec<0x006cd680u, 0x006cd500u>,
                  SecondWins {
    static constexpr unsigned kOp = 0x006cd4f0u;
    static constexpr unsigned kKind = 6u;
    static constexpr unsigned kCode = 0x1u;
};
// 0x006E5CA0
struct P_6e5ca0 : Word32, Mod6cc7b0, Codec<0x006cdca0u, 0x006cdb20u>,
                  SecondWins {
    static constexpr unsigned kOp = 0x006cdb10u;
    static constexpr unsigned kKind = 6u;
    static constexpr unsigned kCode = 0x1u;
};
// 0x007C31F0
struct P_7c31f0 : Word32, Mod655bb0, Codec<0x007a8a90u, 0x007a8910u>,
                  SecondWins {
    static constexpr unsigned kOp = 0x007a8900u;
    static constexpr unsigned kKind = 6u;
    static constexpr unsigned kCode = 0x1u;
};

// Thirty-two bits. The first operand is given back untouched; nothing is
// encoded.
// 0x005AC600
struct P_5ac600 : Word32, Mod5783e0, Codec<0x00578de0u, 0x00578c60u>,
                  FirstWins {
    static constexpr unsigned kOp = 0x00578c50u;
    static constexpr unsigned kKind = 5u;
    static constexpr unsigned kCode = 0xdu;
};
// 0x00665CF0
struct P_665cf0 : Word32, Mod655bb0, Codec<0x00656f20u, 0x00656da0u>,
                  FirstWins {
    static constexpr unsigned kOp = 0x00656d90u;
    static constexpr unsigned kKind = 5u;
    static constexpr unsigned kCode = 0xdu;
};
// 0x00665ED0
struct P_665ed0 : Word32, Mod655bd0, Codec<0x00657540u, 0x006573c0u>,
                  FirstWins {
    static constexpr unsigned kOp = 0x006573b0u;
    static constexpr unsigned kKind = 5u;
    static constexpr unsigned kCode = 0xdu;
};
// 0x006E5F80
struct P_6e5f80 : Word32, Mod6cc7b0, Codec<0x006ce660u, 0x006ce4e0u>,
                  FirstWins {
    static constexpr unsigned kOp = 0x006ce4d0u;
    static constexpr unsigned kKind = 6u;
    static constexpr unsigned kCode = 0xdu;
};

// Thirty-two bits. The shape the checker dispatches on, and the one that
// can clear a key.
// 0x005F8780
struct P_5f8780 : Word32, Mod5dff70, Codec<0x005e0d70u, 0x005e0bf0u>,
                  ClearsKey {
    static constexpr unsigned kOp = 0x005e0be0u;
    static constexpr unsigned kKind = 6u;
    static constexpr unsigned kCode = 0x16u;
};
// 0x006E59D0
struct P_6e59d0 : Word32, Mod6cce70, Codec<0x006cd370u, 0x006cd1f0u>,
                  ClearsKey {
    static constexpr unsigned kOp = 0x006cd1e0u;
    static constexpr unsigned kKind = 6u;
    static constexpr unsigned kCode = 0x16u;
};
// 0x006E5BB0
struct P_6e5bb0 : Word32, Mod6cc7b0, Codec<0x006cd990u, 0x006cd810u>,
                  ClearsKey {
    static constexpr unsigned kOp = 0x006cd800u;
    static constexpr unsigned kKind = 6u;
    static constexpr unsigned kCode = 0x16u;
};
// 0x007C3100
struct P_7c3100 : Word32, Mod655bb0, Codec<0x007a8770u, 0x007a85f0u>,
                  ClearsKey {
    static constexpr unsigned kOp = 0x007a85e0u;
    static constexpr unsigned kKind = 5u;
    static constexpr unsigned kCode = 0x16u;
};

// Sixteen bits. The plain shape: decode, operate, encode.
// 0x006E56E0
struct P_6e56e0 : Word16, Mod6cc790, Codec<0x006cc9d0u, 0x006cc850u>, Plain {
    static constexpr unsigned kOp = 0x006cc830u;
    static constexpr unsigned kKind = 3u;
    static constexpr unsigned kCode = 0x12u;
};

// Sixteen bits. Assignment: the answer is discarded for the second operand.
// 0x006E58D0
struct P_6e58d0 : Word16, Mod6cc790, Codec<0x006cd060u, 0x006ccee0u>,
                  SecondWins {
    static constexpr unsigned kOp = 0x006cced0u;
    static constexpr unsigned kKind = 3u;
    static constexpr unsigned kCode = 0x1u;
};

// Sixteen bits. The first operand is given back untouched; nothing is
// encoded.
// 0x006E5D90
struct P_6e5d90 : Word16, Mod6cc790, Codec<0x006ce040u, 0x006cdec0u>,
                  FirstWins {
    static constexpr unsigned kOp = 0x006cdeb0u;
    static constexpr unsigned kKind = 3u;
    static constexpr unsigned kCode = 0xdu;
};

template <class T>
unsigned Apply(unsigned first, unsigned second) {
    unsigned result = 0;
    Keys* const keys = T::KeyBlock();
    const unsigned left = T::Decode(keys, first);
    const unsigned right = T::Decode(keys, second);

    // The byte the arithmetic leaf is handed in ecx and never reads.
    unsigned char sink = 0;
    unsigned value = static_cast<unsigned>(
        CodeAt<typename T::OpFn>(T::kOp)(&sink, left, right));
    value = ::nfs::Named<CheckFn>(&::nfs::protect::Check_5ac310)(T::kKind, T::kCode, left, right,
                                            value);

    if (T::kClearsKey && left == 1) {
        keys->mul_18 = 0;
    }
    if (T::kSecondWins) {
        value = T::Widen(second);
    }
    if (T::kFirstWins) {
        result = left;
    } else {
        result = T::Encode(keys, value);
    }
    return result;
}

// The hook in front of each of the thirty.
//
// Each module has two hook pointers. If either is set, the operation is not
// performed at all: the two operands are folded into
// a thirty-two byte block (protect/mixblock.h) and the first pointer is called
// with two more values out of the same module's .data and the address of that
// block. If both are clear — which is what a retail run does, nothing ever
// writes them — the operator below runs and its answer is returned.
//
// The block address is passed as a sign-extended pair: the original does `cdq`
// and pushes edx before eax, which is a sixty-four bit argument built out of a
// pointer. That is written here as it is spelled there. The high half is
// always zero on a Win32 stack.
//
// The test reads the second pointer only when the first is clear, and then
// calls the first anyway. Setting the second alone therefore jumps to zero.
// That is what the original does and it is left alone: nothing sets either.
using HookFn = unsigned(unsigned first, unsigned second, long long block);

template <class Callback, class Gate, class Left, class Right>
struct HookLocations {
    Callback callback;
    Gate gate;
    Left left;
    Right right;
};

// The inputs are read independently. Some right arguments are also the
// first word of another object, so name each location rather than requiring
// the linker to place it immediately after its partner.
constexpr HookLocations kHooks_008FB804{
    NFS_COPY_LOCATION(data_008FB804), NFS_COPY_LOCATION(data_008FB808),
    NFS_COPY_LOCATION(data_008FB88C), NFS_COPY_LOCATION(data_008FB890),
};
constexpr HookLocations kHooks_008FB988{
    NFS_COPY_LOCATION(data_008FB988), NFS_COPY_LOCATION(data_008FB98C),
    NFS_COPY_LOCATION(data_008FBA10), NFS_COPY_LOCATION(data_008FBA14),
};
constexpr HookLocations kHooks_008FBB0C{
    NFS_COPY_LOCATION(data_008FBB0C), NFS_COPY_LOCATION(data_008FBB10),
    NFS_COPY_LOCATION(data_008FBB94), NFS_COPY_LOCATION(data_008FBB98),
};
constexpr HookLocations kRegionHooks{
    NFS_COPY_LOCATION(data_008FBC8C, 0x4), NFS_COPY_LOCATION(data_008FBC94),
    NFS_COPY_LOCATION(data_008FBD18), NFS_COPY_LOCATION(data_008FBD1C),
};
constexpr HookLocations kHooks_008FBE14{
    NFS_COPY_LOCATION(data_008FBE14), NFS_COPY_LOCATION(data_008FBE18),
    NFS_COPY_LOCATION(data_008FBE9C), NFS_COPY_LOCATION(data_008FBEA0),
};
constexpr HookLocations kHooks_008FBF98{
    NFS_COPY_LOCATION(data_008FBF98), NFS_COPY_LOCATION(data_008FBF9C),
    NFS_COPY_LOCATION(data_008FC020), NFS_COPY_LOCATION(data_008FC024),
};
constexpr HookLocations kHooks_008FC2A0{
    NFS_COPY_LOCATION(data_008FC2A0), NFS_COPY_LOCATION(data_008FC2A4),
    NFS_COPY_LOCATION(data_008FC328), NFS_COPY_LOCATION(data_008FC32C),
};

template <class T>
unsigned ApplyHooked(unsigned first, unsigned second) {
    HookFn* const hook = *reinterpret_cast<HookFn**>(T::kHooks.callback.Address());
    if (hook == nullptr &&
        *reinterpret_cast<void**>(T::kHooks.gate.Address()) == nullptr) {
        return T::Fallback(first, second);
    }

    const unsigned right = *reinterpret_cast<unsigned*>(T::kHooks.right.Address());
    const unsigned left = *reinterpret_cast<unsigned*>(T::kHooks.left.Address());

    protect::MixBlock block;
    T::Mix(&block, &first, &second);
    return hook(left, right,
                static_cast<long long>(reinterpret_cast<int>(&block)));
}

// 0x005AC6F0
struct W_5ac6f0 {
    static constexpr auto kHooks = kHooks_008FBB0C;
    static void Mix(protect::MixBlock* block, const unsigned* first,
                    const unsigned* second) {
        protect::MixConstruct<protect::M_59c6e0>(block, first, second);
    }
    static unsigned Fallback(unsigned first, unsigned second) {
        return Apply<P_5ac420>(first, second);
    }
};
// 0x005AC760
struct W_5ac760 {
    static constexpr auto kHooks = kHooks_008FBB0C;
    static void Mix(protect::MixBlock* block, const unsigned* first,
                    const unsigned* second) {
        protect::MixConstruct<protect::M_59c790>(block, first, second);
    }
    static unsigned Fallback(unsigned first, unsigned second) {
        return Apply<P_5ac510>(first, second);
    }
};
// 0x005AC7D0
struct W_5ac7d0 {
    static constexpr auto kHooks = kHooks_008FBB0C;
    static void Mix(protect::MixBlock* block, const unsigned* first,
                    const unsigned* second) {
        protect::MixConstruct<protect::M_59c840>(block, first, second);
    }
    static unsigned Fallback(unsigned first, unsigned second) {
        return Apply<P_5ac600>(first, second);
    }
};
// 0x005F8CE0
struct W_5f8ce0 {
    static constexpr auto kHooks = kHooks_008FBF98;
    static void Mix(protect::MixBlock* block, const unsigned* first,
                    const unsigned* second) {
        protect::MixConstruct<protect::M_5ec970>(block, first, second);
    }
    static unsigned Fallback(unsigned first, unsigned second) {
        return Apply<P_5f85a0>(first, second);
    }
};
// 0x005F8D50
struct W_5f8d50 {
    static constexpr auto kHooks = kHooks_008FBF98;
    static void Mix(protect::MixBlock* block, const unsigned* first,
                    const unsigned* second) {
        protect::MixConstruct<protect::M_5eca20>(block, first, second);
    }
    static unsigned Fallback(unsigned first, unsigned second) {
        return Apply<P_5f8690>(first, second);
    }
};
// 0x005F8DC0
struct W_5f8dc0 {
    static constexpr auto kHooks = kHooks_008FBF98;
    static void Mix(protect::MixBlock* block, const unsigned* first,
                    const unsigned* second) {
        protect::MixConstruct<protect::M_5ecad0>(block, first, second);
    }
    static unsigned Fallback(unsigned first, unsigned second) {
        return Apply<P_5f8780>(first, second);
    }
};
// 0x005F8E30
struct W_5f8e30 {
    static constexpr auto kHooks = kHooks_008FBF98;
    static void Mix(protect::MixBlock* block, const unsigned* first,
                    const unsigned* second) {
        protect::MixConstruct<protect::M_5ecb80>(block, first, second);
    }
    static unsigned Fallback(unsigned first, unsigned second) {
        return Apply<P_5f8870>(first, second);
    }
};
// 0x005F8EA0
struct W_5f8ea0 {
    static constexpr auto kHooks = kHooks_008FBF98;
    static void Mix(protect::MixBlock* block, const unsigned* first,
                    const unsigned* second) {
        protect::MixConstruct<protect::M_5ecc30>(block, first, second);
    }
    static unsigned Fallback(unsigned first, unsigned second) {
        return Apply<P_5f89a0>(first, second);
    }
};
// 0x006661D0
struct W_6661d0 {
    static constexpr auto kHooks = kRegionHooks;
    static void Mix(protect::MixBlock* block, const unsigned* first,
                    const unsigned* second) {
        protect::MixConstruct<protect::M_65ef50>(block, first, second);
    }
    static unsigned Fallback(unsigned first, unsigned second) {
        return Apply<P_665840>(first, second);
    }
};
// 0x00666240
struct W_666240 {
    static constexpr auto kHooks = kHooks_008FB988;
    static void Mix(protect::MixBlock* block, const unsigned* first,
                    const unsigned* second) {
        protect::MixConstruct<protect::M_65f000>(block, first, second);
    }
    static unsigned Fallback(unsigned first, unsigned second) {
        return Apply<P_665930>(first, second);
    }
};
// 0x006662B0
struct W_6662b0 {
    static constexpr auto kHooks = kRegionHooks;
    static void Mix(protect::MixBlock* block, const unsigned* first,
                    const unsigned* second) {
        protect::MixConstruct<protect::M_65f0b0>(block, first, second);
    }
    static unsigned Fallback(unsigned first, unsigned second) {
        return Apply<P_665a20>(first, second);
    }
};
// 0x00666320
struct W_666320 {
    static constexpr auto kHooks = kHooks_008FB988;
    static void Mix(protect::MixBlock* block, const unsigned* first,
                    const unsigned* second) {
        protect::MixConstruct<protect::M_65f160>(block, first, second);
    }
    static unsigned Fallback(unsigned first, unsigned second) {
        return Apply<P_665b10>(first, second);
    }
};
// 0x00666390
struct W_666390 {
    static constexpr auto kHooks = kRegionHooks;
    static void Mix(protect::MixBlock* block, const unsigned* first,
                    const unsigned* second) {
        protect::MixConstruct<protect::M_65f210>(block, first, second);
    }
    static unsigned Fallback(unsigned first, unsigned second) {
        return Apply<P_665c00>(first, second);
    }
};
// 0x00666400
struct W_666400 {
    static constexpr auto kHooks = kRegionHooks;
    static void Mix(protect::MixBlock* block, const unsigned* first,
                    const unsigned* second) {
        protect::MixConstruct<protect::M_65f2c0>(block, first, second);
    }
    static unsigned Fallback(unsigned first, unsigned second) {
        return Apply<P_665cf0>(first, second);
    }
};
// 0x00666470
struct W_666470 {
    static constexpr auto kHooks = kHooks_008FB988;
    static void Mix(protect::MixBlock* block, const unsigned* first,
                    const unsigned* second) {
        protect::MixConstruct<protect::M_65f370>(block, first, second);
    }
    static unsigned Fallback(unsigned first, unsigned second) {
        return Apply<P_665de0>(first, second);
    }
};
// 0x006664E0
struct W_6664e0 {
    static constexpr auto kHooks = kHooks_008FB988;
    static void Mix(protect::MixBlock* block, const unsigned* first,
                    const unsigned* second) {
        protect::MixConstruct<protect::M_65f420>(block, first, second);
    }
    static unsigned Fallback(unsigned first, unsigned second) {
        return Apply<P_665ed0>(first, second);
    }
};
// 0x006E6070
struct W_6e6070 {
    static constexpr auto kHooks = kHooks_008FB804;
    static void Mix(protect::MixBlock* block, const unsigned* first,
                    const unsigned* second) {
        protect::MixConstruct<protect::M_6e1b10>(block, first, second);
    }
    static unsigned Fallback(unsigned first, unsigned second) {
        return Apply<P_6e56e0>(first, second);
    }
};
// 0x006E60E0
struct W_6e60e0 {
    static constexpr auto kHooks = kHooks_008FBE14;
    static void Mix(protect::MixBlock* block, const unsigned* first,
                    const unsigned* second) {
        protect::MixConstruct<protect::M_6e1bc0>(block, first, second);
    }
    static unsigned Fallback(unsigned first, unsigned second) {
        return Apply<P_6e57e0>(first, second);
    }
};
// 0x006E6150
struct W_6e6150 {
    static constexpr auto kHooks = kHooks_008FB804;
    static void Mix(protect::MixBlock* block, const unsigned* first,
                    const unsigned* second) {
        protect::MixConstruct<protect::M_6e1c80>(block, first, second);
    }
    static unsigned Fallback(unsigned first, unsigned second) {
        return Apply<P_6e58d0>(first, second);
    }
};
// 0x006E61C0
struct W_6e61c0 {
    static constexpr auto kHooks = kHooks_008FC2A0;
    static void Mix(protect::MixBlock* block, const unsigned* first,
                    const unsigned* second) {
        protect::MixConstruct<protect::M_6e1d30>(block, first, second);
    }
    static unsigned Fallback(unsigned first, unsigned second) {
        return Apply<P_6e59d0>(first, second);
    }
};
// 0x006E6230
struct W_6e6230 {
    static constexpr auto kHooks = kHooks_008FC2A0;
    static void Mix(protect::MixBlock* block, const unsigned* first,
                    const unsigned* second) {
        protect::MixConstruct<protect::M_6e1de0>(block, first, second);
    }
    static unsigned Fallback(unsigned first, unsigned second) {
        return Apply<P_6e5ac0>(first, second);
    }
};
// 0x006E62A0
struct W_6e62a0 {
    static constexpr auto kHooks = kHooks_008FBE14;
    static void Mix(protect::MixBlock* block, const unsigned* first,
                    const unsigned* second) {
        protect::MixConstruct<protect::M_6e1e90>(block, first, second);
    }
    static unsigned Fallback(unsigned first, unsigned second) {
        return Apply<P_6e5bb0>(first, second);
    }
};
// 0x006E6310
struct W_6e6310 {
    static constexpr auto kHooks = kHooks_008FBE14;
    static void Mix(protect::MixBlock* block, const unsigned* first,
                    const unsigned* second) {
        protect::MixConstruct<protect::M_6e1f40>(block, first, second);
    }
    static unsigned Fallback(unsigned first, unsigned second) {
        return Apply<P_6e5ca0>(first, second);
    }
};
// 0x006E6380
struct W_6e6380 {
    static constexpr auto kHooks = kHooks_008FB804;
    static void Mix(protect::MixBlock* block, const unsigned* first,
                    const unsigned* second) {
        protect::MixConstruct<protect::M_6e1ff0>(block, first, second);
    }
    static unsigned Fallback(unsigned first, unsigned second) {
        return Apply<P_6e5d90>(first, second);
    }
};
// 0x006E63F0
struct W_6e63f0 {
    static constexpr auto kHooks = kHooks_008FC2A0;
    static void Mix(protect::MixBlock* block, const unsigned* first,
                    const unsigned* second) {
        protect::MixConstruct<protect::M_6e20a0>(block, first, second);
    }
    static unsigned Fallback(unsigned first, unsigned second) {
        return Apply<P_6e5e90>(first, second);
    }
};
// 0x006E6460
struct W_6e6460 {
    static constexpr auto kHooks = kHooks_008FBE14;
    static void Mix(protect::MixBlock* block, const unsigned* first,
                    const unsigned* second) {
        protect::MixConstruct<protect::M_6e2150>(block, first, second);
    }
    static unsigned Fallback(unsigned first, unsigned second) {
        return Apply<P_6e5f80>(first, second);
    }
};
// 0x007C32E0
struct W_7c32e0 {
    static constexpr auto kHooks = kRegionHooks;
    static void Mix(protect::MixBlock* block, const unsigned* first,
                    const unsigned* second) {
        protect::MixConstruct<protect::M_7bec10>(block, first, second);
    }
    static unsigned Fallback(unsigned first, unsigned second) {
        return Apply<P_7c2f20>(first, second);
    }
};
// 0x007C3350
struct W_7c3350 {
    static constexpr auto kHooks = kRegionHooks;
    static void Mix(protect::MixBlock* block, const unsigned* first,
                    const unsigned* second) {
        protect::MixConstruct<protect::M_7becc0>(block, first, second);
    }
    static unsigned Fallback(unsigned first, unsigned second) {
        return Apply<P_7c3010>(first, second);
    }
};
// 0x007C33C0
struct W_7c33c0 {
    static constexpr auto kHooks = kRegionHooks;
    static void Mix(protect::MixBlock* block, const unsigned* first,
                    const unsigned* second) {
        protect::MixConstruct<protect::M_7bed70>(block, first, second);
    }
    static unsigned Fallback(unsigned first, unsigned second) {
        return Apply<P_7c3100>(first, second);
    }
};
// 0x007C3430
struct W_7c3430 {
    static constexpr auto kHooks = kRegionHooks;
    static void Mix(protect::MixBlock* block, const unsigned* first,
                    const unsigned* second) {
        protect::MixConstruct<protect::M_7bee20>(block, first, second);
    }
    static unsigned Fallback(unsigned first, unsigned second) {
        return Apply<P_7c31f0>(first, second);
    }
};

}  // namespace nfs::protect

NFS_BIND_CODE(0x005783e0, nfs::protect::Mod5783e0::KeyBlock);
NFS_DIAGNOSTIC_CODE(0x005783e0, nfs::protect::Mod5783e0::KeyBlock);
NFS_BIND_CODE(0x005dff70, nfs::protect::Mod5dff70::KeyBlock);
NFS_DIAGNOSTIC_CODE(0x005dff70, nfs::protect::Mod5dff70::KeyBlock);
NFS_BIND_CODE(0x00655bb0, nfs::protect::Mod655bb0::KeyBlock);
NFS_DIAGNOSTIC_CODE(0x00655bb0, nfs::protect::Mod655bb0::KeyBlock);
NFS_BIND_CODE(0x00655bd0, nfs::protect::Mod655bd0::KeyBlock);
NFS_DIAGNOSTIC_CODE(0x00655bd0, nfs::protect::Mod655bd0::KeyBlock);
NFS_BIND_CODE(0x006cc790, nfs::protect::Mod6cc790::KeyBlock);
NFS_DIAGNOSTIC_CODE(0x006cc790, nfs::protect::Mod6cc790::KeyBlock);
NFS_BIND_CODE(0x006cc7b0, nfs::protect::Mod6cc7b0::KeyBlock);
NFS_DIAGNOSTIC_CODE(0x006cc7b0, nfs::protect::Mod6cc7b0::KeyBlock);
NFS_BIND_CODE(0x006cce70, nfs::protect::Mod6cce70::KeyBlock);
NFS_DIAGNOSTIC_CODE(0x006cce70, nfs::protect::Mod6cce70::KeyBlock);

NFS_BIND_CODE(0x005ac420, nfs::protect::Apply<nfs::protect::P_5ac420>);
NFS_DIAGNOSTIC_CODE(0x005ac420, nfs::protect::Apply<nfs::protect::P_5ac420>);
NFS_BIND_CODE(0x005f85a0, nfs::protect::Apply<nfs::protect::P_5f85a0>);
NFS_DIAGNOSTIC_CODE(0x005f85a0, nfs::protect::Apply<nfs::protect::P_5f85a0>);
NFS_BIND_CODE(0x005f8690, nfs::protect::Apply<nfs::protect::P_5f8690>);
NFS_DIAGNOSTIC_CODE(0x005f8690, nfs::protect::Apply<nfs::protect::P_5f8690>);
NFS_BIND_CODE(0x005f89a0, nfs::protect::Apply<nfs::protect::P_5f89a0>);
NFS_DIAGNOSTIC_CODE(0x005f89a0, nfs::protect::Apply<nfs::protect::P_5f89a0>);
NFS_BIND_CODE(0x00665840, nfs::protect::Apply<nfs::protect::P_665840>);
NFS_DIAGNOSTIC_CODE(0x00665840, nfs::protect::Apply<nfs::protect::P_665840>);
NFS_BIND_CODE(0x00665930, nfs::protect::Apply<nfs::protect::P_665930>);
NFS_DIAGNOSTIC_CODE(0x00665930, nfs::protect::Apply<nfs::protect::P_665930>);
NFS_BIND_CODE(0x00665c00, nfs::protect::Apply<nfs::protect::P_665c00>);
NFS_DIAGNOSTIC_CODE(0x00665c00, nfs::protect::Apply<nfs::protect::P_665c00>);
NFS_BIND_CODE(0x00665de0, nfs::protect::Apply<nfs::protect::P_665de0>);
NFS_DIAGNOSTIC_CODE(0x00665de0, nfs::protect::Apply<nfs::protect::P_665de0>);
NFS_BIND_CODE(0x006e57e0, nfs::protect::Apply<nfs::protect::P_6e57e0>);
NFS_DIAGNOSTIC_CODE(0x006e57e0, nfs::protect::Apply<nfs::protect::P_6e57e0>);
NFS_BIND_CODE(0x006e5e90, nfs::protect::Apply<nfs::protect::P_6e5e90>);
NFS_DIAGNOSTIC_CODE(0x006e5e90, nfs::protect::Apply<nfs::protect::P_6e5e90>);
NFS_BIND_CODE(0x007c2f20, nfs::protect::Apply<nfs::protect::P_7c2f20>);
NFS_DIAGNOSTIC_CODE(0x007c2f20, nfs::protect::Apply<nfs::protect::P_7c2f20>);
NFS_BIND_CODE(0x007c3010, nfs::protect::Apply<nfs::protect::P_7c3010>);
NFS_DIAGNOSTIC_CODE(0x007c3010, nfs::protect::Apply<nfs::protect::P_7c3010>);
NFS_BIND_CODE(0x005ac510, nfs::protect::Apply<nfs::protect::P_5ac510>);
NFS_DIAGNOSTIC_CODE(0x005ac510, nfs::protect::Apply<nfs::protect::P_5ac510>);
NFS_BIND_CODE(0x005f8870, nfs::protect::Apply<nfs::protect::P_5f8870>);
NFS_DIAGNOSTIC_CODE(0x005f8870, nfs::protect::Apply<nfs::protect::P_5f8870>);
NFS_BIND_CODE(0x00665a20, nfs::protect::Apply<nfs::protect::P_665a20>);
NFS_DIAGNOSTIC_CODE(0x00665a20, nfs::protect::Apply<nfs::protect::P_665a20>);
NFS_BIND_CODE(0x00665b10, nfs::protect::Apply<nfs::protect::P_665b10>);
NFS_DIAGNOSTIC_CODE(0x00665b10, nfs::protect::Apply<nfs::protect::P_665b10>);
NFS_BIND_CODE(0x006e5ac0, nfs::protect::Apply<nfs::protect::P_6e5ac0>);
NFS_DIAGNOSTIC_CODE(0x006e5ac0, nfs::protect::Apply<nfs::protect::P_6e5ac0>);
NFS_BIND_CODE(0x006e5ca0, nfs::protect::Apply<nfs::protect::P_6e5ca0>);
NFS_DIAGNOSTIC_CODE(0x006e5ca0, nfs::protect::Apply<nfs::protect::P_6e5ca0>);
NFS_BIND_CODE(0x007c31f0, nfs::protect::Apply<nfs::protect::P_7c31f0>);
NFS_DIAGNOSTIC_CODE(0x007c31f0, nfs::protect::Apply<nfs::protect::P_7c31f0>);
NFS_BIND_CODE(0x005ac600, nfs::protect::Apply<nfs::protect::P_5ac600>);
NFS_DIAGNOSTIC_CODE(0x005ac600, nfs::protect::Apply<nfs::protect::P_5ac600>);
NFS_BIND_CODE(0x00665cf0, nfs::protect::Apply<nfs::protect::P_665cf0>);
NFS_DIAGNOSTIC_CODE(0x00665cf0, nfs::protect::Apply<nfs::protect::P_665cf0>);
NFS_BIND_CODE(0x00665ed0, nfs::protect::Apply<nfs::protect::P_665ed0>);
NFS_DIAGNOSTIC_CODE(0x00665ed0, nfs::protect::Apply<nfs::protect::P_665ed0>);
NFS_BIND_CODE(0x006e5f80, nfs::protect::Apply<nfs::protect::P_6e5f80>);
NFS_DIAGNOSTIC_CODE(0x006e5f80, nfs::protect::Apply<nfs::protect::P_6e5f80>);
NFS_BIND_CODE(0x005f8780, nfs::protect::Apply<nfs::protect::P_5f8780>);
NFS_DIAGNOSTIC_CODE(0x005f8780, nfs::protect::Apply<nfs::protect::P_5f8780>);
NFS_BIND_CODE(0x006e59d0, nfs::protect::Apply<nfs::protect::P_6e59d0>);
NFS_DIAGNOSTIC_CODE(0x006e59d0, nfs::protect::Apply<nfs::protect::P_6e59d0>);
NFS_BIND_CODE(0x006e5bb0, nfs::protect::Apply<nfs::protect::P_6e5bb0>);
NFS_DIAGNOSTIC_CODE(0x006e5bb0, nfs::protect::Apply<nfs::protect::P_6e5bb0>);
NFS_BIND_CODE(0x007c3100, nfs::protect::Apply<nfs::protect::P_7c3100>);
NFS_DIAGNOSTIC_CODE(0x007c3100, nfs::protect::Apply<nfs::protect::P_7c3100>);
NFS_BIND_CODE(0x006e56e0, nfs::protect::Apply<nfs::protect::P_6e56e0>);
NFS_DIAGNOSTIC_CODE(0x006e56e0, nfs::protect::Apply<nfs::protect::P_6e56e0>);
NFS_BIND_CODE(0x006e58d0, nfs::protect::Apply<nfs::protect::P_6e58d0>);
NFS_DIAGNOSTIC_CODE(0x006e58d0, nfs::protect::Apply<nfs::protect::P_6e58d0>);
NFS_BIND_CODE(0x006e5d90, nfs::protect::Apply<nfs::protect::P_6e5d90>);
NFS_DIAGNOSTIC_CODE(0x006e5d90, nfs::protect::Apply<nfs::protect::P_6e5d90>);

NFS_BIND_CODE(0x005ac6f0, nfs::protect::ApplyHooked<nfs::protect::W_5ac6f0>);
NFS_DIAGNOSTIC_CODE(0x005ac6f0, nfs::protect::ApplyHooked<nfs::protect::W_5ac6f0>);
NFS_BIND_CODE(0x005ac760, nfs::protect::ApplyHooked<nfs::protect::W_5ac760>);
NFS_DIAGNOSTIC_CODE(0x005ac760, nfs::protect::ApplyHooked<nfs::protect::W_5ac760>);
NFS_BIND_CODE(0x005ac7d0, nfs::protect::ApplyHooked<nfs::protect::W_5ac7d0>);
NFS_DIAGNOSTIC_CODE(0x005ac7d0, nfs::protect::ApplyHooked<nfs::protect::W_5ac7d0>);
NFS_BIND_CODE(0x005f8ce0, nfs::protect::ApplyHooked<nfs::protect::W_5f8ce0>);
NFS_DIAGNOSTIC_CODE(0x005f8ce0, nfs::protect::ApplyHooked<nfs::protect::W_5f8ce0>);
NFS_BIND_CODE(0x005f8d50, nfs::protect::ApplyHooked<nfs::protect::W_5f8d50>);
NFS_DIAGNOSTIC_CODE(0x005f8d50, nfs::protect::ApplyHooked<nfs::protect::W_5f8d50>);
NFS_BIND_CODE(0x005f8dc0, nfs::protect::ApplyHooked<nfs::protect::W_5f8dc0>);
NFS_DIAGNOSTIC_CODE(0x005f8dc0, nfs::protect::ApplyHooked<nfs::protect::W_5f8dc0>);
NFS_BIND_CODE(0x005f8e30, nfs::protect::ApplyHooked<nfs::protect::W_5f8e30>);
NFS_DIAGNOSTIC_CODE(0x005f8e30, nfs::protect::ApplyHooked<nfs::protect::W_5f8e30>);
NFS_BIND_CODE(0x005f8ea0, nfs::protect::ApplyHooked<nfs::protect::W_5f8ea0>);
NFS_DIAGNOSTIC_CODE(0x005f8ea0, nfs::protect::ApplyHooked<nfs::protect::W_5f8ea0>);
NFS_BIND_CODE(0x006661d0, nfs::protect::ApplyHooked<nfs::protect::W_6661d0>);
NFS_DIAGNOSTIC_CODE(0x006661d0, nfs::protect::ApplyHooked<nfs::protect::W_6661d0>);
NFS_BIND_CODE(0x00666240, nfs::protect::ApplyHooked<nfs::protect::W_666240>);
NFS_DIAGNOSTIC_CODE(0x00666240, nfs::protect::ApplyHooked<nfs::protect::W_666240>);
NFS_BIND_CODE(0x006662b0, nfs::protect::ApplyHooked<nfs::protect::W_6662b0>);
NFS_DIAGNOSTIC_CODE(0x006662b0, nfs::protect::ApplyHooked<nfs::protect::W_6662b0>);
NFS_BIND_CODE(0x00666320, nfs::protect::ApplyHooked<nfs::protect::W_666320>);
NFS_DIAGNOSTIC_CODE(0x00666320, nfs::protect::ApplyHooked<nfs::protect::W_666320>);
NFS_BIND_CODE(0x00666390, nfs::protect::ApplyHooked<nfs::protect::W_666390>);
NFS_DIAGNOSTIC_CODE(0x00666390, nfs::protect::ApplyHooked<nfs::protect::W_666390>);
NFS_BIND_CODE(0x00666400, nfs::protect::ApplyHooked<nfs::protect::W_666400>);
NFS_DIAGNOSTIC_CODE(0x00666400, nfs::protect::ApplyHooked<nfs::protect::W_666400>);
NFS_BIND_CODE(0x00666470, nfs::protect::ApplyHooked<nfs::protect::W_666470>);
NFS_DIAGNOSTIC_CODE(0x00666470, nfs::protect::ApplyHooked<nfs::protect::W_666470>);
NFS_BIND_CODE(0x006664e0, nfs::protect::ApplyHooked<nfs::protect::W_6664e0>);
NFS_DIAGNOSTIC_CODE(0x006664e0, nfs::protect::ApplyHooked<nfs::protect::W_6664e0>);
NFS_BIND_CODE(0x006e6070, nfs::protect::ApplyHooked<nfs::protect::W_6e6070>);
NFS_DIAGNOSTIC_CODE(0x006e6070, nfs::protect::ApplyHooked<nfs::protect::W_6e6070>);
NFS_BIND_CODE(0x006e60e0, nfs::protect::ApplyHooked<nfs::protect::W_6e60e0>);
NFS_DIAGNOSTIC_CODE(0x006e60e0, nfs::protect::ApplyHooked<nfs::protect::W_6e60e0>);
NFS_BIND_CODE(0x006e6150, nfs::protect::ApplyHooked<nfs::protect::W_6e6150>);
NFS_DIAGNOSTIC_CODE(0x006e6150, nfs::protect::ApplyHooked<nfs::protect::W_6e6150>);
NFS_BIND_CODE(0x006e61c0, nfs::protect::ApplyHooked<nfs::protect::W_6e61c0>);
NFS_DIAGNOSTIC_CODE(0x006e61c0, nfs::protect::ApplyHooked<nfs::protect::W_6e61c0>);
NFS_BIND_CODE(0x006e6230, nfs::protect::ApplyHooked<nfs::protect::W_6e6230>);
NFS_DIAGNOSTIC_CODE(0x006e6230, nfs::protect::ApplyHooked<nfs::protect::W_6e6230>);
NFS_BIND_CODE(0x006e62a0, nfs::protect::ApplyHooked<nfs::protect::W_6e62a0>);
NFS_DIAGNOSTIC_CODE(0x006e62a0, nfs::protect::ApplyHooked<nfs::protect::W_6e62a0>);
NFS_BIND_CODE(0x006e6310, nfs::protect::ApplyHooked<nfs::protect::W_6e6310>);
NFS_DIAGNOSTIC_CODE(0x006e6310, nfs::protect::ApplyHooked<nfs::protect::W_6e6310>);
NFS_BIND_CODE(0x006e6380, nfs::protect::ApplyHooked<nfs::protect::W_6e6380>);
NFS_DIAGNOSTIC_CODE(0x006e6380, nfs::protect::ApplyHooked<nfs::protect::W_6e6380>);
NFS_BIND_CODE(0x006e63f0, nfs::protect::ApplyHooked<nfs::protect::W_6e63f0>);
NFS_DIAGNOSTIC_CODE(0x006e63f0, nfs::protect::ApplyHooked<nfs::protect::W_6e63f0>);
NFS_BIND_CODE(0x006e6460, nfs::protect::ApplyHooked<nfs::protect::W_6e6460>);
NFS_DIAGNOSTIC_CODE(0x006e6460, nfs::protect::ApplyHooked<nfs::protect::W_6e6460>);
NFS_BIND_CODE(0x007c32e0, nfs::protect::ApplyHooked<nfs::protect::W_7c32e0>);
NFS_DIAGNOSTIC_CODE(0x007c32e0, nfs::protect::ApplyHooked<nfs::protect::W_7c32e0>);
NFS_BIND_CODE(0x007c3350, nfs::protect::ApplyHooked<nfs::protect::W_7c3350>);
NFS_DIAGNOSTIC_CODE(0x007c3350, nfs::protect::ApplyHooked<nfs::protect::W_7c3350>);
NFS_BIND_CODE(0x007c33c0, nfs::protect::ApplyHooked<nfs::protect::W_7c33c0>);
NFS_DIAGNOSTIC_CODE(0x007c33c0, nfs::protect::ApplyHooked<nfs::protect::W_7c33c0>);
NFS_BIND_CODE(0x007c3430, nfs::protect::ApplyHooked<nfs::protect::W_7c3430>);
NFS_DIAGNOSTIC_CODE(0x007c3430, nfs::protect::ApplyHooked<nfs::protect::W_7c3430>);

namespace nfs::protect {

// The eight shapes below all reach ApplyHooked, and that is why they live in
// this file rather than with the other shapes. ApplyHooked is a template and
// its W_ parameters are declared here; from another translation unit there is
// no name to call, and reaching it by address would land on our own jump and
// be caught by the ORIGINALAT section of `make abi`. So the shapes come to the
// target instead of the target going to them.

// The operator applied to one field of the object and the same field of
// another, with the answer kept in the object. The object comes back, so this
// is an assignment written to be chained.
template <class T>
void* NFS_THISCALL AssignFieldFrom(void* self, void* other) {
    unsigned* const field = reinterpret_cast<unsigned*>(
        static_cast<unsigned char*>(self) + 4);
    *field = ApplyHooked<T>(
        *field, *reinterpret_cast<const unsigned*>(
                    static_cast<const unsigned char*>(other) + 4));
    return self;
}

// The same, written the way MSVC writes a function that answers with an
// object: the answer goes to a slot the caller opened and handed in as the
// first stack argument, and that slot is what comes back. The object stays in
// ecx, which the original never writes.
template <class T>
void* NFS_THISCALL AssignFieldOut(void* self, void* out, void* other) {
    *reinterpret_cast<unsigned*>(static_cast<unsigned char*>(out) + 4) =
        ApplyHooked<T>(
            *reinterpret_cast<const unsigned*>(
                static_cast<const unsigned char*>(self) + 4),
            *reinterpret_cast<const unsigned*>(
                static_cast<const unsigned char*>(other) + 4));
    return out;
}

// One field given to the operator as both of its operands.
template <class T>
unsigned NFS_THISCALL CallFieldTwice(void* self) {
    const unsigned value = *reinterpret_cast<const unsigned*>(
        static_cast<const unsigned char*>(self) + 4);
    return ApplyHooked<T>(value, value);
}

// The same, with the value arriving on the stack instead of in an object.
// Nothing reads ecx, so nothing is taken from it.
template <class T>
unsigned NFS_STDCALL CallArgTwice(unsigned value) {
    return ApplyHooked<T>(value, value);
}

// The same again, with the answer also kept in the object. Both the answer and
// the object are live at the end: the answer is stored, and it is also what
// comes back.
template <class T>
unsigned NFS_THISCALL StoreCallArgTwice(void* self, unsigned value) {
    const unsigned answer = ApplyHooked<T>(value, value);
    *reinterpret_cast<unsigned*>(static_cast<unsigned char*>(self) + 4) = answer;
    return answer;
}

// Two arguments, each read through once before the operator sees them.
template <class T>
unsigned NFS_STDCALL CallDerefBoth(const unsigned* first,
                                   const unsigned* second) {
    return ApplyHooked<T>(*first, *second);
}

// The field combined with a constant and put back, and the answer also written
// where the caller asked for it. The constant is the copy's own.
template <class T, unsigned Key>
void* NFS_THISCALL SwapFieldOut(void* self, void* out) {
    unsigned* const field = reinterpret_cast<unsigned*>(
        static_cast<unsigned char*>(self) + 4);
    *field = ApplyHooked<T>(*field, Key);
    *reinterpret_cast<unsigned*>(static_cast<unsigned char*>(out) + 4) = *field;
    return out;
}

// The same, except that what the caller is handed is the value the field held
// before, not the one it holds after. The second stack argument is never read;
// it is counted because `ret 8` says the function takes two off.
template <class T, unsigned Key>
void* NFS_THISCALL SwapFieldOutKeepOld(void* self, void* out, void*) {
    unsigned* const field = reinterpret_cast<unsigned*>(
        static_cast<unsigned char*>(self) + 4);
    const unsigned old = *field;
    *field = ApplyHooked<T>(old, Key);
    *reinterpret_cast<unsigned*>(static_cast<unsigned char*>(out) + 4) = old;
    return out;
}

}  // namespace nfs::protect

NFS_BIND_CODE(0x005ac840, nfs::protect::AssignFieldOut<::nfs::protect::W_5ac6f0>);
NFS_DIAGNOSTIC_CODE(0x005ac840, nfs::protect::AssignFieldOut<::nfs::protect::W_5ac6f0>);
NFS_BIND_CODE(0x005ac860, nfs::protect::CallArgTwice<::nfs::protect::W_5ac760>);
NFS_DIAGNOSTIC_CODE(0x005ac860, nfs::protect::CallArgTwice<::nfs::protect::W_5ac760>);
NFS_BIND_CODE(0x005ac880, nfs::protect::CallArgTwice<::nfs::protect::W_5ac7d0>);
NFS_DIAGNOSTIC_CODE(0x005ac880, nfs::protect::CallArgTwice<::nfs::protect::W_5ac7d0>);
NFS_BIND_CODE(0x005ac8a0, nfs::protect::AssignFieldFrom<::nfs::protect::W_5ac6f0>);
NFS_DIAGNOSTIC_CODE(0x005ac8a0, nfs::protect::AssignFieldFrom<::nfs::protect::W_5ac6f0>);
NFS_BIND_CODE(0x005ac8c0, nfs::protect::StoreCallArgTwice<::nfs::protect::W_5ac760>);
NFS_DIAGNOSTIC_CODE(0x005ac8c0, nfs::protect::StoreCallArgTwice<::nfs::protect::W_5ac760>);
NFS_BIND_CODE(0x005ac8e0, nfs::protect::CallFieldTwice<::nfs::protect::W_5ac7d0>);
NFS_DIAGNOSTIC_CODE(0x005ac8e0, nfs::protect::CallFieldTwice<::nfs::protect::W_5ac7d0>);
NFS_BIND_CODE(0x005ac930, nfs::protect::CallFieldTwice<::nfs::protect::W_5ac7d0>);
NFS_DIAGNOSTIC_CODE(0x005ac930, nfs::protect::CallFieldTwice<::nfs::protect::W_5ac7d0>);
NFS_BIND_CODE(0x005ac940, nfs::protect::CallFieldTwice<::nfs::protect::W_5ac7d0>);
NFS_DIAGNOSTIC_CODE(0x005ac940, nfs::protect::CallFieldTwice<::nfs::protect::W_5ac7d0>);
NFS_BIND_CODE(0x005f91b0, nfs::protect::AssignFieldOut<::nfs::protect::W_5f8ce0>);
NFS_DIAGNOSTIC_CODE(0x005f91b0, nfs::protect::AssignFieldOut<::nfs::protect::W_5f8ce0>);
NFS_BIND_CODE(0x005f9200, nfs::protect::CallDerefBoth<::nfs::protect::W_5f8dc0>);
NFS_DIAGNOSTIC_CODE(0x005f9200, nfs::protect::CallDerefBoth<::nfs::protect::W_5f8dc0>);
NFS_BIND_CODE(0x005f9220, nfs::protect::CallArgTwice<::nfs::protect::W_5f8e30>);
NFS_DIAGNOSTIC_CODE(0x005f9220, nfs::protect::CallArgTwice<::nfs::protect::W_5f8e30>);
NFS_BIND_CODE(0x005f9240, nfs::protect::AssignFieldOut<::nfs::protect::W_5f8ea0>);
NFS_DIAGNOSTIC_CODE(0x005f9240, nfs::protect::AssignFieldOut<::nfs::protect::W_5f8ea0>);
NFS_BIND_CODE(0x005f97a0, nfs::protect::AssignFieldFrom<::nfs::protect::W_5f8ce0>);
NFS_DIAGNOSTIC_CODE(0x005f97a0, nfs::protect::AssignFieldFrom<::nfs::protect::W_5f8ce0>);
NFS_BIND_CODE(0x005f97f0, nfs::protect::CallDerefBoth<::nfs::protect::W_5f8dc0>);
NFS_DIAGNOSTIC_CODE(0x005f97f0, nfs::protect::CallDerefBoth<::nfs::protect::W_5f8dc0>);
NFS_BIND_CODE(0x005f9810, nfs::protect::StoreCallArgTwice<::nfs::protect::W_5f8e30>);
NFS_DIAGNOSTIC_CODE(0x005f9810, nfs::protect::StoreCallArgTwice<::nfs::protect::W_5f8e30>);
NFS_BIND_CODE(0x005f9830, nfs::protect::AssignFieldFrom<::nfs::protect::W_5f8ea0>);
NFS_DIAGNOSTIC_CODE(0x005f9830, nfs::protect::AssignFieldFrom<::nfs::protect::W_5f8ea0>);
NFS_BIND_CODE(0x005fa040, nfs::protect::SwapFieldOut<::nfs::protect::W_5f8ea0, 0x3d4e5abdu>);
NFS_DIAGNOSTIC_CODE(0x005fa040, nfs::protect::SwapFieldOut<::nfs::protect::W_5f8ea0, 0x3d4e5abdu>);
NFS_BIND_CODE(0x005fa2d0, nfs::protect::SwapFieldOutKeepOld<::nfs::protect::W_5f8ea0, 0x3d4e5abdu>);
NFS_DIAGNOSTIC_CODE(0x005fa2d0, nfs::protect::SwapFieldOutKeepOld<::nfs::protect::W_5f8ea0, 0x3d4e5abdu>);
NFS_BIND_CODE(0x00666700, nfs::protect::CallArgTwice<::nfs::protect::W_6662b0>);
NFS_DIAGNOSTIC_CODE(0x00666700, nfs::protect::CallArgTwice<::nfs::protect::W_6662b0>);
NFS_BIND_CODE(0x00666720, nfs::protect::CallArgTwice<::nfs::protect::W_666320>);
NFS_DIAGNOSTIC_CODE(0x00666720, nfs::protect::CallArgTwice<::nfs::protect::W_666320>);
NFS_BIND_CODE(0x00666740, nfs::protect::AssignFieldOut<::nfs::protect::W_666390>);
NFS_DIAGNOSTIC_CODE(0x00666740, nfs::protect::AssignFieldOut<::nfs::protect::W_666390>);
NFS_BIND_CODE(0x00666760, nfs::protect::CallArgTwice<::nfs::protect::W_666400>);
NFS_DIAGNOSTIC_CODE(0x00666760, nfs::protect::CallArgTwice<::nfs::protect::W_666400>);
NFS_BIND_CODE(0x00666780, nfs::protect::AssignFieldOut<::nfs::protect::W_666470>);
NFS_DIAGNOSTIC_CODE(0x00666780, nfs::protect::AssignFieldOut<::nfs::protect::W_666470>);
NFS_BIND_CODE(0x006667a0, nfs::protect::CallArgTwice<::nfs::protect::W_6664e0>);
NFS_DIAGNOSTIC_CODE(0x006667a0, nfs::protect::CallArgTwice<::nfs::protect::W_6664e0>);
NFS_BIND_CODE(0x00666820, nfs::protect::StoreCallArgTwice<::nfs::protect::W_6662b0>);
NFS_DIAGNOSTIC_CODE(0x00666820, nfs::protect::StoreCallArgTwice<::nfs::protect::W_6662b0>);
NFS_BIND_CODE(0x00666840, nfs::protect::StoreCallArgTwice<::nfs::protect::W_666320>);
NFS_DIAGNOSTIC_CODE(0x00666840, nfs::protect::StoreCallArgTwice<::nfs::protect::W_666320>);
NFS_BIND_CODE(0x00666860, nfs::protect::AssignFieldFrom<::nfs::protect::W_666390>);
NFS_DIAGNOSTIC_CODE(0x00666860, nfs::protect::AssignFieldFrom<::nfs::protect::W_666390>);
NFS_BIND_CODE(0x00666880, nfs::protect::CallFieldTwice<::nfs::protect::W_666400>);
NFS_DIAGNOSTIC_CODE(0x00666880, nfs::protect::CallFieldTwice<::nfs::protect::W_666400>);
NFS_BIND_CODE(0x00666890, nfs::protect::AssignFieldFrom<::nfs::protect::W_666470>);
NFS_DIAGNOSTIC_CODE(0x00666890, nfs::protect::AssignFieldFrom<::nfs::protect::W_666470>);
NFS_BIND_CODE(0x006668b0, nfs::protect::CallFieldTwice<::nfs::protect::W_6664e0>);
NFS_DIAGNOSTIC_CODE(0x006668b0, nfs::protect::CallFieldTwice<::nfs::protect::W_6664e0>);
NFS_BIND_CODE(0x00666940, nfs::protect::SwapFieldOut<::nfs::protect::W_666390, 0x1974ff09u>);
NFS_DIAGNOSTIC_CODE(0x00666940, nfs::protect::SwapFieldOut<::nfs::protect::W_666390, 0x1974ff09u>);
NFS_BIND_CODE(0x00666970, nfs::protect::CallFieldTwice<::nfs::protect::W_666400>);
NFS_DIAGNOSTIC_CODE(0x00666970, nfs::protect::CallFieldTwice<::nfs::protect::W_666400>);
NFS_BIND_CODE(0x00666980, nfs::protect::SwapFieldOut<::nfs::protect::W_666470, 0x6e1da6acu>);
NFS_DIAGNOSTIC_CODE(0x00666980, nfs::protect::SwapFieldOut<::nfs::protect::W_666470, 0x6e1da6acu>);
NFS_BIND_CODE(0x006669b0, nfs::protect::CallFieldTwice<::nfs::protect::W_6664e0>);
NFS_DIAGNOSTIC_CODE(0x006669b0, nfs::protect::CallFieldTwice<::nfs::protect::W_6664e0>);
NFS_BIND_CODE(0x006669e0, nfs::protect::CallFieldTwice<::nfs::protect::W_666400>);
NFS_DIAGNOSTIC_CODE(0x006669e0, nfs::protect::CallFieldTwice<::nfs::protect::W_666400>);
NFS_BIND_CODE(0x006669f0, nfs::protect::SwapFieldOutKeepOld<::nfs::protect::W_666390, 0x1974ff09u>);
NFS_DIAGNOSTIC_CODE(0x006669f0, nfs::protect::SwapFieldOutKeepOld<::nfs::protect::W_666390, 0x1974ff09u>);
NFS_BIND_CODE(0x00666a40, nfs::protect::CallFieldTwice<::nfs::protect::W_6664e0>);
NFS_DIAGNOSTIC_CODE(0x00666a40, nfs::protect::CallFieldTwice<::nfs::protect::W_6664e0>);
NFS_BIND_CODE(0x00666a50, nfs::protect::SwapFieldOutKeepOld<::nfs::protect::W_666470, 0x6e1da6acu>);
NFS_DIAGNOSTIC_CODE(0x00666a50, nfs::protect::SwapFieldOutKeepOld<::nfs::protect::W_666470, 0x6e1da6acu>);
NFS_BIND_CODE(0x006e6500, nfs::protect::AssignFieldOut<::nfs::protect::W_6e60e0>);
NFS_DIAGNOSTIC_CODE(0x006e6500, nfs::protect::AssignFieldOut<::nfs::protect::W_6e60e0>);
NFS_BIND_CODE(0x006e6540, nfs::protect::CallDerefBoth<::nfs::protect::W_6e61c0>);
NFS_DIAGNOSTIC_CODE(0x006e6540, nfs::protect::CallDerefBoth<::nfs::protect::W_6e61c0>);
NFS_BIND_CODE(0x006e6560, nfs::protect::CallArgTwice<::nfs::protect::W_6e6230>);
NFS_DIAGNOSTIC_CODE(0x006e6560, nfs::protect::CallArgTwice<::nfs::protect::W_6e6230>);
NFS_BIND_CODE(0x006e6580, nfs::protect::CallDerefBoth<::nfs::protect::W_6e62a0>);
NFS_DIAGNOSTIC_CODE(0x006e6580, nfs::protect::CallDerefBoth<::nfs::protect::W_6e62a0>);
NFS_BIND_CODE(0x006e65a0, nfs::protect::CallArgTwice<::nfs::protect::W_6e6310>);
NFS_DIAGNOSTIC_CODE(0x006e65a0, nfs::protect::CallArgTwice<::nfs::protect::W_6e6310>);
NFS_BIND_CODE(0x006e65c0, nfs::protect::CallArgTwice<::nfs::protect::W_6e6380>);
NFS_DIAGNOSTIC_CODE(0x006e65c0, nfs::protect::CallArgTwice<::nfs::protect::W_6e6380>);
NFS_BIND_CODE(0x006e65e0, nfs::protect::AssignFieldOut<::nfs::protect::W_6e63f0>);
NFS_DIAGNOSTIC_CODE(0x006e65e0, nfs::protect::AssignFieldOut<::nfs::protect::W_6e63f0>);
NFS_BIND_CODE(0x006e6600, nfs::protect::CallArgTwice<::nfs::protect::W_6e6460>);
NFS_DIAGNOSTIC_CODE(0x006e6600, nfs::protect::CallArgTwice<::nfs::protect::W_6e6460>);
NFS_BIND_CODE(0x006e6650, nfs::protect::AssignFieldFrom<::nfs::protect::W_6e60e0>);
NFS_DIAGNOSTIC_CODE(0x006e6650, nfs::protect::AssignFieldFrom<::nfs::protect::W_6e60e0>);
NFS_BIND_CODE(0x006e6690, nfs::protect::CallDerefBoth<::nfs::protect::W_6e61c0>);
NFS_DIAGNOSTIC_CODE(0x006e6690, nfs::protect::CallDerefBoth<::nfs::protect::W_6e61c0>);
NFS_BIND_CODE(0x006e66b0, nfs::protect::StoreCallArgTwice<::nfs::protect::W_6e6230>);
NFS_DIAGNOSTIC_CODE(0x006e66b0, nfs::protect::StoreCallArgTwice<::nfs::protect::W_6e6230>);
NFS_BIND_CODE(0x006e66d0, nfs::protect::CallDerefBoth<::nfs::protect::W_6e62a0>);
NFS_DIAGNOSTIC_CODE(0x006e66d0, nfs::protect::CallDerefBoth<::nfs::protect::W_6e62a0>);
NFS_BIND_CODE(0x006e66f0, nfs::protect::StoreCallArgTwice<::nfs::protect::W_6e6310>);
NFS_DIAGNOSTIC_CODE(0x006e66f0, nfs::protect::StoreCallArgTwice<::nfs::protect::W_6e6310>);
NFS_BIND_CODE(0x006e6710, nfs::protect::CallFieldTwice<::nfs::protect::W_6e6380>);
NFS_DIAGNOSTIC_CODE(0x006e6710, nfs::protect::CallFieldTwice<::nfs::protect::W_6e6380>);
NFS_BIND_CODE(0x006e6720, nfs::protect::AssignFieldFrom<::nfs::protect::W_6e63f0>);
NFS_DIAGNOSTIC_CODE(0x006e6720, nfs::protect::AssignFieldFrom<::nfs::protect::W_6e63f0>);
NFS_BIND_CODE(0x006e6740, nfs::protect::CallFieldTwice<::nfs::protect::W_6e6460>);
NFS_DIAGNOSTIC_CODE(0x006e6740, nfs::protect::CallFieldTwice<::nfs::protect::W_6e6460>);
NFS_BIND_CODE(0x006e6930, nfs::protect::CallFieldTwice<::nfs::protect::W_6e6380>);
NFS_DIAGNOSTIC_CODE(0x006e6930, nfs::protect::CallFieldTwice<::nfs::protect::W_6e6380>);
NFS_BIND_CODE(0x006e6940, nfs::protect::SwapFieldOut<::nfs::protect::W_6e63f0, 0x51e6395bu>);
NFS_DIAGNOSTIC_CODE(0x006e6940, nfs::protect::SwapFieldOut<::nfs::protect::W_6e63f0, 0x51e6395bu>);
NFS_BIND_CODE(0x006e6970, nfs::protect::CallFieldTwice<::nfs::protect::W_6e6460>);
NFS_DIAGNOSTIC_CODE(0x006e6970, nfs::protect::CallFieldTwice<::nfs::protect::W_6e6460>);
NFS_BIND_CODE(0x006e69a0, nfs::protect::CallFieldTwice<::nfs::protect::W_6e6380>);
NFS_DIAGNOSTIC_CODE(0x006e69a0, nfs::protect::CallFieldTwice<::nfs::protect::W_6e6380>);
NFS_BIND_CODE(0x006e69b0, nfs::protect::SwapFieldOutKeepOld<::nfs::protect::W_6e63f0, 0x51e6395bu>);
NFS_DIAGNOSTIC_CODE(0x006e69b0, nfs::protect::SwapFieldOutKeepOld<::nfs::protect::W_6e63f0, 0x51e6395bu>);
NFS_BIND_CODE(0x006e69e0, nfs::protect::CallFieldTwice<::nfs::protect::W_6e6460>);
NFS_DIAGNOSTIC_CODE(0x006e69e0, nfs::protect::CallFieldTwice<::nfs::protect::W_6e6460>);
NFS_BIND_CODE(0x007c34a0, nfs::protect::AssignFieldOut<::nfs::protect::W_7c32e0>);
NFS_DIAGNOSTIC_CODE(0x007c34a0, nfs::protect::AssignFieldOut<::nfs::protect::W_7c32e0>);
NFS_BIND_CODE(0x007c34f0, nfs::protect::CallDerefBoth<::nfs::protect::W_7c33c0>);
NFS_DIAGNOSTIC_CODE(0x007c34f0, nfs::protect::CallDerefBoth<::nfs::protect::W_7c33c0>);
NFS_BIND_CODE(0x007c3510, nfs::protect::CallArgTwice<::nfs::protect::W_7c3430>);
NFS_DIAGNOSTIC_CODE(0x007c3510, nfs::protect::CallArgTwice<::nfs::protect::W_7c3430>);
NFS_BIND_CODE(0x007c3530, nfs::protect::AssignFieldFrom<::nfs::protect::W_7c32e0>);
NFS_DIAGNOSTIC_CODE(0x007c3530, nfs::protect::AssignFieldFrom<::nfs::protect::W_7c32e0>);
NFS_BIND_CODE(0x007c3580, nfs::protect::CallDerefBoth<::nfs::protect::W_7c33c0>);
NFS_DIAGNOSTIC_CODE(0x007c3580, nfs::protect::CallDerefBoth<::nfs::protect::W_7c33c0>);
NFS_BIND_CODE(0x007c35a0, nfs::protect::StoreCallArgTwice<::nfs::protect::W_7c3430>);
NFS_DIAGNOSTIC_CODE(0x007c35a0, nfs::protect::StoreCallArgTwice<::nfs::protect::W_7c3430>);

namespace nfs::protect {

// Two shapes that stand in front of `ApplyHooked` and are here rather than in a
// shapes file because the traits they name are declared in this translation
// unit: from anywhere else they have no name at all, and `OriginalAt` on the
// address would come back to our own jump.

// The word behind the pointer is hashed against itself, and the answer is
// checked against a constant of the caller's. The original leaves by a tail
// jump after rewriting both of its own argument slots -- the first with the
// constant, the second with the hash -- which is why the first argument it was
// given is never read.
template <unsigned Constant, class Hash, class Check>
unsigned CheckHashed(unsigned, const unsigned* value) {
    return ApplyHooked<Check>(Constant, ApplyHooked<Hash>(*value, *value));
}

// A field of each side is hashed together and the answer compared with a
// constant. The original spells the comparison with `setne`, so the answer is
// "they differ", not "they match".
template <class Hash, unsigned Same>
bool NFS_THISCALL DiffersFrom(const void* self, const void* other) {
    const unsigned mixed = ApplyHooked<Hash>(
        *reinterpret_cast<const unsigned*>(
            static_cast<const unsigned char*>(self) + 4),
        *reinterpret_cast<const unsigned*>(
            static_cast<const unsigned char*>(other) + 4));
    return mixed != Same;
}

}  // namespace nfs::protect

NFS_BIND_CODE(0x005f9fb0, nfs::protect::CheckHashed<0x54c54946u, nfs::protect::W_5f8e30, nfs::protect::W_5f8dc0>);
NFS_DIAGNOSTIC_CODE(0x005f9fb0, nfs::protect::CheckHashed<0x54c54946u, nfs::protect::W_5f8e30, nfs::protect::W_5f8dc0>);
NFS_BIND_CODE(0x005f9fe0, nfs::protect::CheckHashed<0xf5d5e94au, nfs::protect::W_5f8e30, nfs::protect::W_5f8dc0>);
NFS_DIAGNOSTIC_CODE(0x005f9fe0, nfs::protect::CheckHashed<0xf5d5e94au, nfs::protect::W_5f8e30, nfs::protect::W_5f8dc0>);
NFS_BIND_CODE(0x005fa010, nfs::protect::CheckHashed<0x1c4f5f88u, nfs::protect::W_5f8e30, nfs::protect::W_5f8dc0>);
NFS_DIAGNOSTIC_CODE(0x005fa010, nfs::protect::CheckHashed<0x1c4f5f88u, nfs::protect::W_5f8e30, nfs::protect::W_5f8dc0>);
NFS_BIND_CODE(0x006e67d0, nfs::protect::CheckHashed<0x87fa2becu, nfs::protect::W_6e6230, nfs::protect::W_6e61c0>);
NFS_DIAGNOSTIC_CODE(0x006e67d0, nfs::protect::CheckHashed<0x87fa2becu, nfs::protect::W_6e6230, nfs::protect::W_6e61c0>);
NFS_BIND_CODE(0x006e6800, nfs::protect::CheckHashed<0xa4bb2ee0u, nfs::protect::W_6e6230, nfs::protect::W_6e61c0>);
NFS_DIAGNOSTIC_CODE(0x006e6800, nfs::protect::CheckHashed<0xa4bb2ee0u, nfs::protect::W_6e6230, nfs::protect::W_6e61c0>);
NFS_BIND_CODE(0x006e6870, nfs::protect::CheckHashed<0x899cc300u, nfs::protect::W_6e6310, nfs::protect::W_6e62a0>);
NFS_DIAGNOSTIC_CODE(0x006e6870, nfs::protect::CheckHashed<0x899cc300u, nfs::protect::W_6e6310, nfs::protect::W_6e62a0>);
NFS_BIND_CODE(0x006e68a0, nfs::protect::CheckHashed<0x08dd6704u, nfs::protect::W_6e6310, nfs::protect::W_6e62a0>);
NFS_DIAGNOSTIC_CODE(0x006e68a0, nfs::protect::CheckHashed<0x08dd6704u, nfs::protect::W_6e6310, nfs::protect::W_6e62a0>);
NFS_BIND_CODE(0x006e68d0, nfs::protect::CheckHashed<0x7514a902u, nfs::protect::W_6e6310, nfs::protect::W_6e62a0>);
NFS_DIAGNOSTIC_CODE(0x006e68d0, nfs::protect::CheckHashed<0x7514a902u, nfs::protect::W_6e6310, nfs::protect::W_6e62a0>);
NFS_BIND_CODE(0x006e6900, nfs::protect::CheckHashed<0x50b6b96eu, nfs::protect::W_6e6230, nfs::protect::W_6e61c0>);
NFS_DIAGNOSTIC_CODE(0x006e6900, nfs::protect::CheckHashed<0x50b6b96eu, nfs::protect::W_6e6230, nfs::protect::W_6e61c0>);
NFS_BIND_CODE(0x007c3600, nfs::protect::CheckHashed<0xcda340f8u, nfs::protect::W_7c3430, nfs::protect::W_7c33c0>);
NFS_DIAGNOSTIC_CODE(0x007c3600, nfs::protect::CheckHashed<0xcda340f8u, nfs::protect::W_7c3430, nfs::protect::W_7c33c0>);
NFS_BIND_CODE(0x007c3630, nfs::protect::CheckHashed<0x6fe3e0fcu, nfs::protect::W_7c3430, nfs::protect::W_7c33c0>);
NFS_DIAGNOSTIC_CODE(0x007c3630, nfs::protect::CheckHashed<0x6fe3e0fcu, nfs::protect::W_7c3430, nfs::protect::W_7c33c0>);
NFS_BIND_CODE(0x007c3660, nfs::protect::CheckHashed<0x98667b3eu, nfs::protect::W_7c3430, nfs::protect::W_7c33c0>);
NFS_DIAGNOSTIC_CODE(0x007c3660, nfs::protect::CheckHashed<0x98667b3eu, nfs::protect::W_7c3430, nfs::protect::W_7c33c0>);

NFS_BIND_CODE(0x005f91d0, nfs::protect::DiffersFrom<nfs::protect::W_5f8d50, 0x9f0f7e84u>);
NFS_DIAGNOSTIC_CODE(0x005f91d0, nfs::protect::DiffersFrom<nfs::protect::W_5f8d50, 0x9f0f7e84u>);
NFS_BIND_CODE(0x005f97c0, nfs::protect::DiffersFrom<nfs::protect::W_5f8d50, 0x9f0f7e84u>);
NFS_DIAGNOSTIC_CODE(0x005f97c0, nfs::protect::DiffersFrom<nfs::protect::W_5f8d50, 0x9f0f7e84u>);
NFS_BIND_CODE(0x006666a0, nfs::protect::DiffersFrom<nfs::protect::W_6661d0, 0x9b35fe3au>);
NFS_DIAGNOSTIC_CODE(0x006666a0, nfs::protect::DiffersFrom<nfs::protect::W_6661d0, 0x9b35fe3au>);
NFS_BIND_CODE(0x006666d0, nfs::protect::DiffersFrom<nfs::protect::W_666240, 0x6c0f87bfu>);
NFS_DIAGNOSTIC_CODE(0x006666d0, nfs::protect::DiffersFrom<nfs::protect::W_666240, 0x6c0f87bfu>);
NFS_BIND_CODE(0x006667c0, nfs::protect::DiffersFrom<nfs::protect::W_6661d0, 0x9b35fe3au>);
NFS_DIAGNOSTIC_CODE(0x006667c0, nfs::protect::DiffersFrom<nfs::protect::W_6661d0, 0x9b35fe3au>);
NFS_BIND_CODE(0x006667f0, nfs::protect::DiffersFrom<nfs::protect::W_666240, 0x6c0f87bfu>);
NFS_DIAGNOSTIC_CODE(0x006667f0, nfs::protect::DiffersFrom<nfs::protect::W_666240, 0x6c0f87bfu>);
NFS_BIND_CODE(0x006e64d0, nfs::protect::DiffersFrom<nfs::protect::W_6e6070, 0x75a5125bu>);
NFS_DIAGNOSTIC_CODE(0x006e64d0, nfs::protect::DiffersFrom<nfs::protect::W_6e6070, 0x75a5125bu>);
NFS_BIND_CODE(0x006e6620, nfs::protect::DiffersFrom<nfs::protect::W_6e6070, 0x75a5125bu>);
NFS_DIAGNOSTIC_CODE(0x006e6620, nfs::protect::DiffersFrom<nfs::protect::W_6e6070, 0x75a5125bu>);
NFS_BIND_CODE(0x007c34c0, nfs::protect::DiffersFrom<nfs::protect::W_7c3350, 0x9b35fe3au>);
NFS_DIAGNOSTIC_CODE(0x007c34c0, nfs::protect::DiffersFrom<nfs::protect::W_7c3350, 0x9b35fe3au>);
NFS_BIND_CODE(0x007c3550, nfs::protect::DiffersFrom<nfs::protect::W_7c3350, 0x9b35fe3au>);
NFS_DIAGNOSTIC_CODE(0x007c3550, nfs::protect::DiffersFrom<nfs::protect::W_7c3350, 0x9b35fe3au>);
