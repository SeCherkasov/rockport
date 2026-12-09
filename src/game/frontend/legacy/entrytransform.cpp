#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void NFS_THISCALL QuaternionSelfToAffine(const void* self, void* result);
}  // namespace nfs::math
namespace nfs::shape27 {
void* NFS_THISCALL CopyFourWordsBack(void* self, const void* source);
}  // namespace nfs::shape27
namespace nfs::sweep06 {
void Shuffle_45ecf0(void* a, void* b, void* c);
}  // namespace nfs::sweep06



// 0x005848B0, 1453 bytes, thiscall, `ret 0x14` at 0x00584E3B, 0x00584E4F and
// 0x00584E5A -- `this` in ecx (parked at 0x005848CD, read back at 0x00584DB1)
// and five stack words. Seven callers: 0x00584E60, 0x00585320, 0x00599DB0,
// 0x0059A060, 0x0059A500, 0x0059A790 and 0x005A4390.
//
// `this` is the base of a table of 0xB0-byte entries; the fourth stack word is
// the index into it, and the answer is a pointer into the chosen entry or
// null. The first stack word is a record of how the entry is to be placed:
//
//   +0x00 +0x04 +0x08 +0x0c   four signed words, the colour scale
//   +0x10 +0x14 +0x18         the pivot the rotation turns about
//   +0x1c +0x20 +0x24         the offset the whole thing is moved by
//   +0x28 +0x2c +0x30 +0x34   the rotation, as a quaternion
//   +0x38 +0x3c +0x40         the scale
//
// The second stack word is the 4x4 matrix the body fills in, the third a
// four-word colour it fills in beside it, and the fifth a scalar the scale is
// taken through.
//
// Three flags are settled before any matrix is touched, and each one asks
// whether its part of the record is the identity. The parked words are
// [esp+0x10] for the pivot (0x00584903, 0x00584909), [esp+0x18] for the scale
// (0x0058492B, 0x0058493B) and [esp+0x14] for the rotation (0x00584978,
// 0x0058497E).
//
// All the float tests are `fucompp` read with mask 0x44 -- C3 and C2 -- and
// only "equal" leaves an odd number of those two bits set, so only "equal"
// clears PF. Greater, less and unordered all set it. `jp` at 0x005848DB,
// 0x005848ED, 0x005848FF, 0x0058494F, 0x00584961 and 0x00584973 therefore
// means "not equal, unordered included", which is what `!=` says in C++ too;
// `jnp` at 0x00584939 is the same test with the arms the other way round.
// The three constants live in .rdata: 0x00890968 is nought and 0x0089096C is
// one, and both are read where the original reads them.
//
// The scale and the quaternion's w are compared as words against 0x3F800000
// (0x00584917, 0x0058491B, 0x00584920, 0x00584975), not through the
// coprocessor -- a negative zero would fail those and pass a float compare.
//
// The five matrices the body builds are all raised on the stack as identity
// with `mov` of 0x3F800000 and nought, so they are laid out here as words too.
// Their frame slots are
//
//   [esp+0xf0]  translate by the offset          always
//   [esp+0x70]  translate by the pivot           pivot flag  (0x00584A51..)
//   [esp+0xb0]  translate by the negated pivot   pivot flag  (0x00584AE9..)
//   [esp+0x30]  the quaternion, turned to a 4x4  rotation flag
//   [esp+0x130] scale, each axis times the scalar, scale flag
//
// and the accumulation at 0x00584D01 onwards is the answer set to identity
// and then multiplied by each of them in turn: offset first, then pivot,
// rotation, negated pivot, scale. The multiply is 0x0045ECF0, cdecl, three
// words, already ours (nfs::sweep06::Shuffle_45ecf0) -- hence CodeAt. So is
// 0x00466AF0, the quaternion-to-matrix (nfs::math::QuaternionSelfToAffine,
// thiscall, one word), and so is 0x005B2E10, the four-word copy
// (nfs::shape27::CopyFourWordsBack, thiscall, one word).
//
// Index nought is not an entry. 0x00584E3E takes the colour scale over to the
// caller's colour verbatim through 0x005B2E10 and answers null.
//
// Otherwise the entry's four bytes at +0xB8..+0xBB modulate the record's four
// colour words, `(byte * word + 0x80) >> 8` with the shift arithmetic, and
// they are crossed over: +0xBB against the record's first word, +0xBA against
// the second, +0xB9 against the third, +0xB8 against the fourth (0x00584DBB,
// 0x00584DDA, 0x00584DF1, 0x00584E06). The entry's own matrix at +0x10 is
// then multiplied into the answer (0x00584E20), and the word at +0xB4 decides
// what comes back: null when it is nought (0x00584E52), the entry's +0x50
// otherwise (0x00584E32).

namespace nfs::frontend {
namespace {

template <class T>
T Load(const void* base, unsigned offset) {
    T value;
    __builtin_memcpy(&value,
                     static_cast<const unsigned char*>(base) + offset,
                     sizeof value);
    return value;
}

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// Read where the original reads it, so that `make consts` sees the address.
float Constant(unsigned address) {
    return *::nfs::OpaqueAt<const float>(address);
}

constexpr auto kZero = NFS_DATA_LOCATION(sharedFloatZero);  // 0.0f
constexpr auto kOne = NFS_DATA_LOCATION(sharedUnitAndBaseInterface);  // 1.0f
constexpr unsigned kOneBits = 0x3f800000u;

// A 4x4 of words. The original raises every one of them with `mov`, and only
// the cells it computes go through the coprocessor.
struct Words {
    unsigned cell[16];
};

// Written out rather than looped: the original writes sixteen `mov` of an
// immediate and makes no call, and a loop at -O3 would be handed to memset.
void RaiseIdentity(Words& matrix) {
    matrix.cell[0] = kOneBits;
    matrix.cell[1] = 0u;
    matrix.cell[2] = 0u;
    matrix.cell[3] = 0u;
    matrix.cell[4] = 0u;
    matrix.cell[5] = kOneBits;
    matrix.cell[6] = 0u;
    matrix.cell[7] = 0u;
    matrix.cell[8] = 0u;
    matrix.cell[9] = 0u;
    matrix.cell[10] = kOneBits;
    matrix.cell[11] = 0u;
    matrix.cell[12] = 0u;
    matrix.cell[13] = 0u;
    matrix.cell[14] = 0u;
    matrix.cell[15] = kOneBits;
}

void RaiseHollow(Words& matrix) {
    matrix.cell[0] = 0u;
    matrix.cell[1] = 0u;
    matrix.cell[2] = 0u;
    matrix.cell[3] = 0u;
    matrix.cell[4] = 0u;
    matrix.cell[5] = 0u;
    matrix.cell[6] = 0u;
    matrix.cell[7] = 0u;
    matrix.cell[8] = 0u;
    matrix.cell[9] = 0u;
    matrix.cell[10] = 0u;
    matrix.cell[11] = 0u;
    matrix.cell[12] = 0u;
    matrix.cell[13] = 0u;
    matrix.cell[14] = 0u;
    matrix.cell[15] = kOneBits;
}

// 0x0045ECF0, cdecl, bare `ret`: the three-word matrix multiply.
using MultiplyFn = void(void* result, void* left, void* right);

// 0x00466AF0, thiscall, `ret 0x4`: the quaternion at `this` written out as a
// 4x4 affine at the argument.
using QuaternionFn = void NFS_THISCALL(const void* self, void* result);

// 0x005B2E10, thiscall, `ret 0x4`: four words copied in, the record back.
using CopyFourFn = void* NFS_THISCALL(void* self, const void* source);

int Modulate(unsigned char share, int value) {
    return (static_cast<int>(share) * value + 0x80) >> 8;
}

}  // namespace

void* NFS_THISCALL ComposeEntryTransform_5848b0(void* table,
                                                const void* record,
                                                void* result,
                                                void* colour,
                                                unsigned index,
                                                float scalar) {
    const float zero = Constant(NFS_LOCATION_ADDRESS(kZero));

    // 0x005848BC..0x0058490D.
    const bool pivot_moves = Load<float>(record, 0x10) != zero ||
                             Load<float>(record, 0x14) != zero ||
                             Load<float>(record, 0x18) != zero;

    // 0x0058490F..0x0058493D. The three axes as words, the scalar as a float.
    const bool scale_bites = Load<unsigned>(record, 0x38) != kOneBits ||
                             Load<unsigned>(record, 0x3c) != kOneBits ||
                             Load<unsigned>(record, 0x40) != kOneBits ||
                             scalar != Constant(NFS_LOCATION_ADDRESS(kOne));

    // 0x0058493F..0x00584980.
    const bool rotates = Load<float>(record, 0x28) != zero ||
                         Load<float>(record, 0x2c) != zero ||
                         Load<float>(record, 0x30) != zero ||
                         Load<unsigned>(record, 0x34) != kOneBits;

    // 0x00584982..0x00584A33: the offset, always.
    Words offset_move;
    RaiseIdentity(offset_move);
    offset_move.cell[12] = Load<unsigned>(record, 0x1c);
    offset_move.cell[13] = Load<unsigned>(record, 0x20);
    offset_move.cell[14] = Load<unsigned>(record, 0x24);

    Words pivot_move;
    Words pivot_back;
    if (pivot_moves) {
        // 0x00584A39..0x00584B8B. The pivot is carried out as a word and back
        // through the coprocessor, `fchs` at 0x00584A42, 0x00584A59 and
        // 0x00584A7D.
        RaiseIdentity(pivot_move);
        pivot_move.cell[12] = Load<unsigned>(record, 0x10);
        pivot_move.cell[13] = Load<unsigned>(record, 0x14);
        pivot_move.cell[14] = Load<unsigned>(record, 0x18);

        RaiseIdentity(pivot_back);
        ::nfs::StoreWord(&pivot_back, 0x30, -Load<float>(record, 0x10));
        ::nfs::StoreWord(&pivot_back, 0x34, -Load<float>(record, 0x14));
        ::nfs::StoreWord(&pivot_back, 0x38, -Load<float>(record, 0x18));
    }

    Words scale_matrix;
    if (scale_bites) {
        // 0x00584B97..0x00584C4B. Every cell but the three on the diagonal
        // and the corner is written nought outright, so this is not the
        // identity with three cells changed -- the fourth diagonal cell is
        // the only one that keeps its one.
        RaiseHollow(scale_matrix);

        volatile float slot = scalar * Load<float>(record, 0x38);
        float rounded = slot;
        ::nfs::StoreWord(&scale_matrix, 0x0, rounded);

        slot = scalar * Load<float>(record, 0x3c);
        rounded = slot;
        ::nfs::StoreWord(&scale_matrix, 0x14, rounded);

        slot = scalar * Load<float>(record, 0x40);
        rounded = slot;
        ::nfs::StoreWord(&scale_matrix, 0x28, rounded);
    }

    Words rotation;
    if (rotates) {
        // 0x00584C57..0x00584CFC. The quaternion is copied out word by word
        // into a frame slot of its own and the matrix raised beside it.
        unsigned quaternion[4];
        quaternion[0] = Load<unsigned>(record, 0x28);
        quaternion[1] = Load<unsigned>(record, 0x2c);
        quaternion[2] = Load<unsigned>(record, 0x30);
        quaternion[3] = Load<unsigned>(record, 0x34);
        RaiseIdentity(rotation);
        ::nfs::Named<QuaternionFn>(&::nfs::math::QuaternionSelfToAffine)(quaternion, &rotation);
    }

    // 0x00584D01..0x00584DA4.
    Words* const answer = static_cast<Words*>(result);
    RaiseIdentity(*answer);

    ::nfs::Named<MultiplyFn>(&::nfs::sweep06::Shuffle_45ecf0)(answer, answer, &offset_move);
    if (pivot_moves) {
        ::nfs::Named<MultiplyFn>(&::nfs::sweep06::Shuffle_45ecf0)(answer, answer, &pivot_move);
    }
    if (rotates) {
        ::nfs::Named<MultiplyFn>(&::nfs::sweep06::Shuffle_45ecf0)(answer, answer, &rotation);
    }
    if (pivot_moves) {
        ::nfs::Named<MultiplyFn>(&::nfs::sweep06::Shuffle_45ecf0)(answer, answer, &pivot_back);
    }
    if (scale_bites) {
        ::nfs::Named<MultiplyFn>(&::nfs::sweep06::Shuffle_45ecf0)(answer, answer, &scale_matrix);
    }

    if (index == 0u) {
        // 0x00584E3E.
        ::nfs::Named<CopyFourFn>(&::nfs::shape27::CopyFourWordsBack)(colour, record);
        return nullptr;
    }

    void* const entry = static_cast<unsigned char*>(table) + index * 0xb0u;

    At<int>(colour, 0x8) =
        Modulate(Load<unsigned char>(entry, 0xb9), Load<int>(record, 0x8));
    At<int>(colour, 0x4) =
        Modulate(Load<unsigned char>(entry, 0xba), Load<int>(record, 0x4));
    At<int>(colour, 0x0) =
        Modulate(Load<unsigned char>(entry, 0xbb), Load<int>(record, 0x0));
    At<int>(colour, 0xc) =
        Modulate(Load<unsigned char>(entry, 0xb8), Load<int>(record, 0xc));

    void* const placed = static_cast<unsigned char*>(entry) + 0x10;
    ::nfs::Named<MultiplyFn>(&::nfs::sweep06::Shuffle_45ecf0)(answer, placed, answer);

    if (Load<unsigned>(entry, 0xb4) == 0u) {
        return nullptr;
    }
    return static_cast<unsigned char*>(entry) + 0x50;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005848b0, nfs::frontend::ComposeEntryTransform_5848b0);
NFS_DIAGNOSTIC_CODE(0x005848b0, nfs::frontend::ComposeEntryTransform_5848b0);
