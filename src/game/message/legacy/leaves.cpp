#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/message/events/behavior_transform_notice.h"
#include "game/memory/byte_memory.h"
#include "core/original_data/location.h"
#include "game/lua/values/word_range.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/message/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/math/transforms/transform.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
}  // namespace nfs::stl



// The plain remainder of 0x0061F000-0x00623000: what is left of that band once
// the functions that open an SEH frame are set aside.
//
// Three families sit here and they have nothing to do with each other beyond
// the address range. The first is a handful of leaf accessors on one object --
// a compare, an inequality, a store through a field, an element picked out of
// a table that begins at +0x10 and is indexed from one of two halves. The
// second is the constructor family that fills a fixed-size record from its
// stack arguments and writes the header -- a vtable at +0 and the record's own
// size at +4 -- over them; those are byte-for-byte the shape
// nfs::straight::StoreFourteen_6216a0 already covers, only with other counts
// and other tables. The third is the little linear generator at 0x00901ACC:
// one step of it answers sixteen bits, and the two functions beside it scale
// that answer by an integer and by a float.
//
// The four remaining bodies are one-offs: a value taken out of a list found by
// key, a vector rotated in place, an entry looked up in a table hanging off
// +0x2C, and a packed short quaternion with a short translation unpacked into
// a four-by-four.

namespace nfs::message {
unsigned* MBreakerStopCops__GetKind(unsigned* out);
}  // namespace nfs::message

namespace nfs::math {
void TransformVector_401670(const void* vector, const void* matrix, void* out);
}  // namespace nfs::math

namespace nfs::message {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// A float the image carries. Read where the original reads it rather than
// copied into the module: the address is part of what the original names.
float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// One step of the generator at 0x00901ACC, written out because three of the
// functions below open with exactly these seven instructions. The state is
// multiplied by the factor at 0x00901AD0, the low sixteen bits of the product
// become the new state, and bits 8..23 are the answer. The shift is the
// original's arithmetic one; the mask that follows makes the two kinds of
// shift agree, and it is kept as written.
unsigned NextRandom() {
    const unsigned product =
        Global<unsigned>(NFS_AT(data_00901AD0)) * NFS_OBJ(data_00901ACC);
    NFS_OBJ(data_00901ACC) = product & 0xffffu;
    return static_cast<unsigned>(static_cast<int>(product) >> 8) & 0xffffu;
}

}  // namespace

// 0x0061FD40. A value taken out of the list the key names. The list is found
// by 0x0061FB40, which is handed the address of the key rather than the key;
// 0x006101E0 is std::remove over [first, last) and answers the new end through
// the slot it is given. What follows is the erase-to-end tail MSVC writes for
// `erase(newEnd, end())`: the bytes above the old end are moved down and the
// end is stepped by as many. There are none of them -- the old end is the end
// -- but the arithmetic is the original's and is kept, because it is what
// decides the value stored back into +0x08.
void NFS_THISCALL RemoveFromList_61fd40(void* self, unsigned key,
                                        unsigned value) {
    unsigned keySlot = key;
    using Find = void* NFS_THISCALL(void*, unsigned*);
    void* const list = ::nfs::CodeAt<Find>(0x0061fb40u)(self, &keySlot);

    unsigned* const last = At<unsigned*>(list, 0x8);
    unsigned* const first = At<unsigned*>(list, 0x4);

    unsigned valueSlot = value;
    unsigned* answer;
    unsigned** const slot =
        ::nfs::lua::WordRange::Remove(&answer, first, last, &valueSlot);

    unsigned* const kept = *slot;
    if (kept != last) {
        const unsigned bytes = static_cast<unsigned>(
            reinterpret_cast<unsigned char*>(At<unsigned*>(list, 0x8)) -
            reinterpret_cast<unsigned char*>(last));
        unsigned char* const moved =
            static_cast<unsigned char*>(::nfs::memory::Copy(kept, last, bytes));
        At<unsigned char*>(list, 0x8) = moved + bytes;
    }
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using TransformVector_401670Fn = decltype(
    ::nfs::math::TransformVector_401670);

// 0x0061FDC0. The three floats of the object turned by the matrix the caller
// names, back into the same three floats. The original rotates into a frame of
// its own and copies the three words over afterwards, which is what makes the
// call safe with the object as both source and destination; the temporary is
// kept for that reason and not as decoration.
void NFS_THISCALL RotateInPlace_61fdc0(void* self, const void* matrix) {
    float rotated[3];
    ::nfs::Named<TransformVector_401670Fn>(&::nfs::math::TransformVector_401670)(self, matrix, rotated);
    At<float>(self, 0x0) = rotated[0];
    At<float>(self, 0x4) = rotated[1];
    At<float>(self, 0x8) = rotated[2];
}

// 0x0061FE50. Two runs of words live in the object one after the other,
// starting at +0x10, and their lengths are at +0x04 and +0x08. The table this
// indexes begins past both of them, and the flag chooses which half of it the
// index counts from: set means the near half, clear steps over the first run
// first. The original spells that choice as setne/dec/and, which is the same
// two answers.
unsigned NFS_THISCALL ElementOfHalf_61fe50(void* self, unsigned char second,
                                           unsigned index) {
    const unsigned firstCount = At<unsigned>(self, 0x4);
    const unsigned secondCount = At<unsigned>(self, 0x8);
    const unsigned* const table =
        reinterpret_cast<const unsigned*>(
            static_cast<unsigned char*>(self) + 0x10) +
        (firstCount + secondCount);
    const unsigned bias = second != 0 ? 0u : firstCount;
    return table[bias + index];
}

// 0x0061FE80. Is the word at +0x04 below the one handed in? The original
// answers through sbb/neg, which is the carry of the unsigned compare and
// nothing else.
int NFS_THISCALL Below_61fe80(void* self, unsigned value) {
    return At<unsigned>(self, 0x4) < value ? 1 : 0;
}

// 0x0061FE90. The same word against the same argument, this time for
// inequality.
int NFS_THISCALL NotEqual_61fe90(void* self, unsigned value) {
    return At<unsigned>(self, 0x4) != value ? 1 : 0;
}

// 0x0061FFD0. The argument stored through the pointer at +0x0C, not into the
// object itself.
void NFS_THISCALL StoreThroughField_61ffd0(void* self, unsigned value) {
    *At<unsigned*>(self, 0xc) = value;
}

// 0x006201E0. Eight words of the record, then the header over them: 0x30 as
// the size and the table at 0x008A6714. The answer is the object, which is how
// MSVC leaves a constructor.
void* NFS_THISCALL StoreEight_6201e0(void* self, unsigned v0, unsigned v1,
                                     unsigned v2, unsigned v3, unsigned v4,
                                     unsigned v5, unsigned v6, unsigned v7) {
    unsigned* const w = static_cast<unsigned*>(self);
    w[0x2] = v0;
    w[0x3] = v1;
    w[0x4] = v2;
    w[0x5] = v3;
    w[0x6] = v4;
    w[0x7] = v5;
    w[0x1] = 0x30u;
    w[0x0] = NFS_AT(rdata_008A6708, __builtin_offsetof(::nfs::copy::Rdata_008A6708, field_0C));
    w[0x8] = v6;
    w[0x9] = v7;
    return self;
}

// 0x00620310. Sixteen words copied out of the block the caller names into
// +0x04, the table at 0x008A6738 written first and one more word after them.
// The original copies with rep movsd; the copy is written out here rather than
// as a loop, because at -O3 any loop of this shape turns into a call to memcpy
// and there is no C runtime beside the game.
// 0x00668B00 is the same body with the table at 0x008A9478, which is why the
// address is a parameter here.
template <auto Vtable>
void* NFS_THISCALL CopyBlock(void* self, unsigned tail, const void* source) {
    unsigned* const w = static_cast<unsigned*>(self);
    const unsigned* const s = static_cast<const unsigned*>(source);
    w[0x0] = Vtable.Address();
    w[0x1] = s[0x0];
    w[0x2] = s[0x1];
    w[0x3] = s[0x2];
    w[0x4] = s[0x3];
    w[0x5] = s[0x4];
    w[0x6] = s[0x5];
    w[0x7] = s[0x6];
    w[0x8] = s[0x7];
    w[0x9] = s[0x8];
    w[0xa] = s[0x9];
    w[0xb] = s[0xa];
    w[0xc] = s[0xb];
    w[0xd] = s[0xc];
    w[0xe] = s[0xd];
    w[0xf] = s[0xe];
    w[0x10] = s[0xf];
    w[0x11] = tail;
    return self;
}


// 0x00620B90. Seven signed shorts unpacked into a four-by-four. The first four
// are a quaternion scaled by the constant at 0x00896AB8 and handed to
// 0x005CA910, which fills the rotation and clears the rest; the last three are
// a translation scaled by the one at 0x00890D60 and written into the fourth
// row, whose corner is the integer 0x3F800000 -- stored as an integer by the
// original, and so here.
//
// Every product is an int16 by a float, which double holds exactly, so the one
// rounding is the store. That is what the x87 does too.
void NFS_THISCALL UnpackTransform_620b90(void* self, void* out) {
    const double turn = Constant(NFS_AT_INT(sharedSigned16NormalizationScale));
    float quaternion[4];
    quaternion[0] = static_cast<float>(At<short>(self, 0x0) * turn);
    quaternion[1] = static_cast<float>(At<short>(self, 0x2) * turn);
    quaternion[2] = static_cast<float>(At<short>(self, 0x4) * turn);
    quaternion[3] = static_cast<float>(At<short>(self, 0x6) * turn);

    ::nfs::math::QuaternionToAffine(quaternion, out);

    const double step = Constant(NFS_AT_INT(earlySharedFloat0p001));
    At<float>(out, 0x30) = static_cast<float>(At<short>(self, 0x8) * step);
    At<float>(out, 0x34) = static_cast<float>(At<short>(self, 0xa) * step);
    At<float>(out, 0x38) = static_cast<float>(At<short>(self, 0xc) * step);
    At<unsigned>(out, 0x3c) = 0x3f800000u;
}

// 0x00620C60. The lookup at 0x0066A6A0 over the table at +0x2C, with the
// object itself as the record it reads the count and the index out of. That
// one takes its base in ecx and two words on the stack, and the original fills
// all three: the base is the field, the first word is the object, the second
// is the key. Its answer is the answer here -- both callers test it against
// zero before they use it.
void* NFS_THISCALL FindEntry_620c60(void* self, unsigned key) {
    using Find = void* NFS_THISCALL(void*, void*, unsigned);
    return ::nfs::CodeAt<Find>(0x0066a6a0u)(At<void*>(self, 0x2c), self, key);
}

// 0x00620CD0. A record of 0x24 bytes whose first word is the hash of
// "MBreakerStopCops" rather than a table: the original calls the cached-hash
// function at 0x00405B70 with a slot of its own and copies the value out of
// it. Two words are cleared, five come off the stack.
void* NFS_THISCALL StoreFiveHashed_620cd0(void* self, unsigned v0, unsigned v1,
                                          unsigned v2, unsigned v3,
                                          unsigned v4) {
    unsigned identifier;
    ::nfs::message::MBreakerStopCops__GetKind(&identifier);

    unsigned* const w = static_cast<unsigned*>(self);
    w[0x0] = identifier;
    w[0x1] = 0;
    w[0x3] = 0;
    w[0x4] = v0;
    w[0x5] = v1;
    w[0x6] = v2;
    w[0x2] = 0x24u;
    w[0x7] = v3;
    w[0x8] = v4;
    return self;
}

// 0x00620DB0. Six words and the header, size 0x20, table at 0x008A68CC.
void* NFS_THISCALL StoreSix_620db0(void* self, unsigned v0, unsigned v1,
                                   unsigned v2, unsigned v3, unsigned v4,
                                   unsigned v5) {
    unsigned* const w = static_cast<unsigned*>(self);
    w[0x2] = v0;
    w[0x3] = v1;
    w[0x4] = v2;
    w[0x5] = v3;
    w[0x6] = v4;
    w[0x1] = 0x20u;
    w[0x0] = NFS_AT(rdata_008A68C0, __builtin_offsetof(::nfs::copy::Rdata_008A68C0, field_0C));
    w[0x7] = v5;
    return self;
}

// 0x00621F70. One step of the generator, sixteen bits of it.
unsigned NextRandom_621f70() {
    return NextRandom();
}

// 0x00621FA0. The same sixteen bits multiplied by the argument and shifted
// back down by sixteen -- the draw scaled into [0, range). The multiply and
// the shift are signed, as the original writes them.
int ScaleRandom_621fa0(int range) {
    const int drawn = static_cast<int>(NextRandom());
    return (drawn * range) >> 16;
}

// 0x00621FD0. The same draw as a float: the integer times the argument times
// the constant at 0x00890980, which is 1/65536.
long double ScaleRandomFloat_621fd0(float scale) {
    const int drawn = static_cast<int>(NextRandom());
    return static_cast<double>(drawn) *
                              static_cast<double>(scale) *
                              static_cast<double>(Constant(NFS_AT_INT(sharedFixed16Unit)));
}

}  // namespace nfs::message

NFS_BIND_CODE(0x0061fd40, nfs::message::RemoveFromList_61fd40);
NFS_DIAGNOSTIC_CODE(0x0061fd40, nfs::message::RemoveFromList_61fd40);
NFS_BIND_CODE(0x0061fdc0, nfs::message::RotateInPlace_61fdc0);
NFS_DIAGNOSTIC_CODE(0x0061fdc0, nfs::message::RotateInPlace_61fdc0);
NFS_BIND_CODE(0x0061fe50, nfs::message::ElementOfHalf_61fe50);
NFS_DIAGNOSTIC_CODE(0x0061fe50, nfs::message::ElementOfHalf_61fe50);
NFS_BIND_CODE(0x0061fe80, nfs::message::Below_61fe80);
NFS_DIAGNOSTIC_CODE(0x0061fe80, nfs::message::Below_61fe80);
NFS_BIND_CODE(0x0061fe90, nfs::message::NotEqual_61fe90);
NFS_DIAGNOSTIC_CODE(0x0061fe90, nfs::message::NotEqual_61fe90);
NFS_BIND_CODE(0x0061ffd0, nfs::message::StoreThroughField_61ffd0);
NFS_DIAGNOSTIC_CODE(0x0061ffd0, nfs::message::StoreThroughField_61ffd0);
NFS_BIND_CODE(0x006201e0, nfs::message::StoreEight_6201e0);
NFS_DIAGNOSTIC_CODE(0x006201e0, nfs::message::StoreEight_6201e0);
NFS_BIND_CODE(0x00620310, nfs::message::CopyBlock<NFS_COPY_LOCATION(rdata_008A6738)>);
NFS_DIAGNOSTIC_CODE(0x00620310, nfs::message::CopyBlock<NFS_COPY_LOCATION(rdata_008A6738)>);
NFS_BIND_CODE(0x00668b00, nfs::message::CopyBlock<::nfs::message::kBehaviorTransformNoticeTable>);
NFS_DIAGNOSTIC_CODE(0x00668b00, nfs::message::CopyBlock<::nfs::message::kBehaviorTransformNoticeTable>);
NFS_BIND_CODE(0x00620b90, nfs::message::UnpackTransform_620b90);
NFS_DIAGNOSTIC_CODE(0x00620b90, nfs::message::UnpackTransform_620b90);
NFS_BIND_CODE(0x00620c60, nfs::message::FindEntry_620c60);
NFS_DIAGNOSTIC_CODE(0x00620c60, nfs::message::FindEntry_620c60);
NFS_BIND_CODE(0x00620cd0, nfs::message::StoreFiveHashed_620cd0);
NFS_DIAGNOSTIC_CODE(0x00620cd0, nfs::message::StoreFiveHashed_620cd0);
NFS_BIND_CODE(0x00620db0, nfs::message::StoreSix_620db0);
NFS_DIAGNOSTIC_CODE(0x00620db0, nfs::message::StoreSix_620db0);
NFS_BIND_CODE(0x00621f70, nfs::message::NextRandom_621f70);
NFS_DIAGNOSTIC_CODE(0x00621f70, nfs::message::NextRandom_621f70);
NFS_BIND_CODE(0x00621fa0, nfs::message::ScaleRandom_621fa0);
NFS_DIAGNOSTIC_CODE(0x00621fa0, nfs::message::ScaleRandom_621fa0);
NFS_BIND_CODE(0x00621fd0, nfs::message::ScaleRandomFloat_621fd0);
NFS_DIAGNOSTIC_CODE(0x00621fd0, nfs::message::ScaleRandomFloat_621fd0);
