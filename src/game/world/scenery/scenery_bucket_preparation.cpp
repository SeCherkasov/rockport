#include "game/math/scalar/integer_conversion.h"
#include "core/original_data/shared/scene_visibility_override.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/world/scenery/grandscenerycullinfo.h"
#include "game/world/scenery/scenery_bucket_mode.h"
#include "game/time/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"
#include <bit>

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
void NFS_THISCALL CullView_731b10(void* self, void* view);
}  // namespace nfs::world



// One body: 0x00731B80, the pass that refills the object's array of records
// from what each record points at and then walks the array a second time
// through 0x00731B10.
//
// The object is the array: element `i` is at the object's own base plus
// `i * 0xD0`, and the four words the body keeps for itself sit at +0x9C0
// (how many elements are live), +0x9C4, +0x9C8 and +0x9CC -- which is exactly
// where twelve elements of 0xD0 end.
//
// Both loops re-read the count out of +0x9C0 on every turn, as the original
// does, and neither runs at all when it is not positive.
//
// The first loop copies six values out of the thing at +0x80 of the element
// and then decides whether the element gets a cell number or the -1 that says
// it has none. Five separate tests can take the cell away, and any one of them
// is enough; the -1 is written before the last of them is even asked, and
// overwritten afterwards when nothing took it.
//
// One of the six values is copied as a word and read back as a float. That is
// the original's own doing -- `mov ecx,[eax+0x40]` and `mov [esi-0x14],ecx`
// move a float with an integer register, and `fld [esi-0x14]` reads the same
// four bytes back -- and it is two types at one address for us. StoreWord is
// what makes the later reads see it; written as `At<unsigned>`, at -O3 the
// compiler is entitled to hold the float reads to what the field had before.

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// The length below never leaves the register stack in the original -- every
// step of it is an `fmul`, an `fadd` or the `fsqrt`, and the comparison takes
// st(0) straight -- so it is eighty bits wide the whole way. Naming the type
// is not enough to make it so: both halves of a product of two floats are
// float, and GCC is free to keep the product narrow. The widening has to be
// in the operand.
inline long double Wide(float value) { return value; }

inline long double SquareRoot(long double value) {
    long double result;
    __asm__("fsqrt" : "=t"(result) : "0"(value));
    return result;
}


// 0x00731B10, the original's: thiscall with the element as its one stack
// argument, `ret 0x4`.
using StepFn = void NFS_THISCALL(void* self, void* element);

// The element, at the offsets this body reads and writes.
constexpr unsigned kElementStride = 0xd0;
constexpr unsigned kSource = 0x80;

// The object's own four words, past the last element.
constexpr unsigned kLiveCount = 0x9c0;

constexpr unsigned kSceneryBucketCapacity = 5000;
alignas(8) constinit SceneryBucketItem sceneryBucketItems[kSceneryBucketCapacity]{};
static_assert(sizeof(sceneryBucketItems) == 60000);

void* SceneryBucketBegin() {
    return ::nfs::Opaque(static_cast<void*>(sceneryBucketItems));
}

void* SceneryBucketLimit() {
    return ::nfs::Opaque(static_cast<void*>(sceneryBucketItems + kSceneryBucketCapacity));
}

}  // namespace

// 0x00731B80. thiscall, nothing on the stack, plain `ret`.
void GrandSceneryCullInfo::PrepareBuckets() {
    void* const self = this;
    auto* const grandSceneryCullInfo = static_cast<GrandSceneryCullInfo*>(self);
    grandSceneryCullInfo->field_9c4 = SceneryBucketBegin();
    grandSceneryCullInfo->field_9c8 = SceneryBucketBegin();

    const int live = At<int>(self, kLiveCount);
    grandSceneryCullInfo->field_9cc = SceneryBucketLimit();

    if (live > 0) {
        int index = 0;
        do {
            unsigned char* const element =
                static_cast<unsigned char*>(self) +
                static_cast<unsigned>(index) * kElementStride;

            // The word at +0x80 is read afresh for each of the three groups
            // below, which is how the original reads it.
            void* const first = At<void*>(At<void*>(element, kSource), 0x40);
            ::nfs::StoreWord(element, 0xa0u, At<unsigned>(first, 0x40));
            At<float>(element, 0xa4) = At<float>(first, 0x44);
            At<float>(element, 0xa8) = At<float>(first, 0x48);

            bool keep = true;

            void* const second = At<void*>(At<void*>(element, kSource), 0x40);
            At<unsigned>(element, 0xb0) = At<unsigned>(second, 0x50);
            At<float>(element, 0xb4) = At<float>(second, 0x54);
            At<float>(element, 0xb8) = At<float>(second, 0x58);

            void* const owner = At<void*>(element, kSource);
            At<int>(element, 0xc0) = At<int>(owner, 0x0c);

            // The three modes the word at 0x00903160 selects. Anything it is
            // not -- and there is no fourth arm -- leaves the element alone.
            const int mode = SceneryBucketRetentionMode();
            if (mode == 0) {
                keep = false;
            } else if (mode == 2) {
                if (NFS_OBJ(realTimeTicks) % 0x3d < 0xf) {
                    keep = false;
                }
            } else if (mode == 3) {
                void* const place = At<void*>(owner, 0x40);
                const float x = At<float>(place, 0x200);
                const float y = At<float>(place, 0x204);
                const float z = At<float>(place, 0x208);
                const long double length =
                    SquareRoot(Wide(x) * x + Wide(y) * y + Wide(z) * z);
                // `test ah,0x5` refused by `jp`: greater, equal and unordered
                // all stay, and only `less` takes the cell away. That is what
                // `<` says in C++ too, an unordered pair included.
                if (length < Constant(NFS_AT(bss_009AB254))) {
                    keep = false;
                }
            }

            if (__builtin_bit_cast(int, ::nfs::SceneVisibilityOverrideCount()) > 0 && mode != 2) {
                keep = false;
            }

            // The coarse cell: a hundred and twenty-eight columns by a
            // hundred and twenty-eight rows, each of thirty-two units, and one
            // bit per cell in the table at 0x009A2F40. A cell already marked
            // takes the element away.
            int coarse = ((::nfs::math::IntegerConversion::ToInt32FromFloat(static_cast<float>(At<float>(element, 0xa4))) >> 5) &
                          0x7f)
                         << 7;
            coarse += (::nfs::math::IntegerConversion::ToInt32FromFloat(static_cast<float>(At<float>(element, 0xa0))) >> 5) &
                      0x7f;
            const unsigned char bit =
                static_cast<unsigned char>(1u << (coarse & 7));
            if ((::nfs::OpaqueAt<const unsigned char>(
                     NFS_AT(bss_009A2F40))[coarse >> 3] &
                 bit) != 0) {
                keep = false;
            }

            const int kind = At<int>(owner, 0x04);
            if (kind == 0xf || kind == 0x10) {
                keep = false;
            }

            // Written before the last question is asked, and put back only
            // when nothing has taken the cell away.
            At<int>(element, 0xc4) = -1;
            if (keep) {
                int fine =
                    ((::nfs::math::IntegerConversion::ToInt32FromFloat(static_cast<float>(At<float>(element, 0xa4))) >> 5) & 0x1f)
                    << 5;
                fine += (::nfs::math::IntegerConversion::ToInt32FromFloat(static_cast<float>(At<float>(element, 0xa0))) >> 5) &
                        0x1f;
                At<int>(element, 0xc4) = fine;
            }

            ++index;
        } while (index < At<int>(self, kLiveCount));
    }

    if (At<int>(self, kLiveCount) > 0) {
        int index = 0;
        do {
            unsigned char* const element =
                static_cast<unsigned char*>(self) +
                static_cast<unsigned>(index) * kElementStride;

            // Both of the first two take the same word, and the original
            // reads it twice rather than once.
            At<void*>(element, 0x88) = grandSceneryCullInfo->field_9c8;
            At<void*>(element, 0x8c) = grandSceneryCullInfo->field_9c8;
            At<void*>(element, 0x90) = grandSceneryCullInfo->field_9cc;

            ::nfs::Named<StepFn>(&::nfs::world::CullView_731b10)(self, element);

            // What the step left in the element's +0x8C becomes the object's
            // +0x9C8 for the next turn.
            grandSceneryCullInfo->field_9c8 = At<void*>(element, 0x8c);

            ++index;
        } while (index < At<int>(self, kLiveCount));
    }
}

// Fixed startup table callback. Keep the original packed cell and value.
void InitializeSceneryCullDistanceThreshold() {
    NFS_OBJ(bss_009AB254) = std::bit_cast<float>(0x418f0c79u);
}

}  // namespace nfs::world

namespace nfs::world {
void NFS_THISCALL RebuildRecords_731b80(void* self) {
    static_cast<GrandSceneryCullInfo*>(self)->PrepareBuckets();
}
}
NFS_BIND_CODE(0x00731b80, nfs::world::RebuildRecords_731b80);
NFS_DIAGNOSTIC_CODE(0x00731b80, nfs::world::RebuildRecords_731b80);

NFS_BIND_CODE(0x00889f60, nfs::world::InitializeSceneryCullDistanceThreshold);
NFS_DIAGNOSTIC_CODE(0x00889f60, nfs::world::InitializeSceneryCullDistanceThreshold);
