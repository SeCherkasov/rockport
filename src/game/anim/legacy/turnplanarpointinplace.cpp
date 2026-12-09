#include "core/original_data/shared/angular_and_sample_constants.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/anim/channels/channel_interfaces.h"
#include "game/anim/resources/animation_allocator_storage.h"
#include "game/anim/resources/animation_scratch_buffers.h"
#include "core/field.h"
#include "core/opaque.h"
#include "game/string/formatting/formatter.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/anim/legacy/class_008957c8.h"
#include "game/anim/legacy/class_008958b8.h"
#include "game/anim/legacy/class_00895908.h"
#include "game/anim/blending/blended_clip_sampler.h"
#include "game/anim/legacy/class_00895818.h"
#include "game/anim/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/location.h"



// The thirty-ninth sweep: bodies from 0x004909F0 through 0x0049E000, the
// animation-track band that sits between the quaternion maths of geom* and
// the track readers already taken in leaves18.
//
// Nineteen groups live here, numbered in the body in the order they appear.
//
//  1. Folding a value back into a range. One body, 0x0049CCB0, takes away as
//     many whole spans as fit, and four wrappers fold one or two of their
//     arguments before handing the rest to a virtual slot. 0x0049A7F0 and
//     0x0049A870 do the same fold with the bounds passed in -- one answers
//     the folded value, the other how many spans were taken away -- and each
//     has a byte-identical twin at another address.
//  2. A quaternion turn applied in place, with a twin that reads its
//     quaternion from a different offset. The offset is the only difference
//     in the whole body, so the four are one template over it.
//  3. Reading a track and blending it: three readers that turn stored angles
//     or quaternions into one, and seven blenders over stride 0x30 with the
//     quaternion at +0x10, driven by a count, by an index range or by a pair
//     of bitmasks.
//  4. The channel signature: a list of codes turned into reader addresses and
//     back, a frame decoded through it, two frames blended, and a described
//     record unpacked field by field.
//  5. Sampling a curve by key, blending two of its rows, and the two slots
//     that reach a child or both halves of a pair.
//  6. The animation pool's own members and the slots that only forward.
//  7. Packed vertex deltas summed into a running pose, masked and unmasked.
//  8. Destructors that give one held block back and rebase the object.
//  9. Building the per-entry tables of a track from its source records.
// 10. Three angles, a scale and a place spread into a four-by-four.
// 11. Reading one byte-quantised channel at a position.
// 12. Walking a cursor over a table of records, reusing either neighbour.
// 13. Handing a step to one or both halves of a pair.
// 14. Small readers and releasers around the same tables.
// 15. The three-component sibling of the entry tables.
// 16. Two rotations built from one packed record.
// 17. Looking for where a sampled curve crosses a value.
// 18. The inverse of a four-by-four, by cofactors over the determinant.
// 19. The symbol tables of the dynamic loader: lookup, insert and patch.
//
// Deliberately not reproduced:
//
//  * the outcome of an unordered compare. MSVC branches on `fnstsw` and GCC
//    on `fucomi`, and the two disagree on NaN everywhere in this project;
//    every compare below is written for the ordered cases only.
//  * the CRT's `_ftol` at 0x007C4B80. It truncates st(0) toward zero, which
//    is what a C cast to `int` does, so the calls are written as casts. Our
//    own replacement of that address is a naked body with no C signature.
//
// Dropped from the batch and why:
//
//  * 0x0049C770 (138 bytes) -- it calls the x87 intrinsic at 0x007C4410,
//    whose argument arrives in st(0) and which has no spelling in C++ that
//    does not go through libm. The three constant answers at its edges make
//    it look like an arc cosine, but "looks like" is not proof and the call
//    cannot be written honestly, so the body stays.
//  * 0x0049A540 (684 bytes) -- the spline seek proper. It is reachable and
//    readable, but it drives the allocator through twelve indirect calls off
//    the object at 0x009117F4 and one wrong slot there costs a heap. Its two
//    callers here reach it with `OriginalAt` instead.
//  * 0x00497A90 -- it reads esi, edx, eax and ecx before writing any of them.
//    Those are arguments MSVC handed out in registers outside every calling
//    convention; the fix is a trampoline from src/core/preserve.h, not a
//    declaration, and that is a change to a shared header this batch may not
//    make.
//  * 0x00497A90 and 0x00491DD0 -- both read a register before writing it.
//    The first takes esi, edx, eax and ecx, the second takes ebx
//    (`mov eax,[ebx+0x14]` at entry, and all its callers load ebx right
//    before the call). Those are arguments MSVC handed out in registers
//    outside every calling convention; the fix is a trampoline from
//    src/core/preserve.h, not a declaration, and that is a change to a shared
//    header this batch may not make.
//  * 0x0049A1A0 (124 bytes) -- it loads ecx from the frame before
//    `call 0x494210` and keeps it live across that call as a `this` pointer.
//    Four of the callees are still original, so the value would have to
//    survive our code as well; that is exactly what `make regs` is for, and
//    writing it as C++ would break it.
//  * 0x00491CA0 (287 bytes) -- it answers a sixteen-byte record two of whose
//    words come from stack slots it never wrote. Reading an uninitialised
//    object is undefined in C++, and there is no way to promise the same
//    four bytes the original happens to leave there.
//  * 0x00491370 (105 bytes) -- an assert dialog built by the variadic
//    sprintf at 0x007C6100. A variadic call through OriginalAt is worth more
//    risk than a message box is worth.
//  * 0x00498F30 (1556 bytes), 0x0049BE30 (986) and 0x00491660 (968, a jump
//    table over `repz cmps`) -- read but not written: too much at once for
//    what was left of this batch, and each deserves its own reading.
//  * 0x00494FA0 -- taken out after it was written, because sweep05 already
//    replaces it. 0x00495010, which calls it, now reaches it by name.

namespace nfs::math {

void* BlendFourAndNormalize(float amount, const void* first, const void* second,
                           void* result);
                       // 0x0048D7D0
void QuaternionFromEulerAngles(const float* angles, float* result);
                        // 0x0048DDF0
void TurnPointByQuaternion(const void* quaternion, const void* vector,
                           void* result);
                       // 0x0048DEC0
void NFS_THISCALL UnpackTwelveBitQuad(const void* self, float* result);
  // 0x00496D90
void NFS_THISCALL UnpackSixBitQuad(const void* self, const float* table,
                                   float* result);
// 0x00494BC0, geom8.cpp.
void NFS_THISCALL UnpackSixteenBitFields(const void* self, void* result);

}  // namespace nfs::math

namespace nfs::sweep05 {

unsigned NFS_THISCALL ScatterByIndexTable_49c990(void* self, unsigned n,
                                                 unsigned* out);

}  // namespace nfs::sweep05

namespace nfs::sweep39 {

namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        reinterpret_cast<const char*>(self) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

inline long double Wide(float value) { return value; }

// The vtable slot at `offset` bytes into the table of `object`, read as a
// pointer to a function of the given shape. The original spells this out as
// `mov eax,[ecx]; call [eax+offset]`, which is a thiscall on `object`.
template <class Signature>
inline Signature* Slot(const void* object, unsigned offset) {
    const char* const table = *reinterpret_cast<const char* const*>(object);
    return *reinterpret_cast<Signature* const*>(table + offset);
}

}  // namespace

// ---------------------------------------------------------------------------
// 1. Folding a value back into a range
// ---------------------------------------------------------------------------

// 0x0049CCB0. The object carries a low bound at +0x0C, a high bound at +0x10
// and a span at +0x14. Below the low bound the value is folded down from the
// high bound; above the high bound it is folded up from the low one; between
// them it is answered unchanged. The count of whole spans is taken with the
// CRT's truncation, and the remainder is formed by subtracting that many spans
// from the distance rather than by a modulus -- the two differ once the
// distance is large enough to lose bits, and the original's way is kept.
//
// The distance is computed once at full x87 width and the divided copy is a
// duplicate of it, which is why the subtraction below reads `distance` and not
// a float rounded from it.
long double NFS_THISCALL WrapIntoRange_49ccb0(const void* self, float value) {
    const float low = At<float>(self, 0x0c);
    const float high = At<float>(self, 0x10);
    const float span = At<float>(self, 0x14);

    if (value < low) {
        const long double distance = Wide(value) - low;
        const int spans = static_cast<int>(distance / span);
        return high - (distance - Wide(spans) * span);
    }

    if (value > high) {
        const long double distance = Wide(value) - high;
        const int spans = static_cast<int>(distance / span);
        return low + (distance - Wide(spans) * span);
    }

    return value;
}

// 0x0049CD90. Two arguments, the first folded, then slot 0x1C of the object at
// +0x18 of ours. The second argument is never looked at, so its type is not
// visible here and it is carried as the four bytes it is.
void NFS_THISCALL WrapOneAndDispatch2_49cd90(void* self, float value,
                                             unsigned carried) {
    void* const target = At<void*>(self, 0x18);
    const float folded = WrapIntoRange_49ccb0(self, value);
    Slot<void NFS_THISCALL(void*, float, unsigned)>(target, 0x1c)(
        target, folded, carried);
}

// 0x0049CD60. The same with one more carried word, through slot 0x18.
void NFS_THISCALL WrapOneAndDispatch3_49cd60(void* self, float value,
                                             unsigned first, unsigned second) {
    void* const target = At<void*>(self, 0x18);
    const float folded = WrapIntoRange_49ccb0(self, value);
    Slot<void NFS_THISCALL(void*, float, unsigned, unsigned)>(target, 0x18)(
        target, folded, first, second);
}

// 0x0049CC70. Two values folded and one word carried, through slot 0x0C. The
// original folds the second argument first and the first argument second; the
// order is kept because the fold reads the object and the object is the same
// one the dispatch is about to be told to change.
void NFS_THISCALL WrapTwoAndDispatch3_49cc70(void* self, float first,
                                             float second, unsigned carried) {
    void* const target = At<void*>(self, 0x18);
    const float foldedSecond = WrapIntoRange_49ccb0(self, second);
    const float foldedFirst = WrapIntoRange_49ccb0(self, first);
    Slot<void NFS_THISCALL(void*, float, float, unsigned)>(target, 0x0c)(
        target, foldedFirst, foldedSecond, carried);
}

// 0x0049CD20. Two values folded and two words carried, through slot 0x24.
void NFS_THISCALL WrapTwoAndDispatch4_49cd20(void* self, float first,
                                             float second, unsigned third,
                                             unsigned fourth) {
    void* const target = At<void*>(self, 0x18);
    const float foldedSecond = WrapIntoRange_49ccb0(self, second);
    const float foldedFirst = WrapIntoRange_49ccb0(self, first);
    Slot<void NFS_THISCALL(void*, float, float, unsigned, unsigned)>(target,
                                                                    0x24)(
        target, foldedFirst, foldedSecond, third, fourth);
}

// 0x0049ABB0 with Offset 0x58, and 0x0049C620 with Offset 0x48.
//
// The two words at the head of the argument turned by the same quaternion as
// a point in the plane: the middle component of the vector handed to
// 0x0048DEC0 is zero and its last is one, and only the first and third
// components of the answer are taken back. Which two of the three axes those
// are is the caller's business, not visible here.
template <unsigned Offset>
void NFS_THISCALL TurnPlanarPointInPlace(void* self, void* target) {
    float vector[4];
    float answer[4];

    vector[0] = At<float>(target, 0x00);
    vector[2] = At<float>(target, 0x04);
    vector[1] = 0.0f;
    vector[3] = 1.0f;  // the original stores the pattern 0x3F800000

    nfs::math::TurnPointByQuaternion(&At<float>(self, Offset), vector, answer);

    At<float>(target, 0x00) = answer[0];
    At<float>(target, 0x04) = answer[2];
}

// 0x00499710. The same shape with the quaternions already built: four words
// copied straight from each cursor, the first set into the scratch at
// 0x0091133C and the second into the answer. Each cursor ends sixteen bytes
// on, and the original spends a separate write-back on every one of the four
// steps of each.
void ReadTwoQuaternionsAndBlend_499710(float amount, const unsigned** first,
                                       const unsigned** second,
                                       unsigned* result) {
    float* const scratch = ::nfs::Opaque(::nfs::anim::AnimationQuaternionBlendScratch());
    ::nfs::StoreWord(scratch, 0x00, **first);
    *first += 1;
    ::nfs::StoreWord(scratch, 0x04, **first);
    *first += 1;
    ::nfs::StoreWord(scratch, 0x08, **first);
    *first += 1;
    ::nfs::StoreWord(scratch, 0x0c, **first);
    *first += 1;

    result[0] = **second;
    *second += 1;
    result[1] = **second;
    *second += 1;
    result[2] = **second;
    *second += 1;
    result[3] = **second;
    *second += 1;

    nfs::math::BlendFourAndNormalize(
        amount, scratch, result, result);
}
namespace {

// ---------------------------------------------------------------------------
// 4. The signature: a channel list that carries its readers as addresses
// ---------------------------------------------------------------------------
//
// A signature is a record whose head is a channel count at +0x04 and whose
// body, from +0x10 on, is a run-length list: a count of entries followed by
// that many entries, repeated until the channel count is used up. On disk
// the entries are small type codes; in memory they are the addresses of the
// readers that decode them, and the two forms are exchanged by the pair
// 0x0049DC20 and 0x0049DCF0 below.
//
// The addresses written and compared here are the game's own, and they are
// written as the numbers the original writes. Three of the six are ours now
// -- 0x004995D0, 0x00499690 and 0x00499710 are in this file and 0x00499620,
// 0x00499660 and 0x004997A0 are in leaves18 -- so a call through one of them
// reaches our replacement, which is what it should do.

// The readers the two forms of a signature are exchanged between. The first
// half of a signature holds the plain readers and the second half the pair
// readers, which is why each code appears twice with a different address.
constexpr unsigned kReadFourWords = 0x00499620u;
    // code 0, four words
constexpr unsigned kReadEulerTriple = 0x004995d0u;
  // code 1, three words
constexpr unsigned kReadThreeWords = 0x00499660u;
   // code 2, three words

constexpr unsigned kBlendFourWords = 0x00499710u;
    // code 0, four words
constexpr unsigned kBlendEulerTriple = 0x00499690u;
  // code 1, three words
constexpr unsigned kBlendThreeWords = 0x004997a0u;
   // code 2, three words

// One reader in the plain half: it is handed the cursor by address so that it
// can advance it, and the place to put what it read.
using PlainReader = void(const unsigned**, void*);

// One reader in the pair half: an amount, two cursors and a place.
using PairReader = void(float, const unsigned**, const unsigned**, void*);

}  // namespace

// 0x0049DC20. Type codes turned into reader addresses, the plain half first
// and the pair half second. A code the pair does not know is reported through
// the CRT's printf at 0x007C5E60 with the game's own string and the entry is
// left as it was.
void SignatureCodesToReaders_49dc20(void* signature) {
    const int channels = At<int>(signature, 0x04);

    unsigned* entry = &At<unsigned>(signature, 0x10);
    for (int seen = 0; seen < channels;) {
        const int run = static_cast<int>(*entry);
        ++entry;
        ++seen;
        if (run <= 0) { continue; }
        seen += run;
        for (int step = 0; step < run; ++step) {
            switch (*entry) {
                case 0: *entry = CodeAddress(kReadFourWords); break;
                case 1: *entry = CodeAddress(kReadEulerTriple); break;
                case 2: *entry = CodeAddress(kReadThreeWords); break;
                default:
                    ::nfs::str::format::PrintfFormatter::PrintStandard(
                        reinterpret_cast<const char*>(NFS_AT_INT(rdata_00895DBC)));
                    break;
            }
            ++entry;
        }
    }

    entry = &At<unsigned>(signature, 0x10) +
            static_cast<unsigned>(At<int>(signature, 0x04));
    for (int seen = 0; seen < channels;) {
        const int run = static_cast<int>(*entry);
        ++entry;
        ++seen;
        if (run <= 0) { continue; }
        seen += run;
        for (int step = 0; step < run; ++step) {
            switch (*entry) {
                case 0: *entry = CodeAddress(kBlendFourWords); break;
                case 1: *entry = CodeAddress(kBlendEulerTriple); break;
                case 2: *entry = CodeAddress(kBlendThreeWords); break;
                default:
                    ::nfs::str::format::PrintfFormatter::PrintStandard(
                        reinterpret_cast<const char*>(NFS_AT_INT(rdata_00895DBC)));
                    break;
            }
            ++entry;
        }
    }
}

// 0x0049DDD0. The plain half run over one frame: the frame's words start at
// this + (stride * frame + 2 * channels + 4) words in, and every reader is
// handed that cursor and the place for the channel it decodes. Elements of the
// answer are forty-eight bytes apart and the readers are given the address at
// +0x10 of each.
//
// Where a mask is given and a channel's bit is clear the readers are not
// called, but the cursor still has to step over what they would have read --
// four words for 0x00499620 and three for the other two. The original does
// that by looking at the address, and so does this.
void NFS_THISCALL DecodeSignatureFrame_49ddd0(void* self, int frame,
                                              void* result,
                                              const unsigned* mask) {
    const int channels = At<int>(self, 0x04);
    const int stride = At<int>(self, 0x08);

    const unsigned* cursor = reinterpret_cast<const unsigned*>(self) +
                             (stride * frame + 2 * channels + 4);
    const int* entry = reinterpret_cast<const int*>(self) + (channels + 4);
    const int* const end = reinterpret_cast<const int*>(self) +
                           (2 * channels + 4);

    if (mask == nullptr) {
        char* place = static_cast<char*>(result) + 0x10;
        while (entry < end) {
            const int run = *entry;
            ++entry;
            for (int step = 0; step < run; ++step) {
                PlainReader* const reader =
                    reinterpret_cast<PlainReader*>(*entry);
                ++entry;
                reader(&cursor, place);
            }
            place += 0x30;
        }
        return;
    }

    char* place = static_cast<char*>(result) + 0x10;
    for (int index = 0; entry < end; ++index) {
        const int run = *entry;
        ++entry;

        const unsigned bit = 1u << (static_cast<unsigned>(index) & 0x1fu);
        if ((mask[index >> 5] & bit) != 0) {
            for (int step = 0; step < run; ++step) {
                PlainReader* const reader =
                    reinterpret_cast<PlainReader*>(*entry);
                ++entry;
                reader(&cursor, place);
            }
        } else {
            for (int step = 0; step < run; ++step) {
                const unsigned reader = static_cast<unsigned>(*entry);
                ++entry;
                if (reader == CodeAddress(kReadEulerTriple) ||
                    reader == CodeAddress(kReadThreeWords)) {
                    cursor += 3;
                } else if (reader == CodeAddress(kReadFourWords)) {
                    cursor += 4;
                }
            }
        }
        place += 0x30;
    }
}

// 0x0049DAC0. The pair half over two frames: two cursors built the same way,
// one per frame, and every reader handed both of them with the amount that
// weighs them. The skip walks both cursors by the same step, four words for
// 0x00499710 and three for the other two.
void NFS_THISCALL BlendSignatureFrames_49dac0(void* self, float amount,
                                              int firstFrame, int secondFrame,
                                              void* result,
                                              const unsigned* mask) {
    const int channels = At<int>(self, 0x04);
    const int stride = At<int>(self, 0x08);

    const unsigned* first = reinterpret_cast<const unsigned*>(self) +
                            (stride * firstFrame + 2 * channels + 4);
    const unsigned* second = reinterpret_cast<const unsigned*>(self) +
                             (stride * secondFrame + 2 * channels + 4);
    const int* entry = reinterpret_cast<const int*>(self) + (channels + 4);
    const int* const end = reinterpret_cast<const int*>(self) +
                           (2 * channels + 4);

    if (mask == nullptr) {
        char* place = static_cast<char*>(result) + 0x10;
        while (entry < end) {
            const int run = *entry;
            ++entry;
            for (int step = 0; step < run; ++step) {
                PairReader* const reader =
                    reinterpret_cast<PairReader*>(*entry);
                ++entry;
                reader(amount, &first, &second, place);
            }
            place += 0x30;
        }
        return;
    }

    char* place = static_cast<char*>(result) + 0x10;
    for (int index = 0; entry < end; ++index) {
        const int run = *entry;
        ++entry;

        const unsigned bit = 1u << (static_cast<unsigned>(index) & 0x1fu);
        if ((mask[index >> 5] & bit) != 0) {
            for (int step = 0; step < run; ++step) {
                PairReader* const reader =
                    reinterpret_cast<PairReader*>(*entry);
                ++entry;
                reader(amount, &first, &second, place);
            }
        } else {
            for (int step = 0; step < run; ++step) {
                const unsigned reader = static_cast<unsigned>(*entry);
                ++entry;
                if (reader == CodeAddress(kBlendEulerTriple) ||
                    reader == CodeAddress(kBlendThreeWords)) {
                    first += 3;
                    second += 3;
                } else if (reader == CodeAddress(kBlendFourWords)) {
                    first += 4;
                    second += 4;
                }
            }
        }
        place += 0x30;
    }
}

// ---------------------------------------------------------------------------
// 5. Sampling a curve, and the spline the curve drives
// ---------------------------------------------------------------------------

// 0x0049C9D0. The two rows named by `firstRow` and `secondRow` blended by
// `amount` and scattered into `out` through the object's index table.
//
// The rows are not where a stride would put them. The object keeps a count of
// entries at +0x04, an index table of that many words at +0x08, and the rows
// after it; a row starts at ((count + 1) & ~1) + 2 * count * row + 4 words in,
// which is the count rounded up to an even number of words followed by the
// rows themselves. All of that is measured in halfwords, because the original
// scales the offset by two.
//
// The answer at the end is the address one row past the second, which is what
// the original leaves in eax; nothing here needs it, but its callers are
// virtual and cannot be asked.
unsigned NFS_THISCALL BlendRowsByIndex_49c9d0(void* self, float amount,
                                              int firstRow, int secondRow,
                                              float* out) {
    const unsigned count = At<unsigned short>(self, 0x04);
    const unsigned pad = (count + 1u) & ~1u;

    const float* first = reinterpret_cast<const float*>(
        static_cast<char*>(self) + 2u * (pad + 2u * count * firstRow + 4u));
    const float* second = reinterpret_cast<const float*>(
        static_cast<char*>(self) + 2u * (pad + 2u * count * secondRow + 4u));
    const unsigned short* index =
        &At<const unsigned short>(self, 0x08);

    unsigned entry = 0;
    while (entry < count) {
        out[index[entry]] =
            (second[entry] - Wide(first[entry])) * amount + first[entry];
        ++entry;
    }

    return reinterpret_cast<unsigned>(first + count);
}

// 0x0049C8F0. A key looked up in the object's row table: the whole part of the
// key names the row, and what is left over blends it with the next one. Below
// the first row the first row is answered outright and at or past the last one
// the last is; those two, and a key that lands exactly on a row, go through
// the plain scatter at 0x0049C990 rather than through the blend.
//
// The number of rows is a sixteen-bit field at +0x06, and the last row is one
// before it -- the same bias the original carries.
unsigned NFS_THISCALL SampleRowsByKey_49c8f0(void* self, float key,
                                             unsigned* out,
                                             unsigned char interpolate) {
    const int row = static_cast<int>(key);

    if (row < 0) {
        return nfs::sweep05::ScatterByIndexTable_49c990(self, 0, out);
    }

    const int last = static_cast<int>(At<unsigned short>(self, 0x06)) - 1;
    if (row >= last) {
        return nfs::sweep05::ScatterByIndexTable_49c990(
            self, static_cast<unsigned>(last), out);
    }

    const float fraction = key - static_cast<float>(row);
    if (fraction != Constant(NFS_AT_INT(sharedFloatZero)) && interpolate != 0) {
        return BlendRowsByIndex_49c9d0(self, fraction, row, row + 1,
                                       reinterpret_cast<float*>(out));
    }

    return nfs::sweep05::ScatterByIndexTable_49c990(
        self, static_cast<unsigned>(row), out);
}

// 0x0049C8D0. The same sample on the object hanging off +0x0C, with the flag
// taken from the byte at +0x10 of ours. Its own first argument is never read.
unsigned NFS_THISCALL SampleThroughChild_49c8d0(void* self, unsigned,
                                                float key, unsigned* out) {
    return SampleRowsByKey_49c8f0(At<void*>(self, 0x0c), key, out,
                                  At<unsigned char>(self, 0x10));
}

// 0x0049CB10. Three words handed to slot 0x0C of every child in the array at
// +0x0C, of which there are as many as the count at +0x10 says. The count is
// read again on every step, so a child that shortens the array is seen.
void NFS_THISCALL TellEveryChild_49cb10(void* self, unsigned first,
                                        unsigned second, unsigned third) {
    for (int index = 0; index < At<int>(self, 0x10); ++index) {
        void* const child = At<void* const*>(self, 0x0c)[index];
        Slot<void NFS_THISCALL(void*, unsigned, unsigned, unsigned)>(child,
                                                                    0x0c)(
            child, first, second, third);
    }
}

// ---------------------------------------------------------------------------
// 6. The animation pool, and the slots that only forward
// ---------------------------------------------------------------------------

// 0x0049D0E0. The pool taken from the allocator whose entry point is imported
// at 0x008EE4D0, under the name the game gives it, and the manager at
// 0x009117F4 told about it through slot 0x34. The size is kept at 0x00911358
// before the allocation and the block at 0x009117D0 after it.
void NFS_STDCALL CreatePool_49d0e0(int size) {
    Global<int>(NFS_AT(bss_00911358)) = size;

    void* const block =
        (*reinterpret_cast<void* (**)(int, const char*)>(NFS_AT_INT(data_008EE4D0)))(
            size, reinterpret_cast<const char*>(NFS_AT_INT(rdata_00895DA4)));

    void* const manager = ::nfs::anim::CurrentAnimationChannelManager();
    ::nfs::anim::AnimationPoolBase() = block;
    Global<unsigned short>(NFS_AT(bss_00911764)) = 0;
    Slot<void NFS_THISCALL(void*)>(manager, 0x34)(manager);
}

// 0x0049D120. The pool given back through the import at 0x008EE4D4, block
// first and size second.
void ReleasePool_49d120() {
    (*reinterpret_cast<void (**)(void*, int)>(NFS_AT_INT(data_008EE4D4)))(
        ::nfs::anim::AnimationPoolBase(), Global<int>(NFS_AT(bss_00911358)));
}

// 0x0049CF20. How much of the pool is left: the size at 0x00911358 less what
// slot 0x0C of the manager answers.
unsigned PoolRemaining_49cf20() {
    void* const manager = ::nfs::anim::CurrentAnimationChannelManager();
    const unsigned used =
        Slot<unsigned NFS_THISCALL(void*)>(manager, 0x0c)(manager);
    return Global<unsigned>(NFS_AT(bss_00911358)) - used;
}

// 0x0049D200. An item given back unless its kind at +0x08 is one of three the
// pool does not own. Otherwise slot 0 of the item is told to let go and the
// manager is handed the item along with its kind as a word.
void NFS_STDCALL ReleaseUnlessBorrowed_49d200(void* item) {
    const int kind = At<int>(item, 0x08);
    if (kind == 0x16 || kind == 0x17 || kind == 0x19) { return; }

    Slot<void NFS_THISCALL(void*, int)>(item, 0x00)(item, 0);

    void* const manager = ::nfs::anim::CurrentAnimationChannelManager();
    Slot<void NFS_THISCALL(void*, unsigned, void*)>(manager, 0x20)(
        manager, At<unsigned short>(item, 0x08), item);
}

// 0x0049CE50. Slot 0x2C reached with the second and third of three arguments;
// the first is dropped.
unsigned NFS_THISCALL ForwardTwoToSlot2c_49ce50(void* self, unsigned,
                                                unsigned first,
                                                unsigned second) {
    return Slot<unsigned NFS_THISCALL(void*, unsigned, unsigned)>(self, 0x2c)(
        self, first, second);
}

// 0x0049A2A0. Slot 0x24 reached with all three arguments and a fourth of zero.
unsigned NFS_THISCALL ForwardThreeToSlot24_49a2a0(void* self, unsigned first,
                                                  unsigned second,
                                                  unsigned third) {
    return Slot<unsigned NFS_THISCALL(void*, unsigned, unsigned, unsigned,
                                      unsigned)>(self, 0x24)(self, first,
                                                             second, third, 0);
}

// 0x00496BF0 and 0x00497A70, byte for byte the same body at two addresses.
// Slot 0x4C reached with the second argument, a zero, and the third; the first
// is dropped.
unsigned NFS_THISCALL ForwardTwoToSlot4c(void* self, unsigned, unsigned first,
                                         unsigned second) {
    return Slot<unsigned NFS_THISCALL(void*, unsigned, unsigned, unsigned)>(
        self, 0x4c)(self, first, 0, second);
}

// ---------------------------------------------------------------------------
// 7. Packed vertex deltas summed into a running pose
// ---------------------------------------------------------------------------
//
// A pose is a run of four-float slots, one per component; a frame of the
// animation is a run of three-byte packed quads, one per component, and the
// component count is the byte at +0x06 of the descriptor. Playing a range of
// frames forward means unpacking each one and adding it, and playing the same
// range backwards means unpacking it again and taking it away -- which is why
// the two bodies below are each other's mirror down to the sign.
//
// The three bytes are unpacked by 0x00496E40, which is already restored; the
// table it scales by is the object's own at +0x10 and steps thirty-two bytes
// per component.

// 0x00497180. Frames `from` up to but not including `to`, added.
void NFS_THISCALL AddPackedFrames_497180(void* self, const void* packed,
                                         const void* descriptor, int from,
                                         int to, float* sums) {
    const unsigned char* cursor =
        static_cast<const unsigned char*>(packed) +
        3u * ((static_cast<unsigned>(from) + 2u) *
              At<unsigned char>(descriptor, 0x06));

    if (from >= to) { return; }

    char* const table = static_cast<char*>(At<void*>(self, 0x10));

    for (int frame = to - from; frame != 0; --frame) {
        for (unsigned part = 0;
             part < At<unsigned char>(descriptor, 0x06); ++part) {
            float unpacked[4];
            nfs::math::UnpackSixBitQuad(
                cursor, reinterpret_cast<const float*>(table + 0x20u * part),
                unpacked);
            sums[4u * part + 0] = sums[4u * part + 0] + unpacked[0];
            sums[4u * part + 1] = sums[4u * part + 1] + unpacked[1];
            sums[4u * part + 2] = sums[4u * part + 2] + unpacked[2];
            sums[4u * part + 3] = sums[4u * part + 3] + unpacked[3];
            cursor += 3;
        }
    }
}

// 0x00497240. The same range played backwards and taken away. The cursor
// starts one quad past the end of frame `from` and walks down, and the
// components inside a frame are walked down too, so the two bodies visit the
// same quads in exactly the opposite order.
void NFS_THISCALL SubtractPackedFrames_497240(void* self, const void* packed,
                                              const void* descriptor, int from,
                                              int to, float* sums) {
    const unsigned parts = At<unsigned char>(descriptor, 0x06);
    const unsigned char* cursor =
        static_cast<const unsigned char*>(packed) +
        3u * ((static_cast<unsigned>(from) + 2u) * parts) - 3u;

    if (from - 1 < to) { return; }

    char* const table = static_cast<char*>(At<void*>(self, 0x10));

    for (int frame = from - to; frame != 0; --frame) {
        for (int part = static_cast<int>(At<unsigned char>(descriptor, 0x06)) - 1;
             part >= 0; --part) {
            float unpacked[4];
            nfs::math::UnpackSixBitQuad(
                cursor,
                reinterpret_cast<const float*>(table + 0x20 * part),
                unpacked);
            sums[4 * part + 0] = sums[4 * part + 0] - unpacked[0];
            sums[4 * part + 1] = sums[4 * part + 1] - unpacked[1];
            sums[4 * part + 2] = sums[4 * part + 2] - unpacked[2];
            sums[4 * part + 3] = sums[4 * part + 3] - unpacked[3];
            cursor -= 3;
        }
    }
}

// 0x00497430. The same sum as 0x00497180 with a mask over the components: the
// descriptor carries a byte per component at +0x0C naming the bit that governs
// it, and a component whose bit is clear is skipped. The cursor steps past its
// quad either way, so the skipped component still costs its three bytes.
void NFS_THISCALL AddMaskedPackedFrames_497430(void* self, const void* packed,
                                               const void* descriptor, int from,
                                               int to, float* sums,
                                               const unsigned* mask) {
    const unsigned char* const which =
        static_cast<const unsigned char*>(At<const void*>(descriptor, 0x0c));
    const unsigned char* cursor =
        static_cast<const unsigned char*>(packed) +
        3u * ((static_cast<unsigned>(from) + 2u) *
              At<unsigned char>(descriptor, 0x06));

    if (from >= to) { return; }

    for (int frame = to - from; frame != 0; --frame) {
        for (unsigned part = 0;
             part < At<unsigned char>(descriptor, 0x06); ++part) {
            const unsigned bit = which[part];
            if ((mask[bit >> 5] & (1u << (bit & 0x1fu))) != 0) {
                float unpacked[4];
                nfs::math::UnpackSixBitQuad(
                    cursor,
                    reinterpret_cast<const float*>(
                        static_cast<char*>(At<void*>(self, 0x10)) +
                        0x20u * part),
                    unpacked);
                sums[4u * part + 0] = sums[4u * part + 0] + unpacked[0];
                sums[4u * part + 1] = sums[4u * part + 1] + unpacked[1];
                sums[4u * part + 2] = sums[4u * part + 2] + unpacked[2];
                sums[4u * part + 3] = sums[4u * part + 3] + unpacked[3];
            }
            cursor += 3;
        }
    }
}

// 0x00497510. The mirror of the above, played backwards and taken away.
void NFS_THISCALL SubtractMaskedPackedFrames_497510(void* self,
                                                    const void* packed,
                                                    const void* descriptor,
                                                    int from, int to,
                                                    float* sums,
                                                    const unsigned* mask) {
    const unsigned char* const which =
        static_cast<const unsigned char*>(At<const void*>(descriptor, 0x0c));
    const unsigned char* cursor =
        static_cast<const unsigned char*>(packed) +
        3u * ((static_cast<unsigned>(from) + 2u) *
              At<unsigned char>(descriptor, 0x06)) - 3u;

    if (from - 1 < to) { return; }

    for (int frame = from - to; frame != 0; --frame) {
        for (int part = static_cast<int>(At<unsigned char>(descriptor, 0x06)) - 1;
             part >= 0; --part) {
            const unsigned bit = which[part];
            if ((mask[bit >> 5] & (1u << (bit & 0x1fu))) != 0) {
                float unpacked[4];
                nfs::math::UnpackSixBitQuad(
                    cursor,
                    reinterpret_cast<const float*>(
                        static_cast<char*>(At<void*>(self, 0x10)) +
                        0x20 * part),
                    unpacked);
                sums[4 * part + 0] = sums[4 * part + 0] - unpacked[0];
                sums[4 * part + 1] = sums[4 * part + 1] - unpacked[1];
                sums[4 * part + 2] = sums[4 * part + 2] - unpacked[2];
                sums[4 * part + 3] = sums[4 * part + 3] - unpacked[3];
            }
            cursor -= 3;
        }
    }
}
namespace {

// ---------------------------------------------------------------------------
// 8. Destructors that give one held block back
// ---------------------------------------------------------------------------
//
// Three of these, one shape. The object's table is set to the derived one on
// the way in and to the base one at 0x00895520 on the way out -- that is what
// MSVC emits for a destructor whose base has virtuals -- and whatever the
// object holds is given back to the manager at 0x009117F4 through slot 0x18.
//
// The exception frame each of them opens is not reproduced: it registers a
// handler at 0x0086AE58, 0x0086AE78 or 0x0086AE98 and writes a state word,
// and this module is built without unwinding. The `ret` operand is the same
// with or without it.

inline void ReleaseToManager(void* held) {
    void* const manager = ::nfs::anim::CurrentAnimationChannelManager();
    Slot<void NFS_THISCALL(void*, void*)>(manager, 0x18)(manager, held);
}

}  // namespace

// 0x00496B40 with table 0x00895868 and the block at +0x20, and 0x004970C0
// with table 0x008958B8 and the block at +0x10.
template <auto Table, unsigned Offset>
void NFS_THISCALL ReleaseOneAndRebase(void* self) {
    At<unsigned>(self, 0x00) = Table.Address();
    void* const held = At<void*>(self, Offset);
    if (held != nullptr) { ReleaseToManager(held); }
    At<unsigned>(self, 0x00) = NFS_AT(animationChannelDispatch);
}

// 0x004977E0. The same with three blocks rather than one -- and all three are
// inside the test on the first, which is the original's shape and not a
// reading of it: the branch at 0x00497810 jumps past all three releases.
void NFS_THISCALL ReleaseThreeAndRebase_4977e0(void* self) {
    At<unsigned>(self, 0x00) = NFS_AT(rdata_00895908);
    void* const held = At<void*>(self, 0x20);
    if (held != nullptr) {
        ReleaseToManager(held);
        ReleaseToManager(At<void*>(self, 0x28));
        ReleaseToManager(At<void*>(self, 0x2c));
    }
    At<unsigned>(self, 0x00) = NFS_AT(animationChannelDispatch);
}

// 0x00497600. 0x004972F0 with the same component mask 0x00497430 uses: the
// byte at +0x0C of the descriptor names a bit per component, and a component
// whose bit is clear is left as it was. Both halves of the body skip the same
// way, and both walk their cursors past the skipped component regardless.
void NFS_THISCALL RebuildMaskedPoseForKey_497600(void* self,
                                                 const void* descriptor,
                                                 int key, int block, int frame,
                                                 const unsigned* mask) {
    auto* const obj = static_cast<::nfs::anim::Class_008958B8*>(self);
    if (key == obj->field_28) { return; }

    const unsigned char* const which =
        static_cast<const unsigned char*>(At<const void*>(descriptor, 0x0c));
    const int shifted = key >> At<unsigned char>(descriptor, 0x10);
    const unsigned char* cursor =
        static_cast<const unsigned char*>(At<const void*>(self, 0x14)) +
        obj->field_18 * shifted;
    const unsigned parts = At<unsigned char>(descriptor, 0x06);

    if (shifted != block) {
        if (parts == 0) {
            obj->field_28 = key;
            return;
        }
        unsigned offset = 0;
        for (unsigned part = 0;
             part < At<unsigned char>(descriptor, 0x06); ++part) {
            const unsigned bit = which[part];
            if ((mask[bit >> 5] & (1u << (bit & 0x1fu))) != 0) {
                nfs::math::UnpackTwelveBitQuad(
                    cursor, &At<float>(At<void*>(self, 0x30), offset));
            }
            cursor += 6;
            offset += 0x10;
        }
        obj->field_28 = key;
        return;
    }

    cursor += 3u * ((static_cast<unsigned>(frame) + 2u) * parts);
    if (parts == 0) {
        obj->field_28 = key;
        return;
    }

    unsigned offset = 0;
    unsigned tableOffset = 0;
    for (unsigned part = 0; part < At<unsigned char>(descriptor, 0x06);
         ++part) {
        const unsigned bit = which[part];
        if ((mask[bit >> 5] & (1u << (bit & 0x1fu))) != 0) {
            float unpacked[4];
            nfs::math::UnpackSixBitQuad(
                cursor,
                reinterpret_cast<const float*>(
                    static_cast<char*>(At<void*>(self, 0x10)) + tableOffset),
                unpacked);

            At<float>(At<void*>(self, 0x30), offset + 0x0) =
                unpacked[0] +
                Wide(At<float>(At<void*>(self, 0x24), offset + 0x0));
            At<float>(At<void*>(self, 0x30), offset + 0x4) =
                unpacked[1] +
                Wide(At<float>(At<void*>(self, 0x24), offset + 0x4));
            At<float>(At<void*>(self, 0x30), offset + 0x8) =
                unpacked[2] +
                Wide(At<float>(At<void*>(self, 0x24), offset + 0x8));
            At<float>(At<void*>(self, 0x30), offset + 0xc) =
                unpacked[3] +
                Wide(At<float>(At<void*>(self, 0x24), offset + 0xc));
        }
        cursor += 3;
        offset += 0x10;
        tableOffset += 0x20;
    }

    obj->field_28 = key;
}

// ---------------------------------------------------------------------------
// 11. Reading one byte-quantised channel at a position
// ---------------------------------------------------------------------------

// 0x0049D640, slot three of the table at 0x00895AC8. The position is wrapped
// into the channel's own length only when bit one of the byte at +0x08 says
// the channel repeats; the two wraps are written apart because the original
// divides by the integer count on the way down and by its float on the way up.
//
// The first argument is never read. It has a slot in the frame and nothing
// touches it, on any of the three paths.
void NFS_THISCALL SampleByteChannel_49d640(void* self, int unused, float where,
                                           float* out) {
    (void)unused;

    const void* const channel = At<const void*>(self, 0x0c);
    const int last = At<unsigned short>(channel, 0x04) - 1;

    long double position = where;
    if ((At<unsigned char>(channel, 0x08) & 2) != 0) {
        if (where < Constant(NFS_AT_INT(sharedFloatZero))) {
            const int whole = static_cast<int>(Wide(where) / last) * last;
            position = last - (Wide(where) - whole);
        } else if (where > static_cast<float>(last)) {
            const int whole =
                static_cast<int>((Wide(where) - static_cast<float>(last)) /
                                 static_cast<float>(last)) *
                last;
            position = (Wide(where) - static_cast<float>(last)) - whole;
        }
    }

    const int stride = At<unsigned char>(self, 0x15);
    const int index = static_cast<int>(position) / stride;
    const long double fraction = (position - stride * index) / stride;

    unsigned pick = At<unsigned char>(channel, 0x09);
    if (pick < 2) { pick = 2; }

    const unsigned char* const bytes =
        static_cast<const unsigned char*>(channel);
    const long double nearer = bytes[pick + index + 0x0a] *
                                   Wide(Constant(NFS_AT_INT(rdata_00895B18))) -
                               Constant(NFS_AT_INT(sharedDegreesPerHalfTurn));
    *out = nearer;

    const int lastIndex = last / At<unsigned char>(self, 0x15) + 1;
    unsigned second = At<unsigned char>(channel, 0x09);
    if (second < 2) { second = 2; }

    if (index < lastIndex) {
        const long double further = bytes[second + index + 0x0b] *
                                        Wide(Constant(NFS_AT_INT(rdata_00895B18))) -
                                    Constant(NFS_AT_INT(sharedDegreesPerHalfTurn));
        *out = further * fraction + (Constant(NFS_AT_INT(sharedUnitAndBaseInterface)) - fraction) * nearer;
    } else {
        const long double further = bytes[second + index + 0x09] *
                                        Wide(Constant(NFS_AT_INT(rdata_00895B18))) -
                                    Constant(NFS_AT_INT(sharedDegreesPerHalfTurn));
        *out = (fraction + Constant(NFS_AT_INT(sharedUnitAndBaseInterface))) * nearer - further * fraction;
    }
}

// ---------------------------------------------------------------------------
// 13. Handing a step to one or both halves
// ---------------------------------------------------------------------------

// 0x00498DC0, slot twenty-three of the table at 0x00895908. The second value
// picks which of the two children at +0x0C and +0x10 hears about the step:
// at or below the mark at +0x1C only the first, at or above the mark at +0x20
// only the second, and between them the word at +0x28 decides -- zero the
// first, one the second, anything else both. Each child is given the two
// values with its own mark taken off.
void NFS_THISCALL FeedActiveHalves_498dc0(void* self, float first, float second,
                                          void* context) {
    using Advance = void NFS_THISCALL(void*, float, float, void*);

    if (second <= At<float>(self, 0x1c)) {
        void* const child = At<void*>(self, 0x0c);
        Slot<Advance>(child, 0x0c)(child, first - Wide(At<float>(self, 0x14)),
                                   second - Wide(At<float>(self, 0x14)),
                                   context);
        return;
    }

    if (second < At<float>(self, 0x20)) {
        const int mode = At<int>(self, 0x28);
        if (mode == 0) {
            void* const child = At<void*>(self, 0x0c);
            Slot<Advance>(child, 0x0c)(
                child, first - Wide(At<float>(self, 0x14)),
                second - Wide(At<float>(self, 0x14)), context);
            return;
        }
        if (mode != 1) {
            void* const nearer = At<void*>(self, 0x0c);
            Slot<Advance>(nearer, 0x0c)(
                nearer, first - Wide(At<float>(self, 0x14)),
                second - Wide(At<float>(self, 0x14)), context);

            void* const further = At<void*>(self, 0x10);
            Slot<Advance>(further, 0x0c)(
                further, first - Wide(At<float>(self, 0x18)),
                second - Wide(At<float>(self, 0x18)), context);
            return;
        }
    }

    void* const child = At<void*>(self, 0x10);
    Slot<Advance>(child, 0x0c)(child, first - Wide(At<float>(self, 0x18)),
                               second - Wide(At<float>(self, 0x18)), context);
}

// 0x0049D140, slot twenty-five of the table at 0x00895528. The word the item
// carries picks the owner: twenty-two and twenty-three sit twenty-four bytes
// ahead of the item, twenty-five sixteen, and anything else has no owner yet
// and one is taken from the manager at 0x009117F4 by the item's own word.
// Whichever it is hears about the item through slot 0x40 and is the answer.
//
// The original reads its one argument off the stack and never touches ecx,
// which is why this is spelled stdcall: a caller passing an object there
// loses nothing.
void* NFS_STDCALL AdoptIntoOwner_49d140(void* item) {
    using Adopt = void NFS_THISCALL(void*, void*);
    using Make = void* NFS_THISCALL(void*, unsigned);

    auto* const record = static_cast<anim::AnimationChannelRecord*>(item);
    unsigned short code;
    record->CopyKind(&code);

    if (code == 0x16 || code == 0x17) {
        void* const owner = static_cast<char*>(item) - 0x18;
        Slot<Adopt>(owner, 0x40)(owner, item);
        return owner;
    }

    if (code == 0x19) {
        void* const owner = static_cast<char*>(item) - 0x10;
        Slot<Adopt>(owner, 0x40)(owner, item);
        return owner;
    }

    unsigned short kind;
    record->CopyKind(&kind);

    void* const manager = ::nfs::anim::CurrentAnimationChannelManager();
    void* const fresh = Slot<Make>(manager, 0x28)(manager, kind);
    Slot<Adopt>(fresh, 0x40)(fresh, item);
    return fresh;
}

// ---------------------------------------------------------------------------
// 15. The three-component sibling of the entry tables
// ---------------------------------------------------------------------------

// 0x004968E0. 0x00495980 over records of thirty-six bytes instead of twelve:
// three of everything, laid into forty-eight-byte entries. The three plain
// words go in first, then the three spans scaled in place, then the three
// differences built from the record's own unscaled span, and the three tails
// scaled twice. The original writes them interleaved by component, and that
// order is kept because each field is read back from the entry right after it
// is written. The span goes in as a word and is read back as a float, so the
// word goes through StoreWord: written with `At<int>`, GCC dropped the store
// as dead and scaled whatever the manager's block held (arrest cut-scene).
void NFS_THISCALL EAGL4Anim_FnDeltaF3_InitBuffersAsRequired(void* self) {
    auto* const obj = static_cast<::nfs::anim::Class_00895818*>(self);
    void* const source = obj->field_c;
    if (At<unsigned short>(source, 0x0e) == 0) { return; }

    using Take = void* NFS_THISCALL(void*, unsigned);

    void* first = Slot<Take>(::nfs::anim::CurrentAnimationChannelManager(), 0x14)(
        ::nfs::anim::CurrentAnimationChannelManager(), At<unsigned short>(source, 0x0e) << 4);
    At<void*>(self, 0x18) = first;
    obj->field_14 = first;

    void* second = Slot<Take>(::nfs::anim::CurrentAnimationChannelManager(), 0x14)(
        ::nfs::anim::CurrentAnimationChannelManager(), At<unsigned short>(source, 0x0e) << 4);
    At<void*>(self, 0x24) = second;
    obj->field_20 = second;

    void* wide = Slot<Take>(::nfs::anim::CurrentAnimationChannelManager(), 0x14)(
        ::nfs::anim::CurrentAnimationChannelManager(),
        (At<unsigned short>(source, 0x0e) * 3u) << 4);
    At<void*>(self, 0x2c) = wide;

    if (At<unsigned short>(source, 0x0e) == 0) { return; }

    const char* record = static_cast<const char*>(source) + 0x14;
    unsigned base = 0;

    for (unsigned entry = 0; entry < At<unsigned short>(source, 0x0e);
         ++entry) {
        const float spanFirst = *reinterpret_cast<const float*>(record + 0x0c);
        const float spanSecond = *reinterpret_cast<const float*>(record + 0x10);
        const float spanThird = *reinterpret_cast<const float*>(record + 0x14);

        At<int>(At<void*>(self, 0x2c), base + 0x00) =
            *reinterpret_cast<const int*>(record + 0x00);
        ::nfs::StoreWord(At<void*>(self, 0x2c), base + 0x0c,
                         *reinterpret_cast<const int*>(record + 0x0c));
        At<float>(At<void*>(self, 0x2c), base + 0x0c) =
            At<float>(At<void*>(self, 0x2c), base + 0x0c) *
            Constant(NFS_AT_INT(sharedFloat0p000015259022));
        At<float>(At<void*>(self, 0x2c), base + 0x18) =
            *reinterpret_cast<const unsigned short*>(record + 0x18) *
                Wide(spanFirst) * Constant(NFS_AT_INT(sharedFloat0p000030518044)) -
            spanFirst;
        At<float>(At<void*>(self, 0x2c), base + 0x24) =
            *reinterpret_cast<const unsigned short*>(record + 0x1e) *
            Wide(spanFirst) * Constant(NFS_AT_INT(sharedFloat0p000030518044));
        At<float>(At<void*>(self, 0x2c), base + 0x24) =
            At<float>(At<void*>(self, 0x2c), base + 0x24) *
            Constant(NFS_AT_INT(animationByteScale));

        At<int>(At<void*>(self, 0x2c), base + 0x04) =
            *reinterpret_cast<const int*>(record + 0x04);
        ::nfs::StoreWord(At<void*>(self, 0x2c), base + 0x10,
                         *reinterpret_cast<const int*>(record + 0x10));
        At<float>(At<void*>(self, 0x2c), base + 0x10) =
            At<float>(At<void*>(self, 0x2c), base + 0x10) *
            Constant(NFS_AT_INT(sharedFloat0p000015259022));
        At<float>(At<void*>(self, 0x2c), base + 0x1c) =
            *reinterpret_cast<const unsigned short*>(record + 0x1a) *
                Wide(spanSecond) * Constant(NFS_AT_INT(sharedFloat0p000030518044)) -
            spanSecond;
        At<float>(At<void*>(self, 0x2c), base + 0x28) =
            *reinterpret_cast<const unsigned short*>(record + 0x20) *
            Wide(spanSecond) * Constant(NFS_AT_INT(sharedFloat0p000030518044));
        At<float>(At<void*>(self, 0x2c), base + 0x28) =
            At<float>(At<void*>(self, 0x2c), base + 0x28) *
            Constant(NFS_AT_INT(animationByteScale));

        At<int>(At<void*>(self, 0x2c), base + 0x08) =
            *reinterpret_cast<const int*>(record + 0x08);
        ::nfs::StoreWord(At<void*>(self, 0x2c), base + 0x14,
                         *reinterpret_cast<const int*>(record + 0x14));
        At<float>(At<void*>(self, 0x2c), base + 0x14) =
            At<float>(At<void*>(self, 0x2c), base + 0x14) *
            Constant(NFS_AT_INT(sharedFloat0p000015259022));
        At<float>(At<void*>(self, 0x2c), base + 0x20) =
            *reinterpret_cast<const unsigned short*>(record + 0x1c) *
                Wide(spanThird) * Constant(NFS_AT_INT(sharedFloat0p000030518044)) -
            spanThird;
        At<float>(At<void*>(self, 0x2c), base + 0x2c) =
            *reinterpret_cast<const unsigned short*>(record + 0x22) *
            Wide(spanThird) * Constant(NFS_AT_INT(sharedFloat0p000030518044));
        At<float>(At<void*>(self, 0x2c), base + 0x2c) =
            At<float>(At<void*>(self, 0x2c), base + 0x2c) *
            Constant(NFS_AT_INT(animationByteScale));

        record += 0x24;
        base += 0x30;
    }
}

// ---------------------------------------------------------------------------
// 16. Two rotations built from one packed record
// ---------------------------------------------------------------------------

// 0x00497860. Runs once: the pointer at +0x24 is both the answer and the
// guard. Three blocks of sixteen bytes an entry come from the manager, the
// cursor at +0x10 is set past the fourteen-byte header block, and every entry
// is read through 0x00494BC0 and turned into two rotations.
//
// The byte the reader leaves at +0x18 of its record picks how: nought puts
// the first rotation at rest and builds the second from the two angles as the
// second and third of three; one splits them, the first angle alone into the
// first rotation and the second alone into the second; anything else builds
// the first rotation from both and leaves the second at rest.
void NFS_THISCALL BuildEntryRotations_497860(void* self) {
    auto* const obj = static_cast<::nfs::anim::Class_00895908*>(self);
    if (At<void*>(self, 0x24) != nullptr) { return; }

    using Take = void* NFS_THISCALL(void*, unsigned);

    const void* const header = At<const void*>(self, 0x0c);
    char* const cursor = static_cast<char*>(obj->field_c) + 0x10;

    At<void*>(self, 0x14) =
        cursor + At<unsigned char>(header, 0x06) * 0x0e;

    At<unsigned>(self, 0x18) =
        (((1u << At<unsigned char>(header, 0x07)) + 1u) *
             At<unsigned char>(header, 0x06) +
         1u) &
        ~1u;

    void* const held = Slot<Take>(::nfs::anim::CurrentAnimationChannelManager(), 0x14)(
        ::nfs::anim::CurrentAnimationChannelManager(), At<unsigned char>(header, 0x06) << 4);
    At<void*>(self, 0x20) = held;
    At<void*>(self, 0x24) = held;
    At<void*>(self, 0x10) = cursor;

    At<void*>(self, 0x28) = Slot<Take>(::nfs::anim::CurrentAnimationChannelManager(), 0x14)(
        ::nfs::anim::CurrentAnimationChannelManager(), At<unsigned char>(header, 0x06) << 4);
    At<void*>(self, 0x2c) = Slot<Take>(::nfs::anim::CurrentAnimationChannelManager(), 0x14)(
        ::nfs::anim::CurrentAnimationChannelManager(), At<unsigned char>(header, 0x06) << 4);

    if (At<unsigned char>(header, 0x06) == 0) { return; }

    unsigned reading = 0;
    unsigned offset = 0;

    for (int entry = 0; entry < At<unsigned char>(header, 0x06); ++entry) {
        float sampled[7];
        nfs::math::UnpackSixteenBitFields(
            static_cast<const char*>(At<const void*>(self, 0x10)) + reading,
            sampled);

        const unsigned kind =
            *(reinterpret_cast<const unsigned char*>(sampled) + 0x18);

        if (kind == 0) {
            At<int>(At<void*>(self, 0x28), offset + 0x00) = 0;
            At<int>(At<void*>(self, 0x28), offset + 0x04) = 0;
            At<int>(At<void*>(self, 0x28), offset + 0x08) = 0;
            At<unsigned>(At<void*>(self, 0x28), offset + 0x0c) = 0x3f800000u;

            const float turn[3] = {0.0f, sampled[0], sampled[1]};
            nfs::math::QuaternionFromEulerAngles(
                turn, &At<float>(At<void*>(self, 0x2c), offset));
        } else if (kind == 1) {
            const float lead[3] = {sampled[0], 0.0f, 0.0f};
            nfs::math::QuaternionFromEulerAngles(
                lead, &At<float>(At<void*>(self, 0x28), offset));

            const float tail[3] = {0.0f, 0.0f, sampled[1]};
            nfs::math::QuaternionFromEulerAngles(
                tail, &At<float>(At<void*>(self, 0x2c), offset));
        } else {
            const float turn[3] = {sampled[0], sampled[1], 0.0f};
            nfs::math::QuaternionFromEulerAngles(
                turn, &At<float>(At<void*>(self, 0x28), offset));

            At<int>(At<void*>(self, 0x2c), offset + 0x00) = 0;
            At<int>(At<void*>(self, 0x2c), offset + 0x04) = 0;
            At<int>(At<void*>(self, 0x2c), offset + 0x08) = 0;
            At<unsigned>(At<void*>(self, 0x2c), offset + 0x0c) = 0x3f800000u;
        }

        reading += 0x0e;
        offset += 0x10;
    }
}

// ---------------------------------------------------------------------------
// 17. Looking for where a sampled curve crosses a value
// ---------------------------------------------------------------------------

// 0x0049A8E0, slot five of the table at 0x00895B20. The curve is asked for
// its value at nought, one, two and so on through slot 0x1C of our own table;
// the number of steps comes from the two marks at +0x40 and +0x44 and the
// share at +0x28, doubled, and is cut down to the third word of the range
// when that word is positive and smaller.
//
// A step whose two ends straddle the wanted value, and whose direction agrees
// with the sign in the second word of the range, ends the search: the answer
// is that step less one plus where between the two ends the value falls, or
// a half when both ends are the same. Failing that the answer is the step
// whose value came nearest. The answer is always yes.
bool NFS_THISCALL FindNearestCrossing_49a8e0(void* self, const float* range,
                                             float* answer) {
    auto* const obj = static_cast<::nfs::anim::BlendedClipSampler*>(self);
    using Sample = void NFS_THISCALL(void*, float, float*);

    long double doubled =
        (obj->field_44 - Wide(obj->field_40)) *
            At<float>(self, 0x28) +
        obj->field_40;
    doubled = doubled + doubled;
    int steps = static_cast<int>(doubled);

    const float wanted = range[0];
    const float direction = range[1];

    if (range[2] > Constant(NFS_AT_INT(sharedFloatZero)) &&
        static_cast<long double>(steps) > range[2]) {
        steps = static_cast<int>(range[2]) + 1;
    }

    float sample = 0.0f;
    Slot<Sample>(self, 0x1c)(self, 0.0f, &sample);

    float previous = sample;
    float nearest = Wide(wanted) - sample;
    if (nearest < Constant(NFS_AT_INT(sharedFloatZero))) {
        nearest = Wide(nearest) * Constant(NFS_AT_INT(earlySharedFloatNegativeOne));
    }

    int nearestStep = 0;

    for (int step = 1; step < steps; ++step) {
        Slot<Sample>(self, 0x1c)(self, static_cast<float>(step), &sample);

        if (!(previous > wanted) && !(wanted > sample) &&
            Wide(direction) * (Wide(sample) - previous) >=
                Constant(NFS_AT_INT(sharedFloatZero))) {
            const long double reach = Wide(sample) - previous;
            if (reach == Constant(NFS_AT_INT(sharedFloatZero))) {
                *answer = (step - 1) + Wide(Constant(NFS_AT_INT(sharedGeneralHalf)));
            } else {
                *answer = (Wide(wanted) - previous) / reach + (step - 1);
            }
            return true;
        }

        long double gap = Wide(wanted) - sample;
        if (gap < Constant(NFS_AT_INT(sharedFloatZero))) {
            gap = gap * Constant(NFS_AT_INT(earlySharedFloatNegativeOne));
        }
        if (gap < nearest) {
            nearest = gap;
            nearestStep = step;
        }

        previous = sample;
    }

    *answer = static_cast<float>(nearestStep);
    return true;
}

}  // namespace nfs::sweep39

NFS_BIND_CODE(0x0049ccb0, nfs::sweep39::WrapIntoRange_49ccb0);
NFS_DIAGNOSTIC_CODE(0x0049ccb0, nfs::sweep39::WrapIntoRange_49ccb0);
NFS_BIND_CODE(0x0049cd90, nfs::sweep39::WrapOneAndDispatch2_49cd90);
NFS_DIAGNOSTIC_CODE(0x0049cd90, nfs::sweep39::WrapOneAndDispatch2_49cd90);
NFS_BIND_CODE(0x0049cd60, nfs::sweep39::WrapOneAndDispatch3_49cd60);
NFS_DIAGNOSTIC_CODE(0x0049cd60, nfs::sweep39::WrapOneAndDispatch3_49cd60);
NFS_BIND_CODE(0x0049cc70, nfs::sweep39::WrapTwoAndDispatch3_49cc70);
NFS_DIAGNOSTIC_CODE(0x0049cc70, nfs::sweep39::WrapTwoAndDispatch3_49cc70);
NFS_BIND_CODE(0x0049cd20, nfs::sweep39::WrapTwoAndDispatch4_49cd20);
NFS_DIAGNOSTIC_CODE(0x0049cd20, nfs::sweep39::WrapTwoAndDispatch4_49cd20);
NFS_BIND_CODE(0x0049abb0, nfs::sweep39::TurnPlanarPointInPlace<0x58u>);
NFS_DIAGNOSTIC_CODE(0x0049abb0, nfs::sweep39::TurnPlanarPointInPlace<0x58u>);
NFS_BIND_CODE(0x0049c620, nfs::sweep39::TurnPlanarPointInPlace<0x48u>);
NFS_DIAGNOSTIC_CODE(0x0049c620, nfs::sweep39::TurnPlanarPointInPlace<0x48u>);
NFS_BIND_CODE(0x00499710, nfs::sweep39::ReadTwoQuaternionsAndBlend_499710);
NFS_DIAGNOSTIC_CODE(0x00499710, nfs::sweep39::ReadTwoQuaternionsAndBlend_499710);
NFS_BIND_CODE(0x0049dc20, nfs::sweep39::SignatureCodesToReaders_49dc20);
NFS_DIAGNOSTIC_CODE(0x0049dc20, nfs::sweep39::SignatureCodesToReaders_49dc20);
NFS_BIND_CODE(0x0049ddd0, nfs::sweep39::DecodeSignatureFrame_49ddd0);
NFS_DIAGNOSTIC_CODE(0x0049ddd0, nfs::sweep39::DecodeSignatureFrame_49ddd0);
NFS_BIND_CODE(0x0049dac0, nfs::sweep39::BlendSignatureFrames_49dac0);
NFS_DIAGNOSTIC_CODE(0x0049dac0, nfs::sweep39::BlendSignatureFrames_49dac0);
NFS_BIND_CODE(0x0049c9d0, nfs::sweep39::BlendRowsByIndex_49c9d0);
NFS_DIAGNOSTIC_CODE(0x0049c9d0, nfs::sweep39::BlendRowsByIndex_49c9d0);
NFS_BIND_CODE(0x0049c8f0, nfs::sweep39::SampleRowsByKey_49c8f0);
NFS_DIAGNOSTIC_CODE(0x0049c8f0, nfs::sweep39::SampleRowsByKey_49c8f0);
NFS_BIND_CODE(0x0049c8d0, nfs::sweep39::SampleThroughChild_49c8d0);
NFS_DIAGNOSTIC_CODE(0x0049c8d0, nfs::sweep39::SampleThroughChild_49c8d0);
NFS_BIND_CODE(0x0049cb10, nfs::sweep39::TellEveryChild_49cb10);
NFS_DIAGNOSTIC_CODE(0x0049cb10, nfs::sweep39::TellEveryChild_49cb10);
NFS_BIND_CODE(0x0049d0e0, nfs::sweep39::CreatePool_49d0e0);
NFS_DIAGNOSTIC_CODE(0x0049d0e0, nfs::sweep39::CreatePool_49d0e0);
NFS_BIND_CODE(0x0049d120, nfs::sweep39::ReleasePool_49d120);
NFS_DIAGNOSTIC_CODE(0x0049d120, nfs::sweep39::ReleasePool_49d120);
NFS_BIND_CODE(0x0049cf20, nfs::sweep39::PoolRemaining_49cf20);
NFS_DIAGNOSTIC_CODE(0x0049cf20, nfs::sweep39::PoolRemaining_49cf20);
NFS_BIND_CODE(0x0049d200, nfs::sweep39::ReleaseUnlessBorrowed_49d200);
NFS_DIAGNOSTIC_CODE(0x0049d200, nfs::sweep39::ReleaseUnlessBorrowed_49d200);
NFS_BIND_CODE(0x0049ce50, nfs::sweep39::ForwardTwoToSlot2c_49ce50);
NFS_DIAGNOSTIC_CODE(0x0049ce50, nfs::sweep39::ForwardTwoToSlot2c_49ce50);
NFS_BIND_CODE(0x0049a2a0, nfs::sweep39::ForwardThreeToSlot24_49a2a0);
NFS_DIAGNOSTIC_CODE(0x0049a2a0, nfs::sweep39::ForwardThreeToSlot24_49a2a0);
NFS_BIND_CODE(0x004947c0, nfs::sweep39::ForwardThreeToSlot24_49a2a0);
NFS_DIAGNOSTIC_CODE(0x004947c0, nfs::sweep39::ForwardThreeToSlot24_49a2a0);
NFS_BIND_CODE(0x00496bf0, nfs::sweep39::ForwardTwoToSlot4c);
NFS_DIAGNOSTIC_CODE(0x00496bf0, nfs::sweep39::ForwardTwoToSlot4c);
NFS_BIND_CODE(0x00497a70, nfs::sweep39::ForwardTwoToSlot4c);
NFS_DIAGNOSTIC_CODE(0x00497a70, nfs::sweep39::ForwardTwoToSlot4c);
NFS_BIND_CODE(0x00497180, nfs::sweep39::AddPackedFrames_497180);
NFS_DIAGNOSTIC_CODE(0x00497180, nfs::sweep39::AddPackedFrames_497180);
NFS_BIND_CODE(0x00497240, nfs::sweep39::SubtractPackedFrames_497240);
NFS_DIAGNOSTIC_CODE(0x00497240, nfs::sweep39::SubtractPackedFrames_497240);
NFS_BIND_CODE(0x00497430, nfs::sweep39::AddMaskedPackedFrames_497430);
NFS_DIAGNOSTIC_CODE(0x00497430, nfs::sweep39::AddMaskedPackedFrames_497430);
NFS_BIND_CODE(0x00497510, nfs::sweep39::SubtractMaskedPackedFrames_497510);
NFS_DIAGNOSTIC_CODE(0x00497510, nfs::sweep39::SubtractMaskedPackedFrames_497510);
NFS_BIND_CODE(0x00496b40, nfs::sweep39::ReleaseOneAndRebase<NFS_COPY_LOCATION(rdata_00895868), 0x20u>);
NFS_DIAGNOSTIC_CODE(0x00496b40, nfs::sweep39::ReleaseOneAndRebase<NFS_COPY_LOCATION(rdata_00895868), 0x20u>);
NFS_BIND_CODE(0x004970c0, nfs::sweep39::ReleaseOneAndRebase<NFS_COPY_LOCATION(rdata_00895868, 0x50), 0x10u>);
NFS_DIAGNOSTIC_CODE(0x004970c0, nfs::sweep39::ReleaseOneAndRebase<NFS_COPY_LOCATION(rdata_00895868, 0x50), 0x10u>);
NFS_BIND_CODE(0x004977e0, nfs::sweep39::ReleaseThreeAndRebase_4977e0);
NFS_DIAGNOSTIC_CODE(0x004977e0, nfs::sweep39::ReleaseThreeAndRebase_4977e0);
NFS_BIND_CODE(0x00497600, nfs::sweep39::RebuildMaskedPoseForKey_497600);
NFS_DIAGNOSTIC_CODE(0x00497600, nfs::sweep39::RebuildMaskedPoseForKey_497600);
NFS_BIND_CODE(0x0049d640, nfs::sweep39::SampleByteChannel_49d640);
NFS_DIAGNOSTIC_CODE(0x0049d640, nfs::sweep39::SampleByteChannel_49d640);
NFS_BIND_CODE(0x00498dc0, nfs::sweep39::FeedActiveHalves_498dc0);
NFS_DIAGNOSTIC_CODE(0x00498dc0, nfs::sweep39::FeedActiveHalves_498dc0);
NFS_BIND_CODE(0x0049d140, nfs::sweep39::AdoptIntoOwner_49d140);
NFS_DIAGNOSTIC_CODE(0x0049d140, nfs::sweep39::AdoptIntoOwner_49d140);
NFS_BIND_CODE(0x004968e0, nfs::sweep39::EAGL4Anim_FnDeltaF3_InitBuffersAsRequired);
NFS_DIAGNOSTIC_CODE(0x004968e0, nfs::sweep39::EAGL4Anim_FnDeltaF3_InitBuffersAsRequired);
NFS_BIND_CODE(0x00497860, nfs::sweep39::BuildEntryRotations_497860);
NFS_DIAGNOSTIC_CODE(0x00497860, nfs::sweep39::BuildEntryRotations_497860);
NFS_BIND_CODE(0x0049a8e0, nfs::sweep39::FindNearestCrossing_49a8e0);
NFS_DIAGNOSTIC_CODE(0x0049a8e0, nfs::sweep39::FindNearestCrossing_49a8e0);
