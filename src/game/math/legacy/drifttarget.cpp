#include "game/math/scalar/integer_conversion.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/world/parameters/weather_parameter_slots.h"

namespace nfs::math {
void* eMulVector3(void* result, const void* matrix, const void* vector);;
using eMulVector3Fn = void*(void* result, const void* matrix, const void* vector);;
}  // namespace nfs::math

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
long double RandomScaled(float scale);
}  // namespace nfs::math
namespace nfs::sweep19 {
void NFS_THISCALL DragToward_74b760(void* self, float across, float down, float limit);
}  // namespace nfs::sweep19



// A twenty-eighth slice of the 0x0065A470..0x007661D0 band; the file header of
// band65a470.cpp describes the band.
//
// One body: 0x00753B50, the three-state drift of a pair of targets.
//
// Стендом не сверяется, и это свойство тела, а не отложенная работа. Обход по
// вызываемым — двенадцать тел, и одно из них уходит в импорт: 0x007E7D6A есть
// переходник на `d3dx9_26.dll!D3DXVec3Transform` через слот 0x008904B8.
// Стенд импортов не разрешает по построению (см. tests/diff/image.h): он
// раскладывает секции образа по их адресам и таблицу импорта не строит, так
// что вызов ушёл бы по незаполненному слоту. Проверка здесь одна — прогон.

namespace nfs::math {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x0074B760, `ret 0xc` with the table entry in ecx: three float arguments.
// It answers nothing this function reads; what it leaves behind are the two
// fields at +0x0C and +0x18 of the entry, which are read straight after.
using SampleFn = void NFS_THISCALL(void* entry, float a, float b, float c);

// 0x0045DB30 and 0x0045DBF0, the game's sine and cosine over a whole turn of
// 0x10000. Both take an int and read only its low word; 0x0045DBF0 is the
// same function entered after adding 0x4000, which is the quarter turn that
// makes it a cosine. Bare `ret`, one stack argument.
//
// Declared `long double` because the answer is left in st(0) unrounded and the
// original's callers go on computing with it. Under `-std=c++20` GCC rounds a
// `float` return through memory, which the original never does.
using AngleFn = long double(int turns);

// 0x0045DA70, bare `ret`, one stack argument. Steps the generator at
// 0x008EC4E0 and answers a value between zero and the float it is given. Same
// reason for `long double`: two of the three answers here are added to and
// multiplied by other things before anything rounds them.
using RandomFn = long double(float upperBound);

// 0x006BD940. Bare `ret`, three stack arguments -- and it is not what its
// three arguments look like. It re-pushes them as (first, third, second) and
// tail-calls the thunk at 0x007E7D6A, which is the import
// D3DXVec3Transform(pOut, pV, pM) at slot 0x008904B8. So the second argument
// here is the matrix and the third is the vector, and the D3DX routine writes
// a D3DXVECTOR4 -- sixteen bytes, with 1.0f in the fourth -- not three floats.
// The original hands it a field of the object, which has room; a local
// `float[3]` would not, and that mistake is written up in docs/RULES.md.
using TransformFn = void* (void* out, const void* matrix, const void* vector);


}  // namespace

// 0x00753B50. `ret 0x4` with the object in ecx: thiscall, one stack argument,
// the frame time. Answers nothing -- its one caller, 0x00757770, goes straight
// on to load a global.
//
// Two halves that do not talk to each other.
//
// The first half rebuilds a unit vector at +0x36B0 from a table. The object at
// +0x288 carries a count at +0x04 and a second object at +0x40; the count
// minus one indexes the array of 48-byte records at 0x00905800, and a null at
// +0x0C of the record skips the whole rebuild. Otherwise 0x0074B760 is run on
// the record with two floats out of the second object and a third of 50.0,
// after which the record's +0x0C and +0x18 are followed two levels deep to a
// float. Any null along that chain -- and the original also guards against the
// two halves of the last address summing to zero, which is what
// `add eax,edi; je` says -- substitutes 0.0.
//
// That float is turned into an angle by multiplying by 65536.0, truncating,
// and dividing by 360: the game's angle unit is a whole turn of 0x10000, so
// the float is degrees. Its sine goes to +0x36B0, its cosine to +0x36B4 and
// zero to +0x36B8.
//
// Then, whether or not the rebuild ran, the three floats are scaled by 0.01
// and transformed in place by the matrix at +0x3650. In place: the vector is
// both the destination and the source, and D3DX is asked to overwrite what it
// is reading. The original does exactly this, and the fourth float it drops at
// +0x36BC belongs to the object.
//
// The second half is a three-state machine on the global at 0x00905CE0:
//
//   0 -- waiting. The frame time accumulates at +0x34A4 and, once it reaches
//        the delay at +0x34A0, the state becomes 1;
//   1 -- pick. A new delay of one to six seconds goes to +0x34A0, the wait
//        resets, and a new target is drawn: two independent values in
//        +/-0.025, scaled by 25, plus the vector the first half just built.
//        The third component of the target is the vector's third alone. The
//        state becomes 2 in the middle of all this, before the target is
//        finished, which is safe only because nothing else runs in between;
//   2 -- chase. The pair at +0x3480 and +0x3484 moves toward +0x3490 and
//        +0x3494 by the frame time as a fraction -- so this is the usual
//        `x += (target - x) * dt`, which is frame-rate dependent and reaches
//        the target only in the limit. A separate global timer at 0x009B378C
//        accumulates and, at one second, resets itself and the state to 0.
//
// Both comparisons are `fcomp` read through C0 alone, which is set for "less
// than" and for "unordered" alike, and the original leaves on the "keep
// waiting" branch in both cases. Written here as `>=`, which is false for a
// NaN and so sends it the same way.
void NFS_THISCALL StepDriftTarget_753b50(void* self, float seconds) {
    void* const owner = At<void*>(self, 0x288u);
    const unsigned index = static_cast<unsigned>(At<int>(owner, 0x04u)) - 1u;
    void* const record = &::nfs::world::WeatherParameterSlots().wind[index];

    if (At<void*>(record, 0x0cu) != nullptr) {
        void* const source = At<void*>(owner, 0x40u);
        ::nfs::Named<SampleFn>(&::nfs::sweep19::DragToward_74b760)(record, At<float>(source, 0x40u),
                                      At<float>(source, 0x44u), 50.0f);

        // The original adds two raw dwords -- `mov eax,[edx+4]; add eax,edi`
        // -- and tests the sum, so the arithmetic is done here on unsigned
        // rather than on pointers: neither half is a pointer on its own.
        long double degrees = 0.0L;
        void* const first = At<void*>(record, 0x0cu);
        const unsigned displacement = At<unsigned>(record, 0x18u);
        if (first != nullptr && displacement != 0u) {
            const unsigned at =
                At<unsigned>(At<void*>(first, 0x10u), 0x04u) + displacement;
            if (at != 0u) {
                degrees = *reinterpret_cast<const float*>(at);
            }
        }

        const int turns = ::nfs::math::IntegerConversion::ToInt32(degrees * 65536.0f) / 360;
        At<float>(self, 0x36b0u) =
            static_cast<float>(::nfs::CodeAt<AngleFn>(0x0045db30u)(turns));
        At<float>(self, 0x36b4u) =
            static_cast<float>(::nfs::CodeAt<AngleFn>(0x0045dbf0u)(turns));
        ::nfs::StoreWord(self, 0x36b8u, 0u);
    }

    void* const vector = static_cast<unsigned char*>(self) + 0x36b0u;
    At<float>(vector, 0x00u) = 0.01f * At<float>(vector, 0x00u);
    At<float>(vector, 0x04u) = 0.01f * At<float>(vector, 0x04u);
    At<float>(vector, 0x08u) = 0.01f * At<float>(vector, 0x08u);
    ::nfs::Named<::nfs::math::eMulVector3Fn>(&::nfs::math::eMulVector3)(
        vector, static_cast<unsigned char*>(self) + 0x3650u, vector);

    switch (Global<int>(NFS_AT(data_00905CE0))) {
        case 0:
            At<float>(self, 0x34a4u) = seconds + At<float>(self, 0x34a4u);
            if (At<float>(self, 0x34a4u) >= At<float>(self, 0x34a0u)) {
                Global<int>(NFS_AT(data_00905CE0)) = 1;
            }
            break;

        case 1: {
            ::nfs::StoreWord(self, 0x34a4u, 0u);
            At<float>(self, 0x34a0u) = static_cast<float>(
                ::nfs::Named<RandomFn>(&::nfs::math::RandomScaled)(5.0f) + 1.0f);
            Global<int>(NFS_AT(data_00905CE0)) = 2;

            At<float>(self, 0x3490u) = static_cast<float>(
                (::nfs::Named<RandomFn>(&::nfs::math::RandomScaled)(0.05f) - 0.025f) * 25.0f);
            ::nfs::StoreWord(self, 0x3498u, 0u);
            At<float>(self, 0x3494u) = static_cast<float>(
                (::nfs::Named<RandomFn>(&::nfs::math::RandomScaled)(0.05f) - 0.025f) * 25.0f);

            const float y = At<float>(vector, 0x04u);
            const float z = At<float>(vector, 0x08u);
            At<float>(self, 0x3490u) =
                At<float>(self, 0x3490u) + At<float>(vector, 0x00u);
            At<float>(self, 0x3494u) = y + At<float>(self, 0x3494u);
            At<float>(self, 0x3498u) = z + At<float>(self, 0x3498u);
            break;
        }

        case 2: {
            const float towardX =
                At<float>(self, 0x3490u) - At<float>(self, 0x3480u);
            const float towardY =
                At<float>(self, 0x3494u) - At<float>(self, 0x3484u);
            At<float>(self, 0x3480u) =
                towardX * seconds + At<float>(self, 0x3480u);
            At<float>(self, 0x3484u) =
                towardY * seconds + At<float>(self, 0x3484u);

            NFS_OBJ(bss_009B378C) = NFS_OBJ(bss_009B378C) + seconds;
            if (NFS_OBJ(bss_009B378C) >= 1.0f) {
                ::nfs::StoreWordAt(NFS_AT(bss_009B378C), 0u);
                Global<int>(NFS_AT(data_00905CE0)) = 0;
            }
            break;
        }

        default:
            break;
    }
}

}  // namespace nfs::math

NFS_BIND_CODE(0x00753b50, nfs::math::StepDriftTarget_753b50);
NFS_DIAGNOSTIC_CODE(0x00753b50, nfs::math::StepDriftTarget_753b50);
